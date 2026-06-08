#include "PakApp.h"
#include "PakFrame.h"

bool PakApp::OnInit()
{
    PakFrame* frame = new PakFrame();
    frame->Show(true);
    return true;
}