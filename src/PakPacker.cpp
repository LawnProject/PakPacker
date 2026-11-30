#include "PakPacker.h"
#include <fstream>
#include <chrono>
#include <cstring>
#include <filesystem>

std::mutex PakFile::gCurrentFileMutex;
std::string PakFile::gCurrentPackedFile;
PakResult PakFile::gPakResult;
std::atomic<bool> PakFile::gIsPackaging = false;

const char* PakFile::GetResultText(PakResult theResult)
{
	switch (theResult)
	{
		case RESULT_SUCCESS: return "Operation Finished";
		case RESULT_FILE_ERROR: return "Can't open the pak file";
		case RESULT_MAGIC_ERROR: return "Not a pak file, or wrong password";
		case RESULT_VERSION_ERROR: return "Unsupported pak version";
		case RESULT_EMPTY_PAK_FILE: return "Nothing to pack";
		case RESULT_EMPTY_PATH: return "Empty Relative Path";
		case RESULT_FAILED_CREATE_EXTRACTED: return "Failed to create extracted file";
		case RESULT_FAILED_TRUNCATED_FILE: return "Truncated File";
	}
	return "Unknown error";
}

int PakFile::Package(const std::string& theFolderPath, const std::string& thePakPath, const std::string& thePassword)
{
	gIsPackaging = true;
	PakHeader aHeader;
	aHeader.mMagic = 0xBAC04AC0;
	aHeader.mVersion = 0x000000000;
	const size_t aKeyLength = thePassword.size();

	std::ofstream aPakOut(thePakPath, std::ios::binary);
	if (!aPakOut)
	{
		gIsPackaging = false;
		return (gPakResult = RESULT_FILE_ERROR);
	}
	std::vector<uint8_t> aHeaderBytes(
		(uint8_t*)&aHeader,
		(uint8_t*)&aHeader + sizeof(PakHeader)
	);
	int aPos = aPakOut.tellp();

	for (size_t i = 0; i < aHeaderBytes.size(); i++)
	{
		aHeaderBytes[i] ^= static_cast<uint8_t>(thePassword[(aPos + i) % aKeyLength]);
	}
	aPakOut.write(reinterpret_cast<const char*>(aHeaderBytes.data()), aHeaderBytes.size());

	std::vector<std::string> aFilesToPack;
	std::filesystem::path aPath(theFolderPath);
	if (std::filesystem::is_regular_file(aPath))
	{
		aFilesToPack.push_back(aPath.string());
	}
	else if (std::filesystem::is_directory(aPath))
	{
		for (auto& p : std::filesystem::recursive_directory_iterator(aPath))
		{
			if (std::filesystem::is_regular_file(p))
				aFilesToPack.push_back(p.path().string());
		}
	}

	if (aFilesToPack.size() == 0)
	{
		aPakOut.close();
		gIsPackaging = false;
		return (gPakResult = RESULT_EMPTY_PAK_FILE);
	}

	std::vector<uint8_t> aFileSectionBuffer;

	for (const auto& aFile : aFilesToPack)
	{
		std::string aRelativePath = "";
		if (aFile.find(theFolderPath) == 0)
		{
			std::filesystem::path aRelative = std::filesystem::relative(aFile, theFolderPath);
			aRelativePath = aRelative.generic_string(); // always uses '/' regardless of platform
		}
		if (aRelativePath.empty())
		{
			gIsPackaging = false;
			return (gPakResult = RESULT_EMPTY_PATH);
		}
		gCurrentPackedFile = aRelativePath;
		std::ifstream aFileToPak(aFile, std::ios::binary);
		aFileToPak.seekg(0, std::ios::end);
		int aFileSize = aFileToPak.tellg(); //have to use ints to support x86
		aFileToPak.seekg(0, std::ios::beg);

		auto aWriteTime = std::chrono::file_clock::to_sys(std::filesystem::last_write_time(aFile));
		int64_t aUnixTime = std::chrono::floor<std::chrono::seconds>(aWriteTime).time_since_epoch().count();

		std::vector<uint8_t> anEntryBuffer;
		uint8_t aFlags = 0; //The original tool always has 0?

		anEntryBuffer.insert(anEntryBuffer.end(), reinterpret_cast<uint8_t*>(&aFlags), reinterpret_cast<uint8_t*>(&aFlags) + sizeof(aFlags));

		uint8_t aNameSize = (uint8_t)aRelativePath.size();
		anEntryBuffer.insert(anEntryBuffer.end(), reinterpret_cast<uint8_t*>(&aNameSize), reinterpret_cast<uint8_t*>(&aNameSize) + sizeof(aNameSize));

		anEntryBuffer.insert(anEntryBuffer.end(), aRelativePath.begin(), aRelativePath.end());

		anEntryBuffer.insert(anEntryBuffer.end(), reinterpret_cast<uint8_t*>(&aFileSize), reinterpret_cast<uint8_t*>(&aFileSize) + sizeof(aFileSize));

		uint64_t aFileTime = (uint64_t)aUnixTime * 10000000ULL + 116444736000000000ULL;
		anEntryBuffer.insert(anEntryBuffer.end(), reinterpret_cast<uint8_t*>(&aFileTime), reinterpret_cast<uint8_t*>(&aFileTime) + sizeof(aFileTime));

		aPos = aPakOut.tellp();
		for (size_t i = 0; i < anEntryBuffer.size(); i++)
		{
			anEntryBuffer[i] ^= static_cast<uint8_t>(thePassword[(aPos + i) % aKeyLength]);
		}
		aPakOut.write(reinterpret_cast<char*>(anEntryBuffer.data()), anEntryBuffer.size());


		std::vector<uint8_t> aFileBuffer(aFileSize);
		aFileToPak.read(reinterpret_cast<char*>(aFileBuffer.data()), aFileSize);
		aFileSectionBuffer.insert(aFileSectionBuffer.end(), aFileBuffer.begin(), aFileBuffer.end());
	}
	aPos = aPakOut.tellp();
	uint8_t aEndFlag = FILEFLAGS_END;
	aEndFlag ^= static_cast<uint8_t>(thePassword[aPos % aKeyLength]);
	aPakOut.write(reinterpret_cast<char*>(&aEndFlag), 1);

	aPos = (int)aPakOut.tellp();
	for (size_t i = 0; i < aFileSectionBuffer.size(); i++)
		aFileSectionBuffer[i] ^= static_cast<uint8_t>(thePassword[(aPos + i) % aKeyLength]);
	aPakOut.write(reinterpret_cast<char*>(aFileSectionBuffer.data()), aFileSectionBuffer.size());

	gIsPackaging = false;
	return (gPakResult = RESULT_SUCCESS);
}

int PakFile::Extract(const std::string& theFolderPath, const std::string& thePakPath, const std::string& thePassword)
{
	gIsPackaging = true;
	size_t aKeyLength = thePassword.size();

	std::ifstream aPakIn(thePakPath, std::ios::binary);
	if (!aPakIn)
	{
		gIsPackaging = false;
		return (gPakResult = RESULT_FILE_ERROR);
	}

	aPakIn.seekg(0, std::ios::end);
	size_t aTotalSize = aPakIn.tellg();
	aPakIn.seekg(0, std::ios::beg);
	std::vector<uint8_t> aData(aTotalSize);
	aPakIn.read(reinterpret_cast<char*>(aData.data()), aTotalSize);
	aPakIn.close();

	for (size_t i = 0; i < aData.size(); i++)
	{
		aData[i] ^= static_cast<uint8_t>(thePassword[i % aKeyLength]);
	}

	uint32_t aOffset = 0;
	uint32_t aMagic = 0;
	memcpy(&aMagic, aData.data() + aOffset, sizeof(uint32_t));
	aOffset += sizeof(uint32_t);

	if (aMagic != 0xBAC04AC0)
	{
		gIsPackaging = false;
		return (gPakResult = RESULT_MAGIC_ERROR);
	}
	uint32_t aVersion = 0;
	memcpy(&aVersion, aData.data() + aOffset, sizeof(uint32_t));
	aOffset += sizeof(uint32_t);

	if (aVersion != 0)
	{
		gIsPackaging = false;
		return (gPakResult = RESULT_VERSION_ERROR);
	}

	std::vector<PakEntry> aEntries;

	for (;;)
	{
		uint8_t aFlags = 0;

		memcpy(&aFlags, aData.data() + aOffset, sizeof(uint8_t));
		aOffset += sizeof(uint8_t);

		if ((aFlags & FILEFLAGS_END) || (aOffset >= aData.size()))
			break;

		uint8_t aNameWidth = 0;
		char aName[256];

		memcpy(&aNameWidth, aData.data() + aOffset, sizeof(uint8_t));
		aOffset += sizeof(uint8_t);

		memcpy(&aName, aData.data() + aOffset, aNameWidth);
		aOffset += aNameWidth;

		aName[aNameWidth] = '\0';

		int aSrcSize = 0;

		memcpy(&aSrcSize, aData.data() + aOffset, sizeof(int));
		aOffset += sizeof(int);

		uint64_t aFileTime;
		memcpy(&aFileTime, aData.data() + aOffset, sizeof(uint64_t));
		aOffset += sizeof(uint64_t);

		for (int i = 0; i < aNameWidth; i++) //windows....
		{
			if (aName[i] == '\\')
				aName[i] = '/';
		}

		aEntries.push_back({ aName, aSrcSize, aFileTime });
	}

	for (const auto& aEntry : aEntries)
	{
		if (aOffset + aEntry.mSize > aTotalSize)
		{
			gIsPackaging = false;
			return (gPakResult = RESULT_FAILED_TRUNCATED_FILE);
		}

		std::filesystem::path aOutPath = std::filesystem::path(theFolderPath) / aEntry.mName;
		std::filesystem::create_directories(aOutPath.parent_path());

		std::ofstream aOutFile(aOutPath, std::ios::binary);
		if (!aOutFile)
		{
			gIsPackaging = false;
			return (gPakResult = RESULT_FAILED_CREATE_EXTRACTED);
		}
		gCurrentPackedFile = aEntry.mName;
		aOutFile.write(reinterpret_cast<char*>(aData.data() + aOffset), aEntry.mSize);
		aOutFile.close();

		int64_t aUnixTime = (int64_t)((aEntry.mFileTime - 116444736000000000ULL) / 10000000ULL);
		std::chrono::sys_seconds aSysTime{ std::chrono::seconds{ aUnixTime } };
		auto aFileTime = std::chrono::time_point_cast<std::filesystem::file_time_type::duration>(std::chrono::file_clock::from_sys(aSysTime));
		std::filesystem::last_write_time(aOutPath, aFileTime);

		aOffset += aEntry.mSize;
	}
	gIsPackaging = false;

	return (gPakResult = RESULT_SUCCESS);
}
