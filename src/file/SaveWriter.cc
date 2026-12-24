#include "SaveWriter.hh"

#include "FileException.hh"

#include "Base64.hh"
#include "MSXException.hh"
#include "ranges.hh"
#include "strCat.hh"

#include <algorithm>
#include <bit>
#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
#include <utility>
#include <zlib.h>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace openmsx {

std::string encodeSaveBlob(std::span<const uint8_t> data)
{
	// TODO check for overflow?
	auto len = data.size();
	auto dstLen = uLongf(len + len / 1000 + 12 + 1); // worst-case
	MemBuffer<uint8_t> buf(dstLen);
	if (compress2(buf.data(), &dstLen,
	              std::bit_cast<const Bytef*>(data.data()),
	              uLong(len), 9)
	    != Z_OK) {
		throw MSXException("Error while compressing blob.");
	}
	return Base64::encode(buf.first(dstLen));
}


// class SaveJob

SaveJob::SaveJob(std::string filename_)
	: filename(std::move(filename_))
	, temporary(filename + ".part")
{
	// A previous save to the same file uses the same temporary name.
	SaveWriter::wait(filename);
	file = FileOperations::openFile(temporary, "wb");
	if (!file) throw FileException("could not write \"", filename, '"');
}

SaveJob::~SaveJob()
{
	if (temporary.empty()) return; // completed
	file.reset();
	FileOperations::unlink(temporary);
}

void SaveJob::addText(std::string_view text)
{
	if (segments.empty() || !segments.back().blob.empty()) segments.emplace_back();
	segments.back().text += text;
}

void SaveJob::addBlob(std::span<const uint8_t> data)
{
	if (segments.empty() || !segments.back().blob.empty()) segments.emplace_back();
	MemBuffer<uint8_t> copy(data.size());
	copy_to_range(data, std::span{copy});
	segments.back().blob = std::move(copy);
}

void SaveJob::write()
{
	auto fail = [&] { throw FileException("could not write \"", filename, '"'); };

	int fd = dup(fileno(file.get()));
	if (fd == -1) fail();
	gzFile gz = gzdopen(fd, "wb9");
	if (!gz) {
		::close(fd);
		fail();
	}
	file.reset(); // 'gz' has its own file descriptor
	try {
		auto put = [&](std::string_view s) {
			if (!s.empty() && (gzwrite(gz, s.data(), unsigned(s.size())) == 0)) fail();
		};
		for (auto& segment : segments) {
			put(segment.text);
			if (!segment.blob.empty()) put(encodeSaveBlob(std::span{segment.blob}));
			segment = {}; // no longer needed
		}
	} catch (...) {
		gzclose(gz);
		throw;
	}
	if (gzclose(gz) != Z_OK) fail();
	FileOperations::replaceFile(temporary, filename);
	temporary.clear();
}


// class SaveWriter

namespace {

struct Worker
{
	~Worker() { stop(); }

	void run()
	{
		std::unique_lock lock(mutex);
		while (true) {
			wakeUp.wait(lock, [&] { return quit || !queue.empty(); });
			if (queue.empty()) return;
			auto [name, job, write] = std::move(queue.front());
			queue.pop_front();
			lock.unlock();

			std::string error;
			try {
				write(*job);
			} catch (MSXException& e) {
				error = e.getMessage();
			} catch (std::exception& e) {
				error = strCat("could not write \"", name, "\": ", e.what());
			}
			job.reset();

			lock.lock();
			auto& result = results[name];
			result.state = error.empty() ? SaveWriter::State::DONE : SaveWriter::State::FAILED;
			result.error = error;
			if (!error.empty()) errors.push_back(std::move(error));
			finished.notify_all();
		}
	}

	void stop()
	{
		{
			std::scoped_lock lock(mutex);
			quit = true;
		}
		wakeUp.notify_one();
		if (thread.joinable()) thread.join();
		quit = false;
	}

	struct Item {
		std::string name;
		std::unique_ptr<SaveJob> job;
		void (*write)(SaveJob&);
	};

	std::mutex mutex; // protects everything below, except for 'thread'
	std::condition_variable wakeUp;
	std::condition_variable finished;
	std::deque<Item> queue;
	std::map<std::string, SaveWriter::Result, std::less<>> results;
	std::vector<std::string> errors;
	bool quit = false;

	std::thread thread;
};

Worker& getWorker()
{
	static Worker worker;
	return worker;
}

} // namespace

void SaveWriter::submit(std::unique_ptr<SaveJob> job)
{
	auto& w = getWorker();
	if (!w.thread.joinable()) w.thread = std::thread([&w] { w.run(); });
	{
		std::scoped_lock lock(w.mutex);
		auto name = job->filename;
		w.results[name] = {.state = State::WRITING, .error = {}};
		w.queue.push_back({std::move(name), std::move(job), [](SaveJob& j) { j.write(); }});
	}
	w.wakeUp.notify_one();
}

SaveWriter::Result SaveWriter::getResult(std::string_view filename)
{
	auto& w = getWorker();
	std::scoped_lock lock(w.mutex);
	auto it = w.results.find(filename);
	return (it != w.results.end()) ? it->second : Result{};
}

SaveWriter::Result SaveWriter::wait(std::string_view filename)
{
	auto& w = getWorker();
	std::unique_lock lock(w.mutex);
	auto it = w.results.find(filename);
	if (it == w.results.end()) return {};
	w.finished.wait(lock, [&] { return it->second.state != State::WRITING; });
	return it->second;
}

void SaveWriter::waitAll()
{
	auto& w = getWorker();
	std::unique_lock lock(w.mutex);
	w.finished.wait(lock, [&] {
		return std::ranges::none_of(w.results, [](const auto& p) {
			return p.second.state == State::WRITING;
		});
	});
}

std::vector<std::string> SaveWriter::takeErrors()
{
	auto& w = getWorker();
	std::scoped_lock lock(w.mutex);
	return std::exchange(w.errors, {});
}

void SaveWriter::stop()
{
	getWorker().stop();
}

} // namespace openmsx
