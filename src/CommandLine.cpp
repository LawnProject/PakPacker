#include "CommandLine.h"
#include "PakPacker.h"
#include <fmt/format.h>
#include <string_view>
#include <vector>

static constexpr const char* USAGE =
	"Usage:\n"
	"  PakPacker                                     open the window\n"
	"  PakPacker pack <folder> <pak> [options]       pack the contents of a folder\n"
	"  PakPacker extract <pak> <folder> [options]    extract a pak file\n"
	"\n"
	"Options:\n"
	"  -p, --password <text>    encrypt with a password instead of the default key\n"
	"  -h, --help               show this help\n";

static int UsageError(const std::string& theMessage)
{
	fmt::print(stderr, "{}\n\n{}", theMessage, USAGE);
	return 2;
}

int RunCommandLine(int argc, char** argv)
{
	std::vector<std::string> aPaths;
	std::string aPassword = PakFile::DEFAULT_PASSWORD;

	for (int i = 1; i < argc; i++)
	{
		std::string_view anArg = argv[i];
		if (anArg == "-h" || anArg == "--help")
		{
			fmt::print("{}", USAGE);
			return 0;
		}
		if (anArg == "-p" || anArg == "--password")
		{
			if (++i == argc || *argv[i] == '\0')
				return UsageError("The password is missing.");
			aPassword = argv[i];
		}
		else if (anArg.starts_with('-'))
			return UsageError(fmt::format("Unknown option {}.", anArg));
		else
			aPaths.emplace_back(anArg);
	}

	if (aPaths.size() != 3)
		return UsageError("Expected a command and two paths.");

	int aResult = 0;
	if (aPaths[0] == "pack")
		aResult = PakFile::Package(aPaths[1], aPaths[2], aPassword);
	else if (aPaths[0] == "extract")
		aResult = PakFile::Extract(aPaths[2], aPaths[1], aPassword);
	else
		return UsageError(fmt::format("Unknown command {}.", aPaths[0]));

	if (aResult != RESULT_SUCCESS)
	{
		fmt::print(stderr, "{}\n", PakFile::GetResultText(static_cast<PakResult>(aResult)));
		return 1;
	}
	return 0;
}
