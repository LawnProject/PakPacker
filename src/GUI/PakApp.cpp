#include "PakApp.h"
#include "PakFrame.h"

bool PakApp::OnInit()
{
    SetAppearance(Appearance::System);
    PakFrame* frame = new PakFrame();
    frame->Show(true);
    return true;
}
