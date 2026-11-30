#include "CommandLine.h"
#include "GUI/PakApp.h"

static int RealMain(int argc, char** argv)
{
	if (argc > 1)
		return RunCommandLine(argc, argv);

	new PakApp;
	return wxEntry(argc, argv);
}

#ifdef WIN32
int WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	if (AttachConsole(ATTACH_PARENT_PROCESS))
	{
		FILE* dummy;
		freopen_s(&dummy, "CONOUT$", "w", stdout);
		freopen_s(&dummy, "CONOUT$", "w", stderr);
	}
	return RealMain(__argc, __argv);
}
#endif

int main(int argc, char** argv)
{
	return RealMain(argc, argv);
}
