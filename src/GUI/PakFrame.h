#pragma once

#include <wx/wx.h>
#include <wx/checkbox.h>

enum PakAction
{
	ACTION_PACK,
	ACTION_UNPACK,
};

class PakFrame : public wxFrame
{
	enum
	{
		ID_OPEN_PAK_FOLDER_SEARCH = wxID_HIGHEST + 1,
		ID_OPEN_FOLDER_SEARCH,
		ID_TOGGLE_PASSWORD,
		ID_START_PACKING,
		ID_START_EXTRACTING,

	};

public:
	PakFrame();
	~PakFrame();

	wxTextCtrl* mPathPakCtrl;
	wxTextCtrl* mPathFolderCtrl;
	wxCheckBox* mUsePassword;
	wxStatusBar* mPakStatus;
	wxTextCtrl* mPasswordCtrl;
	wxButton* mPathPakButton;
	wxButton* mPathFolderButton;
	wxButton* mPackButton;
	wxButton* mUnpackButton;
	wxTimer mStatusTimer;
	int mAction;

private:

	void OnPakFolderChanged(wxCommandEvent& event);
	void OnOutFolderChanged(wxCommandEvent& event);
	void OnPasswordToggleChanged(wxCommandEvent& event);
	void OnPackingStart(wxCommandEvent& event);
	void OnExtractStart(wxCommandEvent& event);
	void OnStatusTimerOver(wxTimerEvent& event);
};