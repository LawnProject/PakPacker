#include "PakFrame.h"
#include <fmt/format.h>
#include <thread>
#include "../PakPacker.h"
#include <wx/notebook.h>

PakFrame::PakFrame()
    : wxFrame(NULL, wxID_ANY, "PakPaker 1.0.0", wxDefaultPosition, wxSize(640, 240))
{
	wxPanel* aRootPanel = new wxPanel(this);
	this->SetSizeHints(wxDefaultSize, wxDefaultSize);

	wxBoxSizer* bSizer1;
	bSizer1 = new wxBoxSizer(wxVERTICAL);

	wxNotebook* aNotebook = new wxNotebook(aRootPanel, wxID_ANY);

	wxPanel* aPackPanel = new wxPanel(aNotebook);
	wxBoxSizer* bPackSizer = new wxBoxSizer(wxVERTICAL);

	aNotebook->AddPage(aPackPanel, "Pack");

	wxPanel* aExtractPanel = new wxPanel(aNotebook);
	wxBoxSizer* bExtractSizer = new wxBoxSizer(wxVERTICAL);
	aExtractPanel->SetSizer(bExtractSizer);
	aNotebook->AddPage(aExtractPanel, "Extract");

	bSizer1->Add(aNotebook, 1, wxEXPAND | wxALL, 5);

	wxBoxSizer* bSizer3;
	bSizer3 = new wxBoxSizer(wxHORIZONTAL);

	mPathText = new wxStaticText(aRootPanel, wxID_ANY, _("Output Pak:"), wxDefaultPosition, wxDefaultSize, 0);
	mPathText->Wrap(-1);
	bSizer3->Add(mPathText, 0, wxALL, 5);

	mPathPakCtrl = new wxTextCtrl(aRootPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(400, -1), 0);
	bSizer3->Add(mPathPakCtrl, 0, wxALL, 5);

	mPathPakButton = new wxButton(aRootPanel, ID_OPEN_PAK_FOLDER_SEARCH, _("Open Explorer"), wxDefaultPosition, wxDefaultSize, 0);
	bSizer3->Add(mPathPakButton, 0, wxALL, 5);

	bSizer1->Add(bSizer3, 0, wxEXPAND, 5);

	wxBoxSizer* bSizer32;
	bSizer32 = new wxBoxSizer(wxHORIZONTAL);

	mTextFolder = new wxStaticText(aRootPanel, wxID_ANY, _("Input Folder:"), wxDefaultPosition, wxDefaultSize, 0);
	mTextFolder->Wrap(-1);
	bSizer32->Add(mTextFolder, 0, wxALL, 5);

	mPathFolderCtrl = new wxTextCtrl(aRootPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(400, -1), 0);
	bSizer32->Add(mPathFolderCtrl, 0, wxALL, 5);

	mPathFolderButton = new wxButton(aRootPanel, ID_OPEN_FOLDER_SEARCH, _("Open Explorer"), wxDefaultPosition, wxDefaultSize, 0);
	bSizer32->Add(mPathFolderButton, 0, wxALL, 5);

	bSizer1->Add(bSizer32, 0, wxEXPAND, 5);

	wxBoxSizer* bSizer31;
	bSizer31 = new wxBoxSizer(wxHORIZONTAL);

	mUsePassword = new wxCheckBox(aRootPanel, ID_TOGGLE_PASSWORD, _("Use Password Encryption"), wxDefaultPosition, wxDefaultSize, 0);
	bSizer31->Add(mUsePassword, 0, wxALL, 5);

	wxStaticText* aPassText = new wxStaticText(aRootPanel, wxID_ANY, _("Password:"), wxDefaultPosition, wxDefaultSize, 0);
	aPassText->Wrap(-1);
	bSizer31->Add(aPassText, 0, wxALL, 5);

	mPasswordCtrl = new wxTextCtrl(aRootPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	mPasswordCtrl->Disable();
	bSizer31->Add(mPasswordCtrl, 0, wxALL, 5);

	bSizer1->Add(bSizer31, 0, wxEXPAND, 5);

	wxBoxSizer* bSizer19 = new wxBoxSizer(wxHORIZONTAL);
	mPackButton = new wxButton(aRootPanel, ID_START_ACTION, _("Package"), wxDefaultPosition, wxDefaultSize, 0);
	bSizer19->Add(mPackButton, 0, wxALL, 5);
	bSizer1->Add(bSizer19, 0, wxEXPAND, 5);

	aRootPanel->SetSizer(bSizer1);
	this->Layout();
	mPakStatus = this->CreateStatusBar(1, wxSTB_SIZEGRIP, wxID_ANY);
	mPakStatus->SetStatusText("Waiting for action");
	this->Centre(wxBOTH);

	mStatusTimer.SetOwner(this);

	Bind(wxEVT_BUTTON, &PakFrame::OnPakFolderChanged, this, ID_OPEN_PAK_FOLDER_SEARCH);
	Bind(wxEVT_BUTTON, &PakFrame::OnOutFolderChanged, this, ID_OPEN_FOLDER_SEARCH);
	Bind(wxEVT_CHECKBOX, &PakFrame::OnPasswordToggleChanged, this, ID_TOGGLE_PASSWORD);
	Bind(wxEVT_BUTTON, &PakFrame::OnActionStart, this, ID_START_ACTION);
	Bind(wxEVT_TIMER, &PakFrame::OnStatusTimerOver, this);
	aNotebook->Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, [this, aRootPanel](wxBookCtrlEvent& e) {
		bool isPack = e.GetSelection() == 0;
		mAction = isPack ? ACTION_PACK : ACTION_UNPACK;
		mPackButton->SetLabel(isPack ? "Package" : "Extract");
		mPathText->SetLabel(isPack ? "Output Pak:" : "Pak Path:");
		mTextFolder->SetLabel(isPack ? "Input Folder:" : "Output Folder:");
		aRootPanel->Layout();
	});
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
		wxFD_SAVE | (mAction == ACTION_PACK ? wxFD_OVERWRITE_PROMPT : 0)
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

void PakFrame::OnActionStart(wxCommandEvent& event)
{
	if (mAction == ACTION_PACK)
	{
		std::thread aPackThread(
			PakFile::Package,
			mPathFolderCtrl->GetValue().ToStdString(),
			mPathPakCtrl->GetValue().ToStdString(),
			mUsePassword->GetValue()
			? mPasswordCtrl->GetValue().ToStdString()
			: "\xF7"
		);
		aPackThread.detach();
	}
	else if (mAction == ACTION_UNPACK)
	{
		std::thread aPackThread(
			PakFile::Extract,
			mPathFolderCtrl->GetValue().ToStdString(),
			mPathPakCtrl->GetValue().ToStdString(),
			mUsePassword->GetValue()
			? mPasswordCtrl->GetValue().ToStdString()
			: "\xF7"
		);
		aPackThread.detach();
	}

	mStatusTimer.Start(50);

}

void PakFrame::OnStatusTimerOver(wxTimerEvent& event)
{
	if (mAction == ACTION_PACK)
	{
		if (!PakFile::gIsPackaging)
		{
			mStatusTimer.Stop();
			if (PakFile::gPakResult == RESULT_SUCCESS)
				mPakStatus->SetLabel("Operation Finished");
			else if (PakFile::gPakResult == RESULT_FILE_ERROR)
			{
				mPakStatus->SetLabel("File Creation Error");
			}
			else if (PakFile::gPakResult == RESULT_EMPTY_PAK_FILE)
			{
				mPakStatus->SetLabel("Folder is empty");
			}
			else if (PakFile::gPakResult == RESULT_EMPTY_PATH)
			{
				mPakStatus->SetLabel("Empty Relative Path");
			}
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
			if (PakFile::gPakResult == RESULT_SUCCESS)
				mPakStatus->SetLabel("Operation Finished");
			else if (PakFile::gPakResult == RESULT_FILE_ERROR)
			{
				mPakStatus->SetLabel("File Reading Error");
			}
			else if (PakFile::gPakResult == RESULT_MAGIC_ERROR)
			{
				mPakStatus->SetLabel("Magic Number Error");
			}
			else if (PakFile::gPakResult == RESULT_VERSION_ERROR)
			{
				mPakStatus->SetLabel("Version Number Error");
			}
			else if (PakFile::gPakResult == RESULT_EMPTY_PAK_FILE)
			{
				mPakStatus->SetLabel("Pak File is Empty");
			}
			else if (PakFile::gPakResult == RESULT_EMPTY_PATH)
			{
				mPakStatus->SetLabel("Empty Relative Path");
			}
			else if (PakFile::gPakResult == RESULT_FAILED_CREATE_EXTRACTED)
			{
				mPakStatus->SetLabel("Failed to create extracted file");
			}
			else if (PakFile::gPakResult == RESULT_FAILED_TRUNCATED_FILE)
			{
				mPakStatus->SetLabel("Truncated File");
			}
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
