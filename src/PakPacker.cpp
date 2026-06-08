#include "GUI/PakApp.h"

int main(int argc, char** argv)
{
    wxDISABLE_DEBUG_SUPPORT();
    new PakApp;
    return wxEntry(argc, argv);
}