#include "SoundThread.hh"

#if defined(__x86_64__) || defined(__i386__)
#include <emmintrin.h>
#endif

namespace openmsx {

static thread_local bool onSoundThread = false;

static inline void cpuRelax()
{
#if defined(__x86_64__) || defined(__i386__)
	_mm_pause();
#elif defined(__aarch64__) || defined(__arm__)
	asm volatile("yield");
#endif
}

SoundThread::SoundThread()
	: queue(QUEUE_SIZE)
	, thread([this] { onSoundThread = true; run(); })
{
}

SoundThread::~SoundThread()
{
	{
		std::scoped_lock lock(mutex);
		quit = true;
	}
	wakeThread.notify_one();
	thread.join();
}

bool SoundThread::isCurrent()
{
	return onSoundThread;
}

void SoundThread::kick()
{
	// Sequentially consistent, together with the operations on
	// 'threadSleeps' and 'head' in run(): either we see here that the
	// thread sleeps, or the thread sees the new jobs.
	head.exchange(head.load(std::memory_order_relaxed));
	if (threadSleeps) {
		{ std::scoped_lock lock(mutex); } // wait till it really sleeps
		wakeThread.notify_one();
	}
}

void SoundThread::drain()
{
	auto h = head.load(std::memory_order_relaxed);
	auto done = [&] { return tail.load(std::memory_order_acquire) == h; };
	if (done()) return;
	kick();

	// often it's almost finished
	for (int i = 0; i < 2000; ++i) {
		if (done()) return;
		cpuRelax();
	}

	std::unique_lock lock(mutex);
	ownerSleeps = true;
	wakeOwner.wait(lock, [&] { return tail == h; });
	ownerSleeps = false;
}

void SoundThread::run()
{
	auto t = tail.load(std::memory_order_relaxed);
	while (true) {
		auto h = head.load(std::memory_order_acquire);
		if (t != h) {
			do {
				auto& job = queue[t % QUEUE_SIZE];
				job.execute(job.storage.data());
				tail.store(++t, std::memory_order_release);
			} while (t != h);
			continue;
		}

		std::unique_lock lock(mutex);
		if (ownerSleeps) wakeOwner.notify_one();
		threadSleeps = true;
		wakeThread.wait(lock, [&] { return quit || (head != t); });
		threadSleeps = false;
		if (quit && (head == t)) return;
	}
}

} // namespace openmsx
