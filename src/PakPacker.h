#pragma once

#include <string>
#include <atomic>
#include <cstdint>
#include <mutex>


struct PakHeader
{
	uint32_t mMagic;
	uint32_t mVersion;
};

struct PakEntry {
	std::string mName;
	int         mSize;
	uint64_t    mFileTime;
};

enum PakFileFlags
{
	FILEFLAGS_END = 0x80
};
enum PakResult
{
	RESULT_SUCCESS,
	RESULT_FILE_ERROR,
	RESULT_MAGIC_ERROR,
	RESULT_VERSION_ERROR,
	RESULT_EMPTY_PAK_FILE,
	RESULT_EMPTY_PATH,
	RESULT_FAILED_CREATE_EXTRACTED,
	RESULT_FAILED_TRUNCATED_FILE,
};

class PakFile
{
public:
	static std::string gCurrentPackedFile;
	static PakResult gPakResult;
	static std::mutex gCurrentFileMutex;
	static std::atomic<bool> gIsPackaging;
	static constexpr const char* DEFAULT_PASSWORD = "\xF7";

	static const char* GetResultText(PakResult theResult);
	static int Package(const std::string& theFolderPath, const std::string& thePakPath, const std::string& thePassword);
	static int Extract(const std::string& theFolderPath, const std::string& thePakPath, const std::string& thePassword);

private:

};
