#include <filesystem>
#include <iomanip>
#include <sstream>
#include "FileManager.h"

namespace fs = std::filesystem;

/**
 * Function: FormatDate
 * Description: Converts a filesystem file_time_type into a human-readable string.
 * Parameters: ftime - The last write time of the file.
 * Return: A string formatted as YYYY-MM-DD HH:MM:SS.
 */
std::string FormatDate(fs::file_time_type ftime) {
    auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        ftime - fs::file_time_type::clock::now() + std::chrono::system_clock::now()
    );
    std::time_t tt = std::chrono::system_clock::to_time_t(sctp);
    std::tm *gmt = std::localtime(&tt);
    std::stringstream buffer;
    buffer << std::put_time(gmt, "%Y-%m-%d %H:%M:%S");
    return buffer.str();
}

/**
 * Function: FileManager (Constructor)
 * Description: Initializes the main window, UI components, and event bindings.
 * Parameters: title - The text displayed in the window title bar.
 * Return: N/A (Constructor)
 */
FileManager::FileManager(const wxString& title)
    : wxFrame(NULL, wxID_ANY, title, wxDefaultPosition, wxSize(800, 600)),
        isCutOperation(false)
{
    CreateStatusBar();          // Create a status bar at the bottom of the window
    SetStatusText("Ready");

    clipboardPath = "";
    // Create address bar
    // wxTE_PROCESS_ENTER: Please notify when the user presses Enter
    pathCtrl = new wxTextCtrl(this, wxID_ANY, "/", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);

    fileList = new wxListView(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
    // Add column headers to the file list
    fileList->AppendColumn("Name", wxLIST_FORMAT_LEFT, 250);
    fileList->AppendColumn("Size", wxLIST_FORMAT_RIGHT, 100);
    fileList->AppendColumn("Type", wxLIST_FORMAT_LEFT, 100);
    fileList->AppendColumn("Date", wxLIST_FORMAT_LEFT, 200);

    // Layout Manager
    // It wraps around the address bar and list like a container,
    // ensuring that the components inside can also expand as the window is stretched.
    wxBoxSizer *mainSizer = new wxBoxSizer(wxVERTICAL);
    mainSizer->Add(pathCtrl, 0, wxEXPAND | wxALL, 5);
    mainSizer->Add(fileList, 1, wxEXPAND | wxALL, 5);
    SetSizer(mainSizer);

    currentPath = fs::current_path().string();

    fileList->Bind(wxEVT_LIST_ITEM_ACTIVATED, &FileManager::OnItemActivated, this);
    pathCtrl->Bind(wxEVT_TEXT_ENTER, &FileManager::OnPathEnter, this);

    wxMenuBar *menuBar = new wxMenuBar;
    wxMenu *fileMenu = new wxMenu;
    fileMenu->Append(wxID_NEW, "&New Folder\tCtrl-N");
    fileMenu->Append(wxID_EDIT, "Re&name\tCtrl-E");
    fileMenu->Append(wxID_DELETE, "&Delete\tDel");
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_COPY, "&Copy\tCtrl-C");
    fileMenu->Append(wxID_CUT, "Cu&t\tCtrl-X");
    fileMenu->Append(wxID_PASTE, "&Paste\tCtrl-V");
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_EXIT, "E&xit");

    wxMenu *helpMenu = new wxMenu;
    helpMenu->Append(wxID_ABOUT, "&About");

    menuBar->Append(fileMenu, "&File");
    menuBar->Append(helpMenu, "&Help");
    SetMenuBar(menuBar);

    // Associate menu items (such as "Delete") with specific code functions (OnDelete)
    Bind(wxEVT_MENU, &FileManager::OnNewFolder, this, wxID_NEW);
    Bind(wxEVT_MENU, &FileManager::OnRename, this, wxID_EDIT);
    Bind(wxEVT_MENU, &FileManager::OnDelete, this, wxID_DELETE);
    Bind(wxEVT_MENU, &FileManager::OnCopy, this, wxID_COPY);
    Bind(wxEVT_MENU, &FileManager::OnCut, this, wxID_CUT);
    Bind(wxEVT_MENU, &FileManager::OnPaste, this, wxID_PASTE);
    Bind(wxEVT_MENU, &FileManager::OnExit, this, wxID_EXIT);
    Bind(wxEVT_MENU, &FileManager::OnAbout, this, wxID_ABOUT);

    RefreshFileList();
}

/**
 * Function: OnPathEnter
 * Description: Handles the event when a user presses Enter in the address bar.
 * Parameters: event - The command event triggered by the text control.
 * Return: void
 */
void FileManager::OnPathEnter(wxCommandEvent& event) {
    std::string newPath = pathCtrl->GetValue().ToStdString();
    if (fs::exists(newPath) && fs::is_directory(newPath)) {
        currentPath = newPath;
        RefreshFileList();
    } else {
        wxMessageBox("Path does not exist or is not a directory.", "Error", wxICON_ERROR);
        pathCtrl->SetValue(currentPath);
    }
}

/**
 * Function: RefreshFileList
 * Description: Reads the current directory and updates the UI list view.
 * Parameters: None.
 * Return: void
 */
void FileManager::RefreshFileList() {
    fileList->DeleteAllItems();             // Clear old content before refreshing
    pathCtrl->SetValue(currentPath);

    if (fs::path(currentPath).has_parent_path() && currentPath != "/") {
        long index = fileList->InsertItem(0, "..");
        fileList->SetItem(index, 2, "<DIR>");
    }

    try {
        for (const auto& entry : fs::directory_iterator(currentPath)) {
            wxString name = entry.path().filename().string();
            if (name.StartsWith(".")) continue; // Filter out hidden files that start with a dot

            long index = fileList->InsertItem(fileList->GetItemCount(), name);

            try {
                fileList->SetItem(index, 3, FormatDate(entry.last_write_time()));
            } catch (...) {
                fileList->SetItem(index, 3, "Unknown");
            }

            // Folder or file?
            if (entry.is_directory()) {
                fileList->SetItem(index, 1, "");
                fileList->SetItem(index, 2, "<DIR>");
            } else {
                fileList->SetItem(index, 1, std::to_string(entry.file_size()));
                fileList->SetItem(index, 2, "File");
            }
        }
    } catch (const std::exception& ex) {
        wxMessageBox(ex.what(), "Error", wxICON_ERROR);
    }
}

/**
 * Function: OnItemActivated
 * Description: Handles double-clicking an item to enter a folder or open a file.
 * Parameters: event - The list event containing the index of the activated item.
 * Return: void
 */
void FileManager::OnItemActivated(wxListEvent& event) {
    long index = event.GetIndex();
    wxString name = fileList->GetItemText(index);
    fs::path selectedPath = fs::path(currentPath) / name.ToStdString();

    if (name == "..") {
        currentPath = fs::path(currentPath).parent_path().string();
        RefreshFileList();
    }
    else if (fs::is_directory(selectedPath)) {
        currentPath = selectedPath.string();
        RefreshFileList();
    }
    else {
        wxLaunchDefaultApplication(selectedPath.string());
    }
}

/**
 * Function: OnExit
 * Description: Terminates the application by closing the main window.
 * Parameters: event - The menu command event triggered by selecting Exit.
 * Return: void
 */
void FileManager::OnExit(wxCommandEvent& event) {
    Close(true);
}

/**
 * Function: OnAbout
 * Description: Displays a dialog box with information about the application and the author.
 * Parameters: event - The menu command event triggered by selecting About.
 * Return: void
 */
void FileManager::OnAbout(wxCommandEvent& event) {
    wxMessageBox("CS3307 FileManager\nDesigned by Junqi(Terry) Zheng", "About", wxICON_INFORMATION);
}

/**
 * Function: OnNewFolder
 * Description: Prompts the user for a name and creates a new directory.
 * Parameters: event - The menu command event.
 * Return: void
 */
void FileManager::OnNewFolder(wxCommandEvent& event) {
    wxTextEntryDialog dialog(this, "Enter folder name:", "New Folder");
    if (dialog.ShowModal() == wxID_OK) {
        fs::path newPath = fs::path(currentPath) / dialog.GetValue().ToStdString();
        try {
            if (!fs::create_directory(newPath)) {
                wxMessageBox("Folder already exists!", "Error", wxICON_ERROR);
            }
            RefreshFileList();
        } catch (const std::exception& ex) {
            wxMessageBox(ex.what(), "Error", wxICON_ERROR);
        }
    }
}

/**
 * Function: OnDelete
 * Description: Deletes the selected file/folder after user confirmation.
 * Parameters: event - The menu command event.
 * Return: void
 */
void FileManager::OnDelete(wxCommandEvent& event) {
    long itemIndex = fileList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (itemIndex == -1) return; // delete without selecting any files

    wxString name = fileList->GetItemText(itemIndex);
    if (name == "..") return;

    int answer = wxMessageBox("Are you sure you want to delete " + name + "?",
                              "Confirm Delete", wxYES_NO | wxICON_WARNING);

    if (answer == wxYES) {
        try {
            fs::remove_all(fs::path(currentPath) / name.ToStdString());
            RefreshFileList();
        } catch (const std::exception& ex) {
            wxMessageBox(ex.what(), "Error", wxICON_ERROR);
        }
    }
}

/**
 * Function: OnRename
 * Description: Prompts the user to enter a new name for the selected file or folder and performs the rename.
 * Parameters: event - The menu command event triggered by selecting Rename.
 * Return: void
 */
void FileManager::OnRename(wxCommandEvent& event) {
    long itemIndex = fileList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (itemIndex == -1) return; // rename without selecting any files

    wxString originalName = fileList->GetItemText(itemIndex);
    if (originalName == "..") return;

    wxTextEntryDialog dialog(this, "Enter new name:", "Rename", originalName);
    if (dialog.ShowModal() == wxID_OK) {
        try {
            fs::rename(fs::path(currentPath) / originalName.ToStdString(),
                       fs::path(currentPath) / dialog.GetValue().ToStdString());
            RefreshFileList();
        } catch (const std::exception& ex) {
            wxMessageBox(ex.what(), "Error", wxICON_ERROR);
        }
    }
}

/**
 * Function: OnCopy
 * Description: Marks the selected file path for a copy operation.
 * Parameters: event - The menu command event.
 * Return: void
 */
void FileManager::OnCopy(wxCommandEvent& event) {
    long itemIndex = fileList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (itemIndex == -1) return; // copy without selecting any files

    wxString nameCopyFile = fileList->GetItemText(itemIndex);
    if (nameCopyFile == "..") return;

    clipboardPath = (fs::path(currentPath) / nameCopyFile.ToStdString()).string();
    isCutOperation = false; // copy: True; cut: False;
    SetStatusText("Copied: " + nameCopyFile);
}

/**
 * Function: OnCut
 * Description: Records the selected file's path into the virtual clipboard and marks it for a move (cut) operation.
 * Parameters: event - The menu command event triggered by selecting Cut.
 * Return: void
 */
void FileManager::OnCut(wxCommandEvent& event) {
    long itemIndex = fileList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (itemIndex == -1) return; // cut without selecting any files

    wxString nameCutFile = fileList->GetItemText(itemIndex);
    if (nameCutFile == "..") return;

    clipboardPath = (fs::path(currentPath) / nameCutFile.ToStdString()).string();
    isCutOperation = true; // cut: True; copy: False;
    SetStatusText("Cut: " + nameCutFile);
}

/**
 * Function: OnPaste
 * Description: Executes the copy or move operation using the virtual clipboard.
 * Parameters: event - The menu command event.
 * Return: void
 */
void FileManager::OnPaste(wxCommandEvent& event) {
    if (clipboardPath.empty()) return; // no files in clipboard

    fs::path source(clipboardPath);
    fs::path destination = fs::path(currentPath) / source.filename();

    try {
        if (fs::exists(destination)) {
            int ans = wxMessageBox("File exists. Overwrite?", "Confirm Overwrite", wxYES_NO | wxICON_QUESTION);
            if (ans == wxNO) return;
            fs::remove_all(destination);
        }

        if (isCutOperation) {
            fs::rename(source, destination);
            clipboardPath = "";
            SetStatusText("Moved successfully.");
        } else {
            fs::copy(source, destination, fs::copy_options::recursive);
            SetStatusText("Copied successfully.");
        }
        RefreshFileList();
    } catch (const std::exception& ex) {
        wxMessageBox(ex.what(), "Error", wxICON_ERROR);
    }
}

class MyApp : public wxApp {
public:
    virtual bool OnInit() {
        FileManager *fm = new FileManager("Junqi's FileManager");
        fm->Show(true); // Display window
        return true;
    }
};

wxIMPLEMENT_APP(MyApp); // Macro
