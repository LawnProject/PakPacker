#pragma once

#include <string>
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

class PakFile
{
public:
	static std::string gCurrentPackedFile;
	static std::mutex gCurrentFileMutex;
	static std::atomic<bool> gIsPackaging;
	static int Package(const std::string& theFolderPath, const std::string& thePakPath, const std::string& thePassword);
	static int Extract(const std::string& theFolderPath, const std::string& thePakPath, const std::string& thePassword);

private:

};
