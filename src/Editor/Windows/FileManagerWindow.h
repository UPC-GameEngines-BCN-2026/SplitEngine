#pragma once
#include "WindowsManager.h"
#include "Utility/FileSystem.h"
#include "Components/SubComponents/Texture.h"
#include <Components/Material.h>
#include <string>
#include <vector>
#include <unordered_map>

namespace Editor
{
    using namespace Engine;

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
        void ImportFile(fs::path path);
        void ImportFileTask(fs::path path, bool deleteAfter);

        ContextMenuResult ShowContextMenu(fs::path path, bool isDir, bool clickedOnEmpty = false);

        bool ShowDeletePopup(fs::path path);
        void ShowDeleteOriginalPopup(fs::path path);
        void ShowRenamePopup(fs::path path);

        void CopyOrCutFile(fs::path sourcePath, fs::path destinationPath, bool cut = false);

        void OpenFolder(fs::path path);

        void SetLoading(bool loading, const char* message = "");

        const std::string GetFileLabel(const FileEntry& entry);

        const fs::path& GetSelected() const { return selected; }
        const fs::path& GetDirectory() const { return current; }

    private:
        void WindowSetUp();
        void Reload();
        void Sort();
        void Filter();
        void MoveFiles();
        void DeleteFiles();
        void LoadingDeletingPopUp();
        void FilesChild();
        void TreeChild();
        void DrawToolbar();
        void DrawBreadcrumb();
        void DrawFiles();
        void DrawFile(const FileEntry& entry, int index);
        void ProjectFolderTree(const fs::path& path);

        void SelectEntry(const FileEntry& entry);
        void ActivateEntry(const FileEntry& entry);
        void AcceptMoveDrop(const fs::path& destinationFolder);

        void CreateFolder();
        void CreateScene();
        void CreateMaterial();
        void CreateImported3DModel(UID id);
        void CreateImportedMaterial(const std::vector<std::shared_ptr<Material>>& materials, const fs::path& folder);

        void StartCreateScript();
        void DrawNewScriptItem();
        void ConfirmCreateScript();
        void CompileScripts();

        void SelectPath(const fs::path& path, bool isDir = false);
        void ClearAllSelection();
        void SyncSelectionWithManager();

        void CollectUIDs(const fs::path& path, std::vector<UID>& out);

    private:
        fs::path assetsPath;

        fs::path current;
        fs::path selected;
        fs::path pendingDir;

        std::vector<FileEntry> entries;
        std::vector<int> visible;
        std::string error;

        std::vector<fs::path> toDelete;
        std::unordered_map<fs::path, fs::path> toMove; // source, destination
        std::error_code ec;

        CopyData copyData;
        FilterOptions filter;
        SortColumn sortColumn = SortColumn::Name;

        bool sortAscending = true;
        char pathBuf[1024] = {};
        char filterBuf[128] = {};

        bool shouldShowDeleteOriginalPopup = false;

        uint64_t syncedVersion = 0;

        bool loading = false;
        std::string loadingMessage;

        bool hovered = false;
        bool openFile = false;

        ImVec2 position;
        ImVec2 size;
        float iconFileSize = 80.0f;

        bool creatingScript = false;
        bool focusNewScript = false;
        std::string newScriptName;

    public:
        bool anyItemHovered = false;
    };
}