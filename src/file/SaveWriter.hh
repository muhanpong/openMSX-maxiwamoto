#ifndef SAVEWRITER_HH
#define SAVEWRITER_HH

#include "FileOperations.hh"

#include "MemBuffer.hh"
#include "zstring_view.hh"

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace openmsx {

/** Zlib-compresses and base64-encodes a blob, the way save files store it. */
[[nodiscard]] std::string encodeSaveBlob(std::span<const uint8_t> data);

/** A gzip-ed (XML) file of which the content is collected in memory. The slow
  * part, compressing and writing it, is done on a background thread after
  * submit(). The file appears under its real name only once it is complete,
  * until then (or when it can't be written) the previous version remains.
  */
class SaveJob
{
public:
	/** Throws FileException when there can't be a file with this name. */
	explicit SaveJob(std::string filename);
	SaveJob(const SaveJob&) = delete;
	SaveJob(SaveJob&&) = delete;
	SaveJob& operator=(const SaveJob&) = delete;
	SaveJob& operator=(SaveJob&&) = delete;
	~SaveJob();

	void addText(std::string_view text);
	void addBlob(std::span<const uint8_t> data); // copied, encoded later

private:
	friend class SaveWriter;
	void write(); // on the background thread

	struct Segment {
		std::string text;
		MemBuffer<uint8_t> blob; // comes after the text
	};
	std::string filename;
	std::string temporary;
	FileOperations::FILE_t file;
	std::vector<Segment> segments;
};

/** Writes SaveJobs, one after the other, in the order they were submitted.
  * All functions are only to be called from the main (emulation) thread.
  */
class SaveWriter
{
public:
	enum class State : uint8_t { WRITING, DONE, FAILED };
	struct Result {
		State state = State::DONE;
		std::string error; // only when FAILED
	};

	static void submit(std::unique_ptr<SaveJob> job);

	/** How did the last save to this file go? DONE for unknown files. */
	[[nodiscard]] static Result getResult(std::string_view filename);

	/** Wait till the given file is no longer being written. */
	static Result wait(std::string_view filename);
	static void waitAll();

	/** Describes the saves that failed since the previous call. */
	[[nodiscard]] static std::vector<std::string> takeErrors();

	/** Write everything that's left and end the background thread. */
	static void stop();
};

} // namespace openmsx

#endif
