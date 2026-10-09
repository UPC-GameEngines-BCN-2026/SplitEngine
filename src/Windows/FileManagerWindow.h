#pragma once
#include "WindowsManager.h"
#include "Utility/FileSystem.h"
#include <string>
#include <vector>

enum ContextMenuResult {
    OPEN,
    DEL,
    RENAME,
    NONE
};

struct CopyData {
    fs::path src;
    bool cut = false;
};

class FileManagerWindow : public WindowsManager
{
public:
	FileManagerWindow();

	void DrawWindow() override;
	bool IsInsideWindow(Vector2 pos) override;

	bool Navigate(const fs::path& dir);

    void SetExtensions(std::vector<std::string> extensions);

    void HandleDroppedFile(fs::path path);
    void ImportFbxFile(fs::path path, bool deleteAfter);
    void ImportFbxFileTask(fs::path path, bool deleteAfter);

    ContextMenuResult ShowContextMenu(fs::path path, bool isDir, bool clickedOnEmpty = false);
    
    bool ShowDeletePopup(fs::path path);
    void ShowDeleteFbxPopup(fs::path path);
    void ShowRenamePopup(fs::path path);

    void CopyOrCutFile(fs::path sourcePath, fs::path destinationPath, bool cut = false);

    void OpenFolder(fs::path path);

	const fs::path& GetSelected() const { return selected; }
	const fs::path& GetDirectory() const { return current; }

private:
    void Reload();
    void Sort();
    void Filter();

    const std::string startDir = "Assets";

    fs::path current;
    fs::path selected;
    std::vector<FileEntry> entries;
    std::vector<int> visible;
    std::string error;

    std::vector<fs::path> toDelete;

    CopyData copyData;
    FilterOptions filter;
    SortColumn sortColumn = SortColumn::Name;
    bool sortAscending = true;
    char pathBuf[1024] = {};
    char filterBuf[128] = {};

	bool shouldShowDeleteFbxPopup = false;
	bool loadingFbx = false;

	bool hovered = false;

	ImVec2 position;
	ImVec2 size;
};