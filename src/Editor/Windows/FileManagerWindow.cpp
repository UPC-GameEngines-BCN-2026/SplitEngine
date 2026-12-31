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
#include "Utility/Json.h"
#include <thread>
#include "Utility/ImportableFormat.h"
#include "Components/SubComponents/Texture.h"
#include <Components/MeshRenderer.h>
#include <Geometry/Model.h>
#include <Components/CameraComponent.h>
#include <Scene/SceneManager.h>
#include <Utility/MainThread.h>
#include <PrintLog/Log.h>
#include <Utility/AssetRegistry.h>
#include <Font/EditorIcons.h>
#include <Resources/ResourceManager.h>
#include <Component/ComponentRegistry.h>
#include <Modules/ScriptModule.h>
#include <Utility/SelectionManager.h>
#include <Widgets/SelectionUtils.h>

namespace Editor
{
    using namespace Engine;

    FileManagerWindow::FileManagerWindow()
    {
        this->name = "FileManager";
        DropHandler::Get().AddDropHandler(name, [this](DropContext ctx) { HandleDroppedFile(ctx.path); });
        DropHandler::Get().AddHoverHandler(name, [this](DropContext ctx) { hovered = true; });
        std::error_code ec;
        fs::path currentPath = FileSystem::BasePath(ec);
        if (ec) error = "Could not access Assets folder: " + ec.message();
        else if (!Navigate(currentPath / FileSystem::ASSETS_FOLDER_NAME)) Navigate(currentPath);

        assetsPath = FileSystem::AssetsPath(ec);
    }

    void FileManagerWindow::DrawWindow()
    {
        EditorIcons::Get().Update();

        if (!showWindow) return;

        openFile = false;

        ImGui::SetNextWindowSize(ImVec2(760, 500), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("Assets", &showWindow))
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

        ec.clear();

        SyncSelectionWithManager();

        LoadingDeletingPopUp();
        WindowSetUp();

        if (!selected.empty()
            && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)
            && Input::GetKeyDown(SDL_SCANCODE_DELETE))
            ImGui::OpenPopup("Confirm delete");

        ShowDeletePopup(selected);

        ImGui::End();

        if (!pendingDir.empty()) Navigate(pendingDir);

        if (openFile && !selected.empty())
            if (ec = FileSystem::Open(selected, false))
                error = "Cannot open \"" + FileSystem::ToUtf8(selected) + "\": " + ec.message();
    
        DeleteFiles();
        MoveFiles();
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

        fs::path relativePath = current.lexically_relative(assetsPath);
        std::string displayPath = "Assets";

        if (!relativePath.empty() && relativePath != ".")
            displayPath += "/" + relativePath.string();

        std::snprintf(pathBuf, sizeof(pathBuf), "%s", displayPath.c_str());

        pendingDir.clear();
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
    
        SelectPath(newPath);
        if (ImportableFormat::IsImportable(newPath.extension().string())) shouldShowDeleteOriginalPopup = true;
        else Reload();
    }

    void FileManagerWindow::ImportFile(fs::path path)
    {
        const std::string ext = path.extension().string();
        if (!ImportableFormat::IsImportable(ext)) 
        { 
            error = "Unsupported file format: " + ext; 
            return; 
        }

        char buf[64];
        std::snprintf(buf, sizeof(buf), "Importing %s file...", ext.c_str());
        SetLoading(true, buf);

        MainThread::Enqueue([this, path]() 
        {
            std::error_code ec;
            fs::path meta = FileSystem::HasValidMetaFile(path, ec) ? FileSystem::GetMetaPath(path, ec) : FileSystem::AddMetaFile(path, ec);

            if (meta.empty()) error = "Could not import file \"" + FileSystem::ToUtf8(path) + "\"";
            else CreateImported3DModel(Json::Load<Meta>(meta.string().c_str()).m_guid);

            Reload();
            SetLoading(false);
        });
    }

    void FileManagerWindow::ImportFileTask(fs::path path, bool deleteAfter)
    {
        std::thread task([this, path, deleteAfter] { ImportFile(path); });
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
                if (ImGui::BeginMenu("Create"))
                {
                    if (ImGui::Button(ICON_FA_FILE_CODE "Create C# script"))
                    {
                        StartCreateScript();
                        ImGui::CloseCurrentPopup();
                    }

                    if (ImGui::Button(ICON_FA_FOLDER_PLUS "Create folder"))
                    {
                        CreateFolder();
                        ImGui::CloseCurrentPopup();
                    }

                    if (ImGui::Button(ICON_FA_CLAPPERBOARD "Create Scene"))
                    {
                        CreateScene();
                        ImGui::CloseCurrentPopup();
                    }

                    if (ImGui::Button(ICON_FA_PALETTE "Create material"))
                    {
                        CreateMaterial();
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::EndMenu();
                }

                if (ImGui::Button("Import New Asset"))
                {
                    // Create windows that returns a path and copy that file to the current folder
                    ImportFile(FileSystem::SelectAsset());
                }

                if (ImGui::MenuItem(ICON_FA_GEAR "Compile scripts"))
                {
                    CompileScripts();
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
                ImportFile(path);
                ImGui::CloseCurrentPopup();
                shouldShowDeleteOriginalPopup = false;
                Reload();
            }
            ImGui::SameLine();
            if (ImGui::Button("Keep", ImVec2(120, 0))) {
                ImportFile(path);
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
                    else MaterialManager::Get().OnAssetMoved(path, path.parent_path() / name);
                    EditorIcons::Get().Invalidate(path);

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
        if (sourcePath.empty()) return;

        if (cut) FileSystem::Cut(sourcePath, destinationPath);
        else     FileSystem::Copy(sourcePath, destinationPath);

        std::error_code e;
        if (!FileSystem::Exists(destinationPath, e)) return;

        if (cut) MaterialManager::Get().OnAssetMoved(sourcePath, destinationPath);
        else     MaterialManager::Get().OnAssetCopied(destinationPath);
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

    const std::string FileManagerWindow::GetFileLabel(const FileEntry& entry)
    {
        if (entry.isDir)
            return ICON_FA_FOLDER " " + entry.name;

        std::string ext = FileSystem::ToLower(entry.path.extension().string());

        const auto is = [&ext](std::initializer_list<const char*> extensions) { return std::any_of(extensions.begin(), extensions.end(), [&ext](const char* e) { return ext == e; }); };

        // Images, photographs and graphics.
        if (is({
            ".png", ".jpg", ".jpeg", ".jpe", ".jfif",
            ".webp", ".avif", ".gif", ".bmp", ".dib",
            ".tif", ".tiff", ".ico", ".icns", ".cur",
            ".heic", ".heif", ".jxl", ".jp2", ".j2k",
            ".jpf", ".jpx", ".jpm", ".mj2",
            ".raw", ".dng", ".cr2", ".cr3", ".nef",
            ".nrw", ".arw", ".srf", ".sr2", ".orf",
            ".rw2", ".raf", ".pef", ".ptx", ".3fr",
            ".fff", ".iiq", ".kdc", ".dcr", ".erf",
            ".mef", ".mos", ".mrw", ".rwl", ".x3f",
            ".psd", ".psb", ".xcf", ".kra", ".ora",
            ".ai", ".eps", ".svg", ".emf", ".wmf",
            ".exr", ".hdr", ".pic", ".tga", ".dds",
            ".ktx", ".ktx2", ".basis", ".pbm", ".pgm",
            ".ppm", ".pnm", ".pam", ".pcx", ".sgi",
            ".rgb", ".rgba", ".bw", ".pict", ".pct",
            ".fits", ".fit", ".flif", ".bpg"
            }))
            return ICON_FA_FILE_IMAGE " " + entry.name;

        // Video files and video projects.
        if (is({
            ".mp4", ".m4v", ".mkv", ".mov", ".avi",
            ".wmv", ".flv", ".f4v", ".webm", ".mpeg",
            ".mpg", ".mpe", ".mpv", ".m2v", ".m4p",
            ".m4v", ".3gp", ".3g2", ".mts", ".m2ts",
            ".ts", ".vob", ".ogv", ".ogg", ".rm",
            ".rmvb", ".asf", ".divx", ".xvid", ".yuv",
            ".roq", ".nsv", ".amv", ".mxf", ".r3d",
            ".braw", ".crm", ".ari", ".cine", ".dpx",
            ".m2t", ".m2p", ".mpe", ".mp2",
            ".prproj", ".drp", ".kdenlive", ".mlt",
            ".veg", ".vproj", ".fcpxml", ".imovieproj"
            }))
            return ICON_FA_FILE_VIDEO " " + entry.name;

        // Audio, music, recordings and audio projects.
        if (is({
            ".mp3", ".wav", ".wave", ".flac", ".aac",
            ".m4a", ".m4b", ".m4p", ".ogg", ".oga",
            ".opus", ".wma", ".aiff", ".aif", ".aifc",
            ".mid", ".midi", ".kar", ".amr", ".awb",
            ".ape", ".wv", ".tta", ".tak", ".mpc",
            ".mpp", ".ra", ".ram", ".au", ".snd",
            ".voc", ".8svx", ".caf", ".ac3", ".eac3",
            ".dts", ".dsf", ".dff", ".spx", ".gsm",
            ".mod", ".xm", ".it", ".s3m", ".mt2",
            ".mptm", ".umx", ".sf2", ".sfz",
            ".als", ".flp", ".logicx", ".band",
            ".aup", ".aup3", ".sesx", ".aupreset"
            }))
            return ICON_FA_FILE_AUDIO " " + entry.name;

        // PDF documents.
        if (is({ ".pdf" }))
            return ICON_FA_FILE_PDF " " + entry.name;

        // Word-processing documents and text documents.
        if (is({
            ".doc", ".docx", ".docm", ".dot", ".dotx",
            ".dotm", ".odt", ".ott", ".rtf", ".wps",
            ".wpd", ".pages", ".abw", ".sxw", ".stw",
            ".tex", ".latex", ".bib", ".md", ".markdown",
            ".rst", ".adoc", ".asciidoc", ".txt", ".text",
            ".log", ".nfo", ".readme", ".me"
            }))
            return ICON_FA_FILE_WORD " " + entry.name;

        // Spreadsheets and tabular data.
        if (is({
            ".xls", ".xlsx", ".xlsm", ".xlsb", ".xlt",
            ".xltx", ".xltm", ".ods", ".ots", ".csv",
            ".tsv", ".dif", ".slk", ".numbers", ".fods",
            ".123", ".wk1", ".wk3", ".wk4", ".wks"
            }))
            return ICON_FA_FILE_EXCEL " " + entry.name;

        // Presentations and slide decks.
        if (is({
            ".ppt", ".pptx", ".pptm", ".pps", ".ppsx",
            ".ppsm", ".pot", ".potx", ".potm", ".odp",
            ".otp", ".key", ".sxi", ".show"
            }))
            return ICON_FA_FILE_POWERPOINT " " + entry.name;

        // Archives and compressed files.
        if (is({
            ".zip", ".zipx", ".7z", ".rar", ".tar",
            ".gz", ".gzip", ".bz", ".bz2", ".xz",
            ".zst", ".lz", ".lzma", ".lzo", ".lz4",
            ".br", ".cab", ".arj", ".ace", ".alz",
            ".apk", ".ipa", ".deb", ".rpm", ".dmg",
            ".iso", ".img", ".udf", ".vhd", ".vhdx",
            ".vmdk", ".vdi", ".qcow", ".qcow2",
            ".wim", ".esd", ".swm", ".squashfs",
            ".tgz", ".tbz", ".tbz2", ".txz", ".tlz",
            ".taz", ".z", ".lz4", ".zoo", ".pak",
            ".war", ".ear", ".jar", ".whl", ".gem",
            ".nupkg", ".vsix", ".crx", ".xpi"
            }))
            return ICON_FA_FILE_ZIPPER " " + entry.name;

        // Source code, scripts, markup and configuration.
        if (is({
            ".c", ".h", ".i", ".cc", ".hh", ".cpp",
            ".hpp", ".cxx", ".hxx", ".inl", ".ipp",
            ".ixx", ".m", ".mm", ".metal",
            ".cs", ".csx", ".vb", ".vbs", ".vba",
            ".fs", ".fsx", ".fsi", ".fsscript",
            ".java", ".class", ".kt", ".kts", ".scala",
            ".sc", ".clj", ".cljs", ".cljc", ".edn",
            ".groovy", ".gvy", ".gy", ".gsh",
            ".py", ".pyw", ".pyi", ".pyx", ".pxd",
            ".pxi", ".ipynb", ".rb", ".rake", ".gemspec",
            ".php", ".phtml", ".phar", ".php3", ".php4",
            ".php5", ".php7", ".phps",
            ".js", ".mjs", ".cjs", ".jsx",
            ".ts", ".mts", ".cts", ".tsx",
            ".vue", ".svelte", ".astro",
            ".html", ".htm", ".xhtml", ".shtml",
            ".css", ".scss", ".sass", ".less", ".styl",
            ".xml", ".xsd", ".xsl", ".xslt", ".dtd",
            ".svgz", ".wsdl", ".xaml", ".resx",
            ".json", ".jsonc", ".json5", ".ndjson",
            ".yaml", ".yml", ".toml", ".ini", ".cfg",
            ".conf", ".config", ".properties",
            ".env", ".editorconfig", ".gitignore",
            ".gitattributes", ".gitmodules",
            ".sql", ".psql", ".mysql", ".pgsql",
            ".sh", ".bash", ".zsh", ".fish", ".ksh",
            ".csh", ".command", ".bat", ".cmd",
            ".ps1", ".psm1", ".psd1",
            ".awk", ".sed", ".tcl", ".tk",
            ".lua", ".pl", ".pm", ".r", ".rmd",
            ".jl", ".dart", ".ex", ".exs", ".erl",
            ".hrl", ".hs", ".lhs", ".elm", ".purs",
            ".ml", ".mli", ".re", ".rei", ".res",
            ".resi", ".cl", ".cljs", ".cljc",
            ".lisp", ".lsp", ".scm", ".ss", ".rkt",
            ".pro", ".prolog", ".plg",
            ".go", ".mod", ".sum",
            ".rs", ".rlib",
            ".swift", ".playground",
            ".d", ".di", ".zig", ".nim", ".nims",
            ".v", ".sv", ".svh", ".vhd", ".vhdl",
            ".asm", ".s", ".S", ".inc",
            ".f", ".for", ".f90", ".f95", ".f03",
            ".f08", ".ftn", ".cob", ".cbl", ".cpy",
            ".pas", ".pp", ".p", ".lpr", ".dpr",
            ".adb", ".ads", ".ada",
            ".sol", ".vy", ".move",
            ".proto", ".thrift", ".graphql", ".gql",
            ".prisma", ".tf", ".tfvars", ".hcl",
            ".nix", ".dhall", ".bzl", ".bazel",
            ".mk", ".mak", ".make", ".cmake",
            ".gradle", ".gradle.kts", ".pom",
            ".sln", ".csproj", ".vbproj", ".fsproj",
            ".vcxproj", ".vcproj", ".props", ".targets",
            ".xcodeproj", ".xcworkspace", ".pbxproj",
            ".lock", ".patch", ".diff", ". Dockerfile"
            }))
            return ICON_FA_FILE_CODE " " + entry.name;

        // Generic structured data and database files.
        if (is({
            ".db", ".db3", ".sqlite", ".sqlite3", ".mdb",
            ".accdb", ".realm", ".rdb", ".dump", ".bak",
            ".sqlitedb", ".parquet", ".avro", ".orc",
            ".feather", ".arrow", ".h5", ".hdf5",
            ".hdf", ".nc", ".netcdf", ".mat", ".rdata",
            ".rds", ".sav", ".sas7bdat", ".dta",
            ".por", ".arff", ".pkl", ".pickle",
            ".joblib", ".npy", ".npz", ".pt", ".pth",
            ".onnx", ".pb", ".tfrecord", ".record",
            ".bson", ".msgpack", ".cbor", ".protobuf",
            ".bin", ".dat", ".data"
            }))
            return ICON_FA_DATABASE " " + entry.name;

        // Fonts.
        if (is({
            ".ttf", ".otf", ".woff", ".woff2", ".eot",
            ".fon", ".fnt", ".pfb", ".pfm", ".afm",
            ".bdf", ".pcf", ".sfd", ".ufo", ".vfb",
            ".vfc", ".suit", ".dfont"
            }))
            return ICON_FA_FONT " " + entry.name;

        // 3D models, CAD, meshes and scenes.
        if (is({
            ".obj", ".mtl", ".fbx", ".gltf", ".glb",
            ".stl", ".dae", ".3ds", ".blend", ".blend1",
            ".max", ".ma", ".mb", ".abc", ".usd",
            ".usda", ".usdc", ".usdz", ".ply", ".off",
            ".wrl", ".vrml", ".x3d", ".3mf", ".amf",
            ".step", ".stp", ".iges", ".igs", ".brep",
            ".sat", ".sab", ".3dm", ".skp", ".ifc",
            ".dwg", ".dxf", ".sldprt", ".sldasm",
            ".ipt", ".iam", ".f3d", ".f3z", ".fcstd",
            ".scad", ".gcode", ".3mf", ".c4d",
            ".unity", ".unitypackage", ".uasset", ".umap",
            ".vwx", ".rvt", ".rfa", ".3ds"
            }))
            return ICON_FA_CUBE " " + entry.name;

        // Design, drawing and publishing project files.
        if (is({
            ".indd", ".indt", ".idml", ".sketch",
            ".fig", ".afdesign", ".afphoto", ".afpub",
            ".xd", ".aep", ".aepx", ".aegraphic",
            ".mogrt", ".psd1", ".ase", ".aseprite",
            ".procreate", ".clip", ".sai", ".sai2",
            ".paint", ".xcf", ".kra", ".ora",
            ".blend", ".dwg", ".dxf", ".cdr", ".cmx",
            ".vsd", ".vsdx", ".vssx", ".vstx",
            ".drawio", ".excalidraw", ".mindnode",
            ".mmap", ".opml"
            }))
            return ICON_FA_PALETTE " " + entry.name;

        // Executables, libraries, drivers and compiled binaries.
        if (is({
            ".exe", ".com", ".msi", ".msp", ".mst",
            ".dll", ".sys", ".drv", ".ocx", ".scr",
            ".cpl", ".app", ".dylib", ".so", ".so.1",
            ".a", ".lib", ".o", ".obj", ".pdb",
            ".ilk", ".exp", ".elf", ".out", ".bin",
            ".wasm", ".pyc", ".pyo", ".whl",
            ".appimage", ".run", ".deb", ".rpm",
            ".service", ".desktop", ".lnk", ".url",
            ".webloc", ".alias"
            }))
            return ICON_FA_GEAR " " + entry.name;

        // Disk images, virtual machines and firmware.
        if (is({
            ".vdi", ".vmdk", ".vhd", ".vhdx", ".vma",
            ".ova", ".ovf", ".qcow2", ".pvm", ".pvs",
            ".rom", ".bin", ".img", ".iso", ".nrg",
            ".mdf", ".mds", ".cue", ".ccd", ".sub",
            ".chd", ".wad", ".ips", ".bps", ".xdelta",
            ".hex", ".eep", ".eeprom", ".uf2", ".elf"
            }))
            return ICON_FA_HARD_DRIVE " " + entry.name;

        // E-books and digital publications.
        if (is({
            ".epub", ".mobi", ".azw", ".azw3", ".azw4",
            ".kfx", ".lit", ".lrf", ".lrx", ".fb2",
            ".djvu", ".djv", ".cbr", ".cbz", ".cb7",
            ".cbt", ".chm", ".opf", ".pdb", ".ibooks"
            }))
            return ICON_FA_BOOK_OPEN " " + entry.name;

        // Email and calendar files.
        if (is({
            ".eml", ".msg", ".mbox", ".pst", ".ost",
            ".vcf", ".vcard", ".ics", ".ical", ".icalendar",
            ".emlx", ".oft", ".olk"
            }))
            return ICON_FA_ENVELOPE " " + entry.name;

        // Certificates, keys and security-related files.
        if (is({
            ".pem", ".crt", ".cer", ".der", ".p12",
            ".pfx", ".p7b", ".p7c", ".p7s", ".p8",
            ".key", ".pub", ".asc", ".gpg", ".pgp",
            ".sig", ".csr", ".jks", ".keystore",
            ".kdb", ".ovpn", ".mobileconfig"
            }))
            return ICON_FA_FILE_SHIELD " " + entry.name;

        // Logs, reports and general plain-text files.
        if (is({
            ".out", ".err", ".trace", ".stacktrace",
            ".report", ".summary", ".manifest", ".list",
            ".lst", ".tmp", ".temp", ".old", ".orig",
            ".rej", ".swp", ".swo", ".backup"
            }))
            return ICON_FA_FILE_LINES " " + entry.name;

        // Unknown or uncategorized file.
        return ICON_FA_FILE " " + entry.name;

    }

    void FileManagerWindow::WindowSetUp()
    {
        TreeChild();
        ImGui::SameLine();
        FilesChild();
    }

    void FileManagerWindow::Reload()
    {
        error.clear();
        std::error_code ec;
        entries = FileSystem::ListDirectory(current, ec, { ".meta" });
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

    void FileManagerWindow::MoveFiles()
    {
        if (toMove.empty()) return;

        for (auto& [src, dst] : toMove)
        {
            CopyOrCutFile(src, dst, true);
            EditorIcons::Get().Invalidate(src);
        }

        toMove.clear();
        Reload();
    }

    void FileManagerWindow::DeleteFiles()
    {
        if (toDelete.empty()) return;

        std::string err;
        for (const auto& f : toDelete)
        {
            std::vector<UID> uids;
            CollectUIDs(f, uids);

            if (auto& asset = SelectionManager::Get().GetAssetSelection())
            {
                std::error_code e;
                if (fs::equivalent(asset->GetPath(), f, e)) SelectionManager::Get().ClearSelection();
            }

            std::error_code delEc = FileSystem::Delete(f);
            if (delEc)
            {
                if (!err.empty()) err += "\n";
                err += "Could not delete \"" + FileSystem::ToUtf8(f) + "\": " + delEc.message();
            }
            else for (UID id : uids) ResourceManager::Get().UnregisterResource(id);

            EditorIcons::Get().Invalidate(f);
        }

        MaterialManager::Get().FindMaterials();
        toDelete.clear();
        Reload();

        if (!err.empty())
        {
            error = err;
            LOG_ERROR(err);
        }
    }

    void FileManagerWindow::LoadingDeletingPopUp()
    {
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
    }

    void FileManagerWindow::FilesChild()
    {
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && Input::GetKeyDown(SDL_SCANCODE_F5))
        {
            EditorIcons::Get().ClearThumbnails();
            Reload();
        }

        ImGui::BeginChild("ChildR", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);

        DrawToolbar();
        ImGui::Separator();

        if (!error.empty()) ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", error.c_str());

        ImGui::BeginChild("##content", ImVec2(0, 0), ImGuiChildFlags_None);

        DrawFiles();

        if ((!selected.empty() || SelectionManager::Get().HasSelection()) && ClickedOnEmptySpace())
            ClearAllSelection();

        if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && Input::GetMouseButtonUp(SDL_BUTTON_RIGHT))
            ImGui::OpenPopup("##TableEmptyPopup");

        ShowContextMenu(current, true, true);

        ImGui::EndChild();
        ImGui::EndChild();
    }

    void FileManagerWindow::TreeChild()
    {
        ImGui::BeginChild("ChildL", ImVec2(ImGui::GetContentRegionAvail().x * 0.7f, 0), ImGuiChildFlags_None | ImGuiChildFlags_ResizeX, ImGuiWindowFlags_HorizontalScrollbar);
        ProjectFolderTree(assetsPath);
        ImGui::EndChild();
    }

    void FileManagerWindow::DrawToolbar()
    {
        DrawBreadcrumb();

        ImGui::SetNextItemWidth(200.0f);
    
        if (ImGui::InputTextWithHint("##filter", "Filter by name...", filterBuf, sizeof(filterBuf))) Filter();
    }

    void FileManagerWindow::DrawBreadcrumb()
    {
        ImGui::PushID("breadcrumb");

        if (ImGui::SmallButton("Assets")) pendingDir = assetsPath;

        const fs::path relative = current.lexically_relative(assetsPath);
        if (!relative.empty() && relative != ".")
        {
            fs::path display = assetsPath;
            for (const auto& r : relative)
            {
                display /= r;

                ImGui::SameLine(0.0f, 2.0f);
                ImGui::TextUnformatted(">");
                ImGui::SameLine(0.0f, 2.0f);

                ImGui::PushID(FileSystem::ToUtf8(display).c_str());
                if (ImGui::SmallButton(FileSystem::ToUtf8(r).c_str())) pendingDir = display;
                ImGui::PopID();
            }
        }
        ImGui::PopID();
    }

    void FileManagerWindow::DrawFiles()
    {
        if (ImGui::IsWindowHovered() && Input::GetKey(SDL_SCANCODE_LCTRL) && Input::GetMouseWheel() != 0.0f)
            iconFileSize = std::clamp(iconFileSize + Input::GetMouseWheel() * 6.0f, 40.0f, 160.0f);

        const ImGuiStyle& style = ImGui::GetStyle();
        const float cellW = iconFileSize + style.ItemSpacing.x;
        const float cellH = iconFileSize + ImGui::GetTextLineHeight() + 4.0f + style.ItemSpacing.y;

        DrawNewScriptItem();

        const int count = visible.size();
        const int columns = std::max(1, (int)ImGui::GetContentRegionAvail().x / (int)cellW);
        const int rows = (count + columns - 1) / columns;

        ImGuiListClipper clipper;
        clipper.Begin(rows, cellH);

        while (clipper.Step())
        {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
            {
                for (int column = 0; column < columns; ++column)
                {
                    const int i = row * columns + column;
                    if (i >= count) break;
                    if (column > 0) ImGui::SameLine();
                    DrawFile(entries[visible[i]], i);
                }
            }
        }
    }

    void FileManagerWindow::DrawFile(const FileEntry& entry, int index)
    {
        ImGui::PushID(index);

        const float textH = ImGui::GetTextLineHeight();
        const ImVec2 cellSize(iconFileSize, iconFileSize + textH + 4.0f);
        const bool isSelected = entry.path == selected;

        if (ImGui::Selectable("##cell", isSelected, ImGuiSelectableFlags_AllowDoubleClick, cellSize))
        {
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) ActivateEntry(entry);
            else SelectEntry(entry);
        }
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) SelectEntry(entry);

        const ImVec2 min = ImGui::GetItemRectMin();
        ImDrawList* drawList = ImGui::GetWindowDrawList();
    
        IconTexture tex = EditorIcons::Get().GetIcon(entry);
        if (!entry.isDir)
        {
            IconTexture thumb = EditorIcons::Get().GetThumbnail(entry.path);
            if (thumb.textureId) tex = thumb;
        }
    
        if (tex.textureId)
        {
            const float pad = iconFileSize * 0.12f;
            const float box = iconFileSize - pad * 2.0f;
            const float aspect = (tex.width > 0 && tex.height > 0) ? (float)tex.width / (float)tex.height : 1.0f;
            const ImVec2 imgSize = aspect >= 1.0f ? ImVec2(box, box / aspect) : ImVec2(box * aspect, box);
            const ImVec2 p0(min.x + (iconFileSize - imgSize.x) * 0.5f, min.y + (iconFileSize - imgSize.y) * 0.5f);
            drawList->AddImage((ImTextureID)(intptr_t)tex.textureId, p0, ImVec2(p0.x + imgSize.x, p0.y + imgSize.y));
        }

        const ImVec2 textDimension = ImGui::CalcTextSize(entry.name.c_str());
        const float textX = min.x + std::max(2.0f, (iconFileSize - textDimension.x) * 0.7f);
        drawList->PushClipRect(ImVec2(min.x, min.y + iconFileSize), ImVec2(min.x + iconFileSize, min.y + cellSize.y), true);
        drawList->AddText(ImVec2(textX, min.y + iconFileSize + 2.0f), ImGui::GetColorU32(ImGuiCol_Text), entry.name.c_str());
        drawList->PopClipRect();

        if (ImGui::BeginDragDropSource())
        {
            const std::string src = FileSystem::ToUtf8(entry.path);
            const std::string label = GetFileLabel(entry);

            ImGui::SetDragDropPayload("ASSET_PATH", src.c_str(), src.size() + 1);
            ImGui::TextUnformatted(label.c_str());
            ImGui::EndDragDropSource();
        }
    
        if (entry.isDir) AcceptMoveDrop(entry.path);

        if (isSelected && Input::GetKeyDown(SDL_SCANCODE_F2) && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
            ImGui::OpenPopup("Rename item");

        ImGui::OpenPopupOnItemClick("##TableItemPopup", ImGuiPopupFlags_MouseButtonRight);
        auto ctxRes = ShowContextMenu(entry.path, entry.isDir);
        switch (ctxRes)
        {
        case OPEN:   openFile = true; break;
        case DEL:    ImGui::OpenPopup("Confirm delete"); break;
        case RENAME: ImGui::OpenPopup("Rename item");break;
        case NONE:   break;
        default:     break;
        }

        if (!ShowDeletePopup(entry.path)) ShowRenamePopup(entry.path);

        ImGui::PopID();
    }

    void FileManagerWindow::ProjectFolderTree(const fs::path& path)
    {
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (current == path) flags |= ImGuiTreeNodeFlags_Selected;
        if (path == assetsPath) flags |= ImGuiTreeNodeFlags_DefaultOpen;
    
        const std::string id = FileSystem::ToUtf8(path);
        const std::string name = FileSystem::ToUtf8(path.filename());
        const bool opened = ImGui::TreeNodeEx(id.c_str(), flags, "%s %s", ICON_FA_FOLDER, name.c_str());

        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
            pendingDir = path;

        if (opened)
        {
            std::error_code ec;
            for (fs::directory_iterator it(path, ec), end; !ec && it != end; it.increment(ec))
                if (it->is_directory(ec) && it->path().filename().string().rfind('.', 0) != 0)
                    ProjectFolderTree(it->path());
            ImGui::TreePop();
        }
    }

    void FileManagerWindow::SelectEntry(const FileEntry& entry)
    {
        SelectPath(entry.path, entry.isDir);
    }

    void FileManagerWindow::ActivateEntry(const FileEntry& entry)
    {
        if (entry.isDir) pendingDir = entry.path;
        else if (entry.path.extension() == ".scene")
            SceneManager::Get().ChangeActiveScene(entry.path);
        else
        {
            SelectPath(entry.path);
            if (!AssetRegistry::Get().IsAsset(entry.path)) openFile = true;
        }
    }

    void FileManagerWindow::AcceptMoveDrop(const fs::path& destinationFolder)
    {
        if (!ImGui::BeginDragDropTarget()) return;

        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
        {
            fs::path src = FileSystem::FromUtf8((const char*)payload->Data);
            fs::path dst = destinationFolder / src.filename();
            if (src != dst && src != destinationFolder) toMove.emplace(src, dst);
        }
        ImGui::EndDragDropTarget();
    }

    void FileManagerWindow::CreateFolder()
    {
        std::error_code ec;
        ec = FileSystem::CreateDir(current / "New folder");
        if (ec) error = "Could not create folder: " + ec.message();
        Reload();
        ImGui::CloseCurrentPopup();
    }

    void FileManagerWindow::CreateScene()
    {
        std::string sceneName = "NewScene.scene";
        fs::path sceneFile = FileSystem::UniqueName(current, sceneName);

        std::ofstream file(sceneFile);

        json j;
        j["scene"]["name"] = sceneName;
        j["scene"]["id"] = ID::GetID();

        auto gameObject = std::make_shared<GameObject>();
        auto camera = gameObject->AddComponent<CameraComponent>();

        auto& registry = ComponentRegistry::Get();
        const auto& serializer = registry.GetSerializerByName("Camera");

        j["scene"]["gameObjects"] = json::array();

        json oj;
        oj["id"]        = ID::GetID();
        oj["name"]      = "MainCamera";
        oj["parent"]    = -1;
        oj["active"]    = true;
        oj["tag"]       = 0;
        oj["layer"]     = 0;
        oj["transform"] = *gameObject->transform;

        oj["components"] = json::array();
        oj["components"].push_back({
            { "type",   registry.GetName(camera.get()) },
            { "active", camera->active },
            { "id",     camera->GetId() },
            { "data",   serializer->save(*camera) }
            });

        j["scene"]["gameObjects"].push_back(oj);

        file << j.dump(3);

        file.close();

        SelectPath(sceneFile);

        gameObject.reset();
        camera.reset();

        Reload();
        ImGui::CloseCurrentPopup();
    }

    void FileManagerWindow::CreateMaterial()
    {
        fs::path materialFile = FileSystem::UniqueName(current, "NewMaterial.mat");

        auto material = MaterialManager::Get().CreateMaterial(materialFile);
        selected = materialFile;
        SelectionManager::Get().SelectAsset(material);
        syncedVersion = SelectionManager::Get().GetVersion();

        std::error_code ec;
        FileSystem::AddMetaFile(materialFile, ec);

        Reload();
        ImGui::CloseCurrentPopup();
    }


    void FileManagerWindow::CreateImported3DModel(UID id)
    {
        auto model = ResourceManager::Get().RequestResource<Model>(id);
        if (!model) return;

        auto gameObject = SceneManager::InstantiateModel(model);
        gameObject->SetName(model->GetName());
        SceneManager::Get().GetActiveScene()->AddGameObject(gameObject);
    }

    void FileManagerWindow::CreateImportedMaterial(const std::vector<std::shared_ptr<Material>>& materials, const fs::path& folder)
    {
        std::error_code ec;

        for (const auto& src : materials)
        {
            if (!src) continue;

            const fs::path materialFile = folder / (FileSystem::SanitizeFileName(src->name) + ".mat");
            if (FileSystem::Exists(materialFile, ec)) continue;

            auto material = MaterialManager::Get().CreateMaterial(materialFile);
            if (!material) continue;

            material->name = src->name;
            material->baseColor = src->baseColor;
            material->metallic = src->metallic;
            material->roughness = src->roughness;

            for (int i = 0; i < TextureTypeLength; ++i)
                if (!src->textures[i].path.empty())
                    material->textures[i].SetPath(src->textures[i].path);

            material->Save();
            FileSystem::AddMetaFile(materialFile, ec);
        }
    }

    void FileManagerWindow::StartCreateScript()
    {
        std::error_code ec;
        std::string name = "NewScript";
        for (int i = 1; FileSystem::Exists(current / (name + ".cs"), ec); ++i)
            name = "NewScript" + std::to_string(i);

        newScriptName = name;
        creatingScript = true;
        focusNewScript = true;
    }

    void FileManagerWindow::DrawNewScriptItem()
    {
        if (!creatingScript) return;

        ImGui::PushID("##newScript");
        ImGui::BeginGroup();

        ImGui::BeginDisabled();
        ImGui::Button(ICON_FA_FILE_CODE, ImVec2(iconFileSize, iconFileSize));
        ImGui::EndDisabled();

        ImGui::SetNextItemWidth(iconFileSize);
        if (focusNewScript)
        {
            ImGui::SetKeyboardFocusHere();
            focusNewScript = false;
        }
        ImGui::InputText("##scriptName", &newScriptName, ImGuiInputTextFlags_AutoSelectAll);

        if (ImGui::IsItemDeactivated())
        {
            if (ImGui::IsKeyPressed(ImGuiKey_Escape)) creatingScript = false;
            else ConfirmCreateScript();
        }

        ImGui::EndGroup();
        ImGui::PopID();
    }

    void FileManagerWindow::ConfirmCreateScript()
    {
        creatingScript = false;

        std::string scriptError;
        if (!ScriptModule::CreateScriptFile(current, newScriptName, &scriptError))
        {
            error = scriptError;
            return;
        }

        SelectPath(current / (newScriptName + ".cs"));
        Reload();
    }

    void FileManagerWindow::CompileScripts()
    {
        ScriptModule::Get().RequestCompile();
    }

    void FileManagerWindow::SelectPath(const fs::path& path, bool isDir)
    {
        auto& manager = SelectionManager::Get();
        auto& registry = AssetRegistry::Get();

        selected = path;

        bool handled = false;
        if (!isDir)
        {
            if (registry.IsAsset(path)) { manager.SelectAsset(registry.LoadAsset(path)); handled = true; }
            if (registry.IsMeta(path)) { manager.SelectResource(registry.LoadMeta(path)); handled = true; }
        }

        if (!handled) manager.ClearSelection();

        syncedVersion = manager.GetVersion();
    }

    void FileManagerWindow::ClearAllSelection()
    {
        selected.clear();
        SelectionManager::Get().ClearSelection();
        syncedVersion = SelectionManager::Get().GetVersion();
    }

    void FileManagerWindow::SyncSelectionWithManager()
    {
        const uint64_t version = SelectionManager::Get().GetVersion();
        if (version == syncedVersion) return;

        syncedVersion = version;
        selected.clear();
    }

    void FileManagerWindow::CollectUIDs(const fs::path& path, std::vector<UID>& out)
    {
        auto addIfHasMeta = [&out](const fs::path& p)
            {
                std::error_code e;
                const fs::path meta = FileSystem::GetMetaPath(p, e);
                if (!FileSystem::Exists(meta, e)) return;

                if (FileSystem::ToLower(p.extension().string()) == ".fbx")
                {
                    ModelMeta m = Json::Load<ModelMeta>(meta.string().c_str());
                    out.push_back(m.m_guid);
                    out.insert(out.end(), m.meshesId.begin(), m.meshesId.end());
                }
                else out.push_back(Json::Load<Meta>(meta.string().c_str()).m_guid);
            };

        std::error_code ec;
        if (FileSystem::IsFile(path, ec)) { addIfHasMeta(path); return; }

        for (fs::recursive_directory_iterator it(path, ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file(ec) && it->path().extension() != ".meta")
                addIfHasMeta(it->path());
    }

    // Auto-registration of the ConfigurationWindow in the WindowRegistry
    namespace
    {
        bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<FileManagerWindow>(); });
    }
}