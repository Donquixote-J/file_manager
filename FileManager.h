#ifndef FILEMANAGER_HPP
#define FILEMANAGER_HPP
#include <wx/wx.h>
#include <wx/listctrl.h>
#include <string>

class FileManager : public wxFrame {
public:
    FileManager(const wxString& title);

private:
    wxListView *fileList;       // Display file information
    wxTextCtrl *pathCtrl;       // Display and input path
    std::string currentPath;    // Which folder are you currently browsing?
    // Clipboard
    std::string clipboardPath;
    bool isCutOperation;

    // Event handling
    void OnPathEnter(wxCommandEvent& event);
    void RefreshFileList();
    void OnItemActivated(wxListEvent& event);
    void OnExit(wxCommandEvent& event);
    void OnAbout(wxCommandEvent& event);
    void OnNewFolder(wxCommandEvent& event);
    void OnDelete(wxCommandEvent& event);
    void OnRename(wxCommandEvent& event);
    void OnCopy(wxCommandEvent& event);
    void OnCut(wxCommandEvent& event);
    void OnPaste(wxCommandEvent& event);
};

#endif