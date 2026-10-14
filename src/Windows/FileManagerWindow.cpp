#include "FileManagerWindow.h"
#include <imgui.h>
#include <imgui_stdlib.h>
#include <glad/glad.h>
#include <SDL3/SDL_version.h>
#include <glm/glm.hpp>
#include "WindowRegistry.h"
#include "Input/DropHandler.h"
#include "Input/Input.h"
#include <Font/IconsFontAwesome6.h>
#include "Geometry/ModelImporter.h"
#include "Utility/Json.h"
#include <thread>
#include "Utility/ImportableFormat.h"
#include "Components/SubComponents/Texture.h"
#include <Components/MeshRenderer.h>
#include <Scene/SceneManager.h>

FileManagerWindow::FileManagerWindow()
{
    this->name = "FileManager";
    DropHandler::Get().AddDropHandler(name, [this](DropContext ctx) { HandleDroppedFile(ctx.path); });
    DropHandler::Get().AddHoverHandler(name, [this](DropContext ctx) { hovered = true; });
    std::error_code ec;
    fs::path currentPath = FileSystem::CurrentPath(ec);
    if (ec) error = "Could not access Assets folder: " + ec.message();
    else if (!Navigate(currentPath.append(startDir))) Navigate(currentPath);
}

void FileManagerWindow::DrawWindow()
{
    if (!showWindow) return;

    bool open = false;

    ImGui::SetNextWindowSize(ImVec2(760, 500), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Assets manager", &showWindow))
    {
        ImGui::End();
        return;
    }

    if (hovered) {
        ImGui::SetWindowFocus();
        hovered = false;
    }
    position = ImGui::GetWindowPos();
    size = ImGui::GetWindowSize();

    fs::path pendingDir;
    std::error_code ec;

    if (loading) 
    {
        ImGui::OpenPopup("LoadingFile");

        ImGui::BeginPopup("LoadingFile");
        ImGui::ProgressBar(-1.0f * (float)ImGui::GetTime(), ImVec2(0.0f, 0.0f), loadingMessage.c_str());
        ImGui::EndPopup();
    }

    if (shouldShowDeleteOriginalPopup)
    {
        ImGui::OpenPopup("Delete original file");
        ShowDeleteOriginalPopup(selected);
    }

    {
        ImGui::BeginChild("ChildL", ImVec2(ImGui::GetContentRegionAvail().x * 0.7f, 0), ImGuiChildFlags_None | ImGuiChildFlags_ResizeX, ImGuiWindowFlags_HorizontalScrollbar);

        if (ImGui::Button(ICON_FA_ARROW_UP)) pendingDir = FileSystem::ParentOf(current);
        ImGui::SetItemTooltip("Navigate up");
        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_ARROW_ROTATE_RIGHT)) Reload();
        ImGui::SetItemTooltip("Refresh");
        ImGui::SameLine();

        ImGui::SetNextItemWidth(-80.0f);
        if (ImGui::InputText("##path", pathBuf, sizeof(pathBuf), ImGuiInputTextFlags_EnterReturnsTrue)) pendingDir = FileSystem::FromUtf8(pathBuf);

        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_HOUSE, ImVec2(20, 20)))
        {
            std::error_code ec;
            if (ec) error = "Could not access Assets folder: " + ec.message();
            else Navigate(FileSystem::CurrentPath(ec).append(startDir));
        }
        ImGui::SetItemTooltip("Go to Assets");

        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_FOLDER_OPEN, ImVec2(20, 20))) OpenFolder(current);
        ImGui::SetItemTooltip("Open folder in explorer");

        ImGui::SetNextItemWidth(220.0f);
        if (ImGui::InputTextWithHint("##filter", "Filter by name...", filterBuf, sizeof(filterBuf))) Filter();
        ImGui::SameLine();
        if (ImGui::Checkbox("Hidden", &filter.showHidden)) Filter();

        if (!error.empty()) ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", error.c_str());

        const float footerHeight = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
        const ImGuiTableFlags tableFlags =
            ImGuiTableFlags_Sortable | ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg | ImGuiTableFlags_ContextMenuInBody |
            ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersV | ImGuiTableFlags_SizingStretchProp;

        if (ImGui::BeginTable("##files", 3, tableFlags, ImVec2(0.0f, -footerHeight)))
        {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthStretch,
                3.0f, static_cast<ImGuiID>(SortColumn::Name));
            ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch,
                1.0f, static_cast<ImGuiID>(SortColumn::Size));
            ImGui::TableSetupColumn("Modified", ImGuiTableColumnFlags_WidthStretch,
                1.5f, static_cast<ImGuiID>(SortColumn::Modified));
            ImGui::TableHeadersRow();

            if (ImGuiTableSortSpecs* specs = ImGui::TableGetSortSpecs())
            {
                if (specs->SpecsDirty && specs->SpecsCount > 0)
                {
                    sortColumn = static_cast<SortColumn>(specs->Specs[0].ColumnUserID);
                    sortAscending = specs->Specs[0].SortDirection == ImGuiSortDirection_Ascending;
                    Sort();
                    specs->SpecsDirty = false;
                }
            }

            ImGuiListClipper clipper;
            clipper.Begin(visible.size());
            while (clipper.Step())
            {
                for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
                {
                    const FileEntry& e = entries[visible[row]];
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();

                    ImGui::PushID(row);
                    const std::string label = (e.isDir ? ICON_FA_FOLDER " " : ICON_FA_FILE " ") + e.name;
                    const bool isSelected = (e.path == selected);

                    if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick))
                    {
                        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                        {
                            if (e.isDir) pendingDir = e.path;
                            else
                            {
                                selected = e.path;
                                open = true;
                            }
                        }
                        else if (!e.isDir) selected = e.path;
                    }
                    ImGui::OpenPopupOnItemClick("##TableItemPopup", ImGuiPopupFlags_MouseButtonRight);
                    auto ctxRes = ShowContextMenu(e.path, e.isDir);
                    switch (ctxRes)
                    {
                    case OPEN:
                        open = true;
                        break;
                    case DEL:
                        ImGui::OpenPopup("Confirm delete");
                        break;
                    case RENAME:
                        ImGui::OpenPopup("Rename item");
                        break;
                    case NONE:
                    default:
                        break;
                    }

                    if (!ShowDeletePopup(e.path)) ShowRenamePopup(e.path);

                    ImGui::PopID();

                    ImGui::TableNextColumn();
                    if (!e.isDir) ImGui::TextUnformatted(FileSystem::FormatSize(e.size).c_str());

                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(FileSystem::FormatTime(e.modified).c_str());
                }
            }
            ImGui::EndTable();

            if (!ImGui::IsAnyItemHovered()) ImGui::OpenPopupOnItemClick("##TableEmptyPopup", ImGuiPopupFlags_MouseButtonRight);

            ShowContextMenu(current, true, true);
        }

        ImGui::EndChild();
    }

	ImGui::SameLine();

    {
		ImGui::BeginChild("ChildR", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_None);
        
        const std::string selName = selected.empty() ? "No file selected" : FileSystem::ToUtf8(selected.filename());
        ImGui::SeparatorText(selName.c_str());
        
        if (!selected.empty())
        {
            const auto extension = selected.extension();
            if (!extension.empty())
            {
                ImGui::Text("Extension: %s", FileSystem::ToUtf8(extension).c_str());
                if (ImportableFormat::IsImportable(extension.string()))
                {
                    ImGui::SameLine();
					
                    std::string targetExt = ImportableFormat::GetImportExtension(extension.string());
                    char buf[64];
                    std::snprintf(buf, sizeof(buf), ICON_FA_FILE_IMPORT "Import as %s", targetExt.c_str());

                    if (ImGui::Button(buf)) ImGui::OpenPopup("Delete original file");
                }
            }

            ImGui::Separator();

            bool exists = FileSystem::IsFile(selected, ec);
            if (exists && !ec)
            {
                const auto size = FileSystem::GetSize(selected, ec);
                if (ec) error = "Error accessing size of \n" + FileSystem::ToUtf8(selected) + "\n: " + ec.message();
                else ImGui::Text("Size: %s | %lld B", FileSystem::FormatSize(size).c_str(), static_cast<long long>(size));
            }
            else if (ec) error = "Error accessing \n" + FileSystem::ToUtf8(selected) + "\n: " + ec.message();

            ImGui::Separator();

            const std::string fullPath = FileSystem::ToUtf8(FileSystem::GetAbsolute(selected, ec));
            if (fullPath.empty() || ec) error = "Error resolving absolute path of \"" + FileSystem::ToUtf8(selected) + "\"" + (ec ? ": " + ec.message() : "");
            else 
            {
                ImGui::Text("Path:");
                ImGui::TextWrapped("%s", fullPath.c_str());
            }
        }

        ImGui::Spacing();
        ImGui::Spacing();

        ImGui::BeginDisabled(selected.empty() || !FileSystem::Exists(selected, ec));

        if (ImGui::Button(ICON_FA_FILE_PEN, ImVec2(-1.0f, 0.0f))) open = true;
        ImGui::SetItemTooltip("Open the file");

        ImGui::Spacing();

        if (ImGui::Button(ICON_FA_FOLDER_OPEN, ImVec2(-1.0f, 0.0f))) OpenFolder(selected);
        ImGui::SetItemTooltip("Find the file in explorer");

        ImGui::Spacing();

        if (ImGui::Button(ICON_FA_TRASH, ImVec2(-1.0f, 0.0f)) || Input::GetKeyDown(SDL_SCANCODE_DELETE)) ImGui::OpenPopup("Confirm delete");
        ImGui::SetItemTooltip("Delete the file");

        ImGui::EndDisabled();

        if (!ShowDeletePopup(selected)) ShowDeleteOriginalPopup(selected);

		ImGui::EndChild();
    }

    ImGui::End();

    if (!pendingDir.empty()) Navigate(pendingDir);

    if (open && !selected.empty())
        if (ec = FileSystem::Open(selected, false))
            error = "Cannot open \"" + FileSystem::ToUtf8(selected) + "\": " + ec.message();
    
    if (!toDelete.empty())
    {
        std::vector<std::error_code> errors;
        for (const auto& f : toDelete)
        {
            ec = FileSystem::Delete(f);
            if (ec) errors.push_back(ec);
        }
        if (!errors.empty()) 
        {
            std::string err = "Error deleting the file: ";
            for (const auto& e : errors) {
                err.append(e.message());
                if (e != errors.back()) err.append("\n");
            }
        }
        toDelete.clear();
        Reload();
    }
}

bool FileManagerWindow::IsInsideWindow(Vector2 pos)
{
    return pos.x >= position.x &&
        pos.x <= position.x + size.x &&
        pos.y >= position.y &&
        pos.y <= position.y + size.y;
}

bool FileManagerWindow::Navigate(const fs::path& dir)
{
    std::error_code ec;
    fs::path resolved = FileSystem::Resolve(dir, ec);
    if (ec)
    {
        error = "Cannot open \"" + FileSystem::ToUtf8(dir) + "\": " + ec.message();
        return false;
    }

    current = std::move(resolved);
    selected.clear();
    std::snprintf(pathBuf, sizeof(pathBuf), "%s", FileSystem::ToUtf8(current).c_str());
    Reload();
    return true;
}

void FileManagerWindow::SetExtensions(std::vector<std::string> extensions)
{
    for (auto& e : extensions) e = FileSystem::ToLower(e);
    filter.extensions = std::move(extensions);
    Filter();
}

void FileManagerWindow::HandleDroppedFile(fs::path path)
{
    std::error_code ec;
    if (!FileSystem::Exists(path, ec) || !FileSystem::IsFile(path, ec)) return;
    fs::path newPath = current / path.filename();
    if (FileSystem::Exists(newPath, ec)) return;

    CopyOrCutFile(path, newPath);
    
    selected = newPath;
    if (ImportableFormat::IsImportable(newPath.extension().string())) shouldShowDeleteOriginalPopup = true;
    else Reload();
}

void FileManagerWindow::ImportFile(fs::path path, bool deleteAfter)
{
	std::string ext = path.extension().string();
	char buf[32];
	std::snprintf(buf, sizeof(buf), "Importing %s file...", ext.c_str());
	SetLoading(true, buf);
    fs::path newPath = current / path.filename();
    std::error_code ec;

    fs::path imported = newPath;
    
    if (!ImportableFormat::IsImportable(ext)) {
        error = "Unsupported file format: " + ext;
        SetLoading(false);
        return;
    }

    std::string targetExt = ImportableFormat::GetImportExtension(ext);
    
    if (targetExt == ".sem") // Mesh
    {
        auto model = ModelImporter::Get().Load(path.string());
        if (!model)
		{
            error = "Could not import file \"" + FileSystem::ToUtf8(path) + "\"";
			SetLoading(false);
			return;
		}
        CreateImported3DModel(path);
        imported.replace_extension(targetExt);
        Json::Save(imported.string().c_str(), *model);
    }
	else if (targetExt == ".set") // Texture
    {
        auto texture = Texture();
        if (!texture.Load(path.string()))
		{
			error = "Could not import file \"" + FileSystem::ToUtf8(path) + "\"";
			SetLoading(false);
			return;
		}
        auto& selectedObjects = SelectionManager::Get().GetSelection();
        for (auto& o : selectedObjects)
        {
            MeshRenderer* renderer;
            if (auto& renderer = o->TryGetComponent(Mesh))
            {

            }
        }
            //if (o->TryGetComponent()->materials[0]->Slot(TextureType::Ambient).SetPath(path.string());
        imported.replace_extension(targetExt);
        Json::Save(imported.string().c_str(), texture);
    }

    if (!FileSystem::Exists(imported, ec) || !FileSystem::IsFile(imported, ec))
    {
        SetLoading(false);
        return;
    }
    if (deleteAfter && FileSystem::Exists(newPath, ec)) toDelete.push_back(newPath);
    //if (deleteAfter && FileSystem::Exists(newPath, ec)) ec = FileSystem::Delete(newPath);
    //if (ec) error = "Could not delete file \"" + FileSystem::ToUtf8(newPath) + "\": " + ec.message();
    selected = imported;
    Reload();
    SetLoading(false);
}

void FileManagerWindow::ImportFileTask(fs::path path, bool deleteAfter)
{
    std::thread task([this, path, deleteAfter] { ImportFile(path, deleteAfter); });
    if (task.joinable()) task.detach();
}

ContextMenuResult FileManagerWindow::ShowContextMenu(fs::path path, bool isDir, bool clickedOnEmpty)
{
    ContextMenuResult ctxRes = NONE;
    bool popupOpen = false;
    if (clickedOnEmpty) popupOpen = ImGui::BeginPopup("##TableEmptyPopup");
    else popupOpen = ImGui::BeginPopup("##TableItemPopup");

    if (popupOpen)
    {
        if (!isDir) 
        {
            selected = path;
            if (ImGui::MenuItem(ICON_FA_FILE_PEN "Open"))
            {
                ctxRes = OPEN;
                ImGui::CloseCurrentPopup();
            }
        }
        
        if (ImGui::MenuItem(ICON_FA_FOLDER_OPEN "Find in explorer"))
        {
            OpenFolder(path);
            ImGui::CloseCurrentPopup();
        }

        if (isDir || clickedOnEmpty) {
            if (ImGui::MenuItem(ICON_FA_PASTE "Paste"))
            {
                fs::path dest = path / copyData.src.filename();
                CopyOrCutFile(copyData.src, dest, copyData.cut);
                Reload();
                ImGui::CloseCurrentPopup();
            }

        }

        if (clickedOnEmpty) 
        {
            if (ImGui::MenuItem(ICON_FA_FOLDER_PLUS "Create folder"))
            {
                std::error_code ec;
                ec = FileSystem::CreateDir(current / "New folder");
                if (ec) error = "Could not create folder: " + ec.message();
                Reload();
                ImGui::CloseCurrentPopup();
            }
        }
        else
        {
            if (ImGui::MenuItem(ICON_FA_COPY "Copy"))
            {
                copyData = CopyData{ path, false };
                ImGui::CloseCurrentPopup();
            }
            if (ImGui::MenuItem(ICON_FA_SCISSORS "Cut"))
            {
                copyData = CopyData{ path, true };
                ImGui::CloseCurrentPopup();
            }
            if (ImGui::MenuItem(ICON_FA_PEN "Rename")) 
            {
                ctxRes = RENAME;
                ImGui::CloseCurrentPopup();
            }
            if (ImGui::MenuItem(ICON_FA_TRASH "Delete"))
            {
                ctxRes = DEL;
                ImGui::CloseCurrentPopup();
            }
        }
        
        ImGui::EndPopup();
    }

    return ctxRes;
}

bool FileManagerWindow::ShowDeletePopup(fs::path path)
{
    bool deleted = false;
    std::error_code ec;
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Confirm delete", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Are you sure you want to delete:");
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        ImGui::TextWrapped(path.filename().string().c_str());
        if (!FileSystem::IsFile(path, ec)) ImGui::Text("And all its contents.");
		ImGui::PopStyleColor();
        ImGui::Text("This cannot be undone.");
        ImGui::Separator();

        if (ImGui::Button("Delete", ImVec2(120, 0))) {
            toDelete.push_back(path);
            //ec = FileSystem::Delete(path);
            //if (ec) error = "Could not delete file \"" + FileSystem::ToUtf8(path) + "\": " + ec.message();
            ImGui::CloseCurrentPopup();
            Reload();
            deleted = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();

    }
    return deleted;
}

void FileManagerWindow::ShowDeleteOriginalPopup(fs::path path)
{
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Delete original file", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Do you want to keep a copy of the original %s file on the current folder:", path.extension().string().c_str());
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        //ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", path.string().c_str());
        ImGui::TextWrapped(path.string().c_str());
        ImGui::PopStyleColor();
        ImGui::Text("This cannot be undone.");
        ImGui::Separator();

        if (ImGui::Button("Don't keep", ImVec2(120, 0))) {
            ImportFileTask(path, true);
            ImGui::CloseCurrentPopup();
            shouldShowDeleteOriginalPopup = false;
            Reload();
        }
        ImGui::SameLine();
        if (ImGui::Button("Keep", ImVec2(120, 0))) {
            ImportFileTask(path, false);
            ImGui::CloseCurrentPopup();
            shouldShowDeleteOriginalPopup = false;
            Reload();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel import", ImVec2(120, 0))) {
            ImGui::CloseCurrentPopup();
            shouldShowDeleteOriginalPopup = false;
            Reload();
        }

        ImGui::EndPopup();
    }
}

void FileManagerWindow::ShowRenamePopup(fs::path path)
{
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Rename item", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        static std::string name;
        if (ImGui::IsWindowAppearing()) name = path.filename().string();
        ImGui::InputText("Name", &name);

        ImGui::Separator();

        if (ImGui::Button("Rename", ImVec2(120, 0)))
        {
            if (!name.empty())
            {
                std::error_code ec;
                ec = FileSystem::Rename(path, name);
                if (ec) error = "Could not rename file to \"" + name + "\": " + ec.message();

                ImGui::CloseCurrentPopup();
                Reload();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}


void FileManagerWindow::CopyOrCutFile(fs::path sourcePath, fs::path destinationPath, bool cut)
{
    if (cut) FileSystem::Cut(sourcePath, destinationPath);
    else FileSystem::Copy(sourcePath, destinationPath);
}

void FileManagerWindow::OpenFolder(fs::path path)
{
    std::error_code ec = FileSystem::Open(path, true);
    if (ec) error = "Could not open folder \"" + FileSystem::ToUtf8(path) + "\": " + ec.message();
}

void FileManagerWindow::SetLoading(bool loading, const char* message)
{
	this->loading = loading;
	loadingMessage = (message && message != "") ? message : "Loading...";
}

void FileManagerWindow::Reload()
{
    error.clear();
    std::error_code ec;
    entries = FileSystem::ListDirectory(current, ec);
    if (ec) error = "Cannot read directory: " + ec.message();
    if (!FileSystem::Exists(selected, ec)) selected.clear();
    Sort();
}

void FileManagerWindow::Sort()
{
    FileSystem::Sort(entries, sortColumn, sortAscending);
    Filter();
}

void FileManagerWindow::Filter()
{
    filter.text = filterBuf;
    visible = FileSystem::Filter(entries, filter);
}

void FileManagerWindow::CreateImported3DModel(fs::path path)
{
    auto model = ModelImporter::Get().Load(path.string());
    if (model && !model->meshes.empty())
    {
        std::string name = path.stem().string();

        auto& gameObject = std::make_shared<GameObject>();

        gameObject->SetName(name);
        gameObject->transform->position = { 0.0f, 0.0f, 0.0f };
        gameObject->transform->scale = { 1.0f, 1.0f, 1.0f };
        gameObject->AddComponent<MeshRenderer>();

        auto& renderer = gameObject->GetComponent<MeshRenderer>();
        renderer->meshes = model->meshes;

        for (int i = 0; i < model->meshes.size(); ++i)
            gameObject->AddComponent(renderer->meshes[i]);

        for (auto& m : model->materials)
            renderer->materials.push_back(std::make_shared<Material>(*m));

        for (int i = 0; i < renderer->materials.size(); ++i)
        {
            // Hardcoded until drag & drop of the textures is done
            renderer->materials[i]->Slot(TextureType::Diffuse).SetPath("Assets/Meshes/Watch_tower_Base_color.dds");
            renderer->materials[i]->Slot(TextureType::Ambient).SetPath("Assets/Meshes/Watch_tower_Mixed_AO.png");
            renderer->materials[i]->Slot(TextureType::Normal).SetPath("Assets/Meshes/Watch_tower_Normal.png");
            gameObject->AddComponent(renderer->materials[i]);
        }
        SceneManager::GetActiveScene()->AddGameObject(gameObject);
    }
}

// Auto-registration of the ConfigurationWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<FileManagerWindow>(); });
}