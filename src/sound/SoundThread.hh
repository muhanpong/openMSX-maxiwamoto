#ifndef SOUNDTHREAD_HH
#define SOUNDTHREAD_HH

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <new>
#include <thread>
#include <type_traits>
#include <vector>

namespace openmsx {

/** Executes small jobs, in order, on one background thread.
  * Meant for a high rate of tiny jobs (e.g. each register write of a sound
  * chip): post() doesn't lock and doesn't wake the thread, that's kick().
  * All methods, except for isCurrent(), are only to be called from the thread
  * that created this object.
  */
class SoundThread
{
public:
	SoundThread(); // may throw std::system_error
	SoundThread(const SoundThread&) = delete;
	SoundThread(SoundThread&&) = delete;
	SoundThread& operator=(const SoundThread&) = delete;
	SoundThread& operator=(SoundThread&&) = delete;
	~SoundThread(); // first executes all remaining jobs

	/** Add a job. It may only be executed after the next kick() or drain(). */
	template<typename F> void post(F f)
	{
		static_assert(sizeof(F) <= JOB_SIZE);
		static_assert(alignof(F) <= alignof(std::max_align_t));
		static_assert(std::is_trivially_copyable_v<F>);
		static_assert(std::is_trivially_destructible_v<F>);

		auto h = head.load(std::memory_order_relaxed);
		if (h - tail.load(std::memory_order_acquire) == QUEUE_SIZE) [[unlikely]] drain();
		auto& job = queue[h % QUEUE_SIZE];
		new (job.storage.data()) F(f);
		job.execute = [](std::byte* p) { (*std::launder(reinterpret_cast<F*>(p)))(); };
		head.store(h + 1, std::memory_order_release);
	}

	/** Make sure the thread is working on the posted jobs. */
	void kick();

	/** Wait till all posted jobs are executed. */
	void drain();

	/** Is the caller running on a SoundThread? */
	[[nodiscard]] static bool isCurrent();

private:
	void run();

private:
	static constexpr uint32_t QUEUE_SIZE = 1 << 12; // power of 2
	static constexpr size_t JOB_SIZE = 48;
	struct Job {
		void (*execute)(std::byte*);
		alignas(std::max_align_t) std::array<std::byte, JOB_SIZE> storage;
	};
	std::vector<Job> queue;
	alignas(64) std::atomic<uint32_t> head = 0; // written by owner
	alignas(64) std::atomic<uint32_t> tail = 0; // written by background thread

	// These are used to sleep when there is nothing to do. The flags are
	// set by the thread that goes to sleep, before it checks for the last
	// time that there's really nothing to do.
	alignas(64) std::atomic<bool> threadSleeps = false;
	std::atomic<bool> ownerSleeps = false;
	std::atomic<bool> quit = false;
	std::mutex mutex;
	std::condition_variable wakeThread;
	std::condition_variable wakeOwner;

	std::thread thread; // must come last
};

} // namespace openmsx

#endif
