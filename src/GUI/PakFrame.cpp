#include "PakFrame.h"
#include <fmt/core.h>
#include "../PakPacker.h"

PakFrame::PakFrame()
    : wxFrame(NULL, wxID_ANY, "PakPaker", wxDefaultPosition, wxSize(640, 200))
{
	this->SetBackgroundColour(wxColour(240, 240, 240));
	this->SetSizeHints(wxDefaultSize, wxDefaultSize);

	wxBoxSizer* bSizer1;
	bSizer1 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* bSizer3;
	bSizer3 = new wxBoxSizer(wxHORIZONTAL);

	wxStaticText* aPathText = new wxStaticText(this, wxID_ANY, _("Pak Path:"), wxDefaultPosition, wxDefaultSize, 0);
	aPathText->Wrap(-1);
	bSizer3->Add(aPathText, 0, wxALL, 5);

	mPathPakCtrl = new wxTextCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(400, -1), 0);
	bSizer3->Add(mPathPakCtrl, 0, wxALL, 5);

	mPathPakButton = new wxButton(this, ID_OPEN_PAK_FOLDER_SEARCH, _("Open Explorer"), wxDefaultPosition, wxDefaultSize, 0);
	bSizer3->Add(mPathPakButton, 0, wxALL, 5);

	bSizer1->Add(bSizer3, 0, wxEXPAND, 5);

	wxBoxSizer* bSizer32;
	bSizer32 = new wxBoxSizer(wxHORIZONTAL);

	wxStaticText* aTextFolder = new wxStaticText(this, wxID_ANY, _("Folder Path"), wxDefaultPosition, wxDefaultSize, 0);
	aTextFolder->Wrap(-1);
	bSizer32->Add(aTextFolder, 0, wxALL, 5);

	mPathFolderCtrl = new wxTextCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(400, -1), 0);
	bSizer32->Add(mPathFolderCtrl, 0, wxALL, 5);

	mPathFolderButton = new wxButton(this, ID_OPEN_FOLDER_SEARCH, _("Open Explorer"), wxDefaultPosition, wxDefaultSize, 0);
	bSizer32->Add(mPathFolderButton, 0, wxALL, 5);

	bSizer1->Add(bSizer32, 0, wxEXPAND, 5);

	wxBoxSizer* bSizer31;
	bSizer31 = new wxBoxSizer(wxHORIZONTAL);

	mUsePassword = new wxCheckBox(this, ID_TOGGLE_PASSWORD, _("Use Password Encryption"), wxDefaultPosition, wxDefaultSize, 0);
	bSizer31->Add(mUsePassword, 0, wxALL, 5);

	wxStaticText* aPassText = new wxStaticText(this, wxID_ANY, _("Password:"), wxDefaultPosition, wxDefaultSize, 0);
	aPassText->Wrap(-1);
	bSizer31->Add(aPassText, 0, wxALL, 5);

	mPasswordCtrl = new wxTextCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	mPasswordCtrl->Disable();
	bSizer31->Add(mPasswordCtrl, 0, wxALL, 5);

	bSizer1->Add(bSizer31, 0, wxEXPAND, 5);

	wxBoxSizer* bSizer19;
	bSizer19 = new wxBoxSizer(wxHORIZONTAL);

	mPackButton = new wxButton(this, ID_START_PACKING, _("Pack"), wxDefaultPosition, wxDefaultSize, 0);
	bSizer19->Add(mPackButton, 0, wxALL, 5);

	mUnpackButton = new wxButton(this, ID_START_EXTRACTING, _("Extract"), wxDefaultPosition, wxDefaultSize, 0);
	bSizer19->Add(mUnpackButton, 0, wxALL, 5);

	bSizer1->Add(bSizer19, 0, wxEXPAND, 5);

	this->SetSizer(bSizer1);
	this->Layout();
	mPakStatus = this->CreateStatusBar(1, wxSTB_SIZEGRIP, wxID_ANY);
	mPakStatus->SetStatusText("Waiting for action");
	this->Centre(wxBOTH);

	mStatusTimer.SetOwner(this);

	Bind(wxEVT_BUTTON, &PakFrame::OnPakFolderChanged, this, ID_OPEN_PAK_FOLDER_SEARCH);
	Bind(wxEVT_BUTTON, &PakFrame::OnOutFolderChanged, this, ID_OPEN_FOLDER_SEARCH);
	Bind(wxEVT_CHECKBOX, &PakFrame::OnPasswordToggleChanged, this, ID_TOGGLE_PASSWORD);
	Bind(wxEVT_BUTTON, &PakFrame::OnPackingStart, this, ID_START_PACKING);
	Bind(wxEVT_BUTTON, &PakFrame::OnExtractStart, this, ID_START_EXTRACTING);
	Bind(wxEVT_TIMER, &PakFrame::OnStatusTimerOver, this);
}

PakFrame::~PakFrame()
{

}

void PakFrame::OnPakFolderChanged(wxCommandEvent& event)
{
	wxFileDialog saveFileDialog(
		this,
		_("Choose Pak Export File"),
		"", 
		"main.pak",
		"Pak files (*.pak)|*.pak|All files (*.*)|*.*",
		wxFD_SAVE | wxFD_OVERWRITE_PROMPT
	);
	if (saveFileDialog.ShowModal() == wxID_CANCEL)
		return;

	mPathPakCtrl->SetValue(saveFileDialog.GetPath());
}

void PakFrame::OnOutFolderChanged(wxCommandEvent& event)
{
	wxDirDialog openFolderDialog(this, _("Folder to Pack"), "", wxDD_DIR_MUST_EXIST);
	if (openFolderDialog.ShowModal() == wxID_CANCEL)
		return;

	mPathFolderCtrl->SetValue(openFolderDialog.GetPath());
}

void PakFrame::OnPasswordToggleChanged(wxCommandEvent& event)
{
	if (mUsePassword->GetValue())
		mPasswordCtrl->Enable();
	else
		mPasswordCtrl->Disable();
}

void PakFrame::OnPackingStart(wxCommandEvent& event)
{
	mAction = ACTION_PACK;
	std::thread aPackThread(
		PakFile::Package,
		mPathFolderCtrl->GetValue().ToStdString(),
		mPathPakCtrl->GetValue().ToStdString(),
		mUsePassword->GetValue()
		? mPasswordCtrl->GetValue().ToStdString()
		: "\xF7"
	);
	aPackThread.detach();
	mStatusTimer.Start(50);

}

void PakFrame::OnExtractStart(wxCommandEvent& event)
{
	mAction = ACTION_UNPACK;

	std::thread aPackThread(
		PakFile::Extract,
		mPathFolderCtrl->GetValue().ToStdString(),
		mPathPakCtrl->GetValue().ToStdString(),
		mUsePassword->GetValue()
		? mPasswordCtrl->GetValue().ToStdString()
		: "\xF7"
	);
	aPackThread.detach();
	mStatusTimer.Start(50);

}

void PakFrame::OnStatusTimerOver(wxTimerEvent& event)
{
	if (mAction == ACTION_PACK)
	{
		if (!PakFile::gIsPackaging)
		{
			mStatusTimer.Stop();
			mPakStatus->SetLabel("Operation Finished");
			return;
		}
		std::string aCurrentFilePacking;
		{
			std::lock_guard<std::mutex> lock(PakFile::gCurrentFileMutex);
			aCurrentFilePacking = PakFile::gCurrentPackedFile;
		}
		mPakStatus->SetLabel(fmt::format("Packaging File: {}", aCurrentFilePacking.c_str()));
	}
	else if (mAction == ACTION_UNPACK)
	{
		if (!PakFile::gIsPackaging)
		{
			mStatusTimer.Stop();
			mPakStatus->SetLabel("Operation Finished");
			return;
		}
		std::string aCurrentFilePacking;
		{
			std::lock_guard<std::mutex> lock(PakFile::gCurrentFileMutex);
			aCurrentFilePacking = PakFile::gCurrentPackedFile;
		}
		mPakStatus->SetLabel(fmt::format("Unpackaging File: {}", aCurrentFilePacking.c_str()));
	}

}
