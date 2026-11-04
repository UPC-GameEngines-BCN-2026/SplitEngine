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
#include <Utility/MainThread.h>
#include <PrintLog/Log.h>
#include <Utility/AssetRegistry.h>

FileManagerWindow::FileManagerWindow()
{
    this->name = "FileManager";
    DropHandler::Get().AddDropHandler(name, [this](DropContext ctx) { HandleDroppedFile(ctx.path); });
    DropHandler::Get().AddHoverHandler(name, [this](DropContext ctx) { hovered = true; });
    std::error_code ec;
    fs::path currentPath = FileSystem::CurrentPath(ec);
    if (ec) error = "Could not access Assets folder: " + ec.message();
    else if (!Navigate(currentPath / FileSystem::ASSETS_FOLDER_NAME)) Navigate(currentPath);
}

void FileManagerWindow::DrawWindow()
{
    if (!showWindow) return;

    openFile = false;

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

    ec.clear();

    LoadingDeletingPopUp();
    WindowSetUp();

	ImGui::SameLine();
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
    std::snprintf(pathBuf, sizeof(pathBuf), "%s", FileSystem::ToUtf8(current).c_str());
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

        MainThread::Enqueue([path, this]()
            {
                if (!TextureManager::Get(path.string()))
                {
                    error = "Could not import file \"" + FileSystem::ToUtf8(path) + "\"";
                    SetLoading(false);
                    return;
                }
                auto& selectedObjects = SelectionManager::Get().GetSelection();
                for (auto& o : selectedObjects)
                {
                    if (MeshRenderer* renderer = o->TryGetComponent<MeshRenderer>())
                    {
                        renderer->materials[0]->Slot(TextureType::Diffuse).SetPath(path.string());
                    }
                }
            });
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
            if (ImGui::BeginMenu("Create"))
            {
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

    ImGui::BeginChild("ChildL", ImVec2(ImGui::GetContentRegionAvail().x * 0.7f, 0), ImGuiChildFlags_None | ImGuiChildFlags_ResizeX, ImGuiWindowFlags_HorizontalScrollbar);

    if (ImGui::Button(ICON_FA_ARROW_UP)) pendingDir = FileSystem::ParentOf(current);
    ImGui::SetItemTooltip("Navigate up");
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_ARROW_ROTATE_RIGHT)) Reload();
    ImGui::SetItemTooltip("Refresh");
    ImGui::SameLine();

    ImGui::SetNextItemWidth(-80.0f);

    // Set path to only Assets/
    if (ImGui::InputText("##path", pathBuf, sizeof(pathBuf), ImGuiInputTextFlags_EnterReturnsTrue)) pendingDir = FileSystem::FromUtf8(pathBuf);

    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_HOUSE, ImVec2(20, 20)))
    {
        std::error_code ec;
        if (ec) error = "Could not access Assets folder: " + ec.message();
        else Navigate(FileSystem::CurrentPath(ec) / FileSystem::ASSETS_FOLDER_NAME);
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
        if (Input::GetMouseButtonDown(SDL_BUTTON_LEFT) && ImGui::IsWindowHovered() && SelectionManager::Get().GetSelectionType() != SelectionType::None)
            SelectionManager::Get().ClearSelection();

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
                const std::string label = GetFileLabel(e);
                //const std::string label = (e.isDir ? ICON_FA_FOLDER " " : ICON_FA_FILE " ") + e.name;
                const bool isSelected = (e.path == selected);

                if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick))
                {
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                    {
                        if (e.isDir) pendingDir = e.path;
                        else if (e.path.extension() == ".scene")
                        {
                            SceneManager::Get().ChangeActiveScene(e.path);
                        }
                        else
                        {
                            selected = e.path;
                            if (!AssetRegistry::Get().CanShowInInspector(e.path)) openFile = true; // Opens the file only if cannot be shown in inspector
                        }
                    }
                    else if (!e.isDir)
                    {
                        selected = e.path;
                        if (AssetRegistry::Get().CanShowInInspector(e.path))
                            SelectionManager::Get().SelectAsset(AssetRegistry::Get().Load(e.path));
                    }
                }

                if (ImGui::BeginDragDropSource())
                {
                    const std::string src = FileSystem::ToUtf8(e.path);
                    ImGui::SetDragDropPayload("ASSET_PATH", src.c_str(), src.size() + 1);
                    ImGui::TextUnformatted(label.c_str());
                    ImGui::EndDragDropSource();
                }

                if (e.isDir && ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
                    {
                        fs::path src = FileSystem::FromUtf8(static_cast<const char*>(payload->Data));
                        fs::path dst = e.path / src.filename();

                        if (src != dst) toMove.emplace(src, dst);
                    }
                    ImGui::EndDragDropTarget();
                }

                ImGui::OpenPopupOnItemClick("##TableItemPopup", ImGuiPopupFlags_MouseButtonRight);
                auto ctxRes = ShowContextMenu(e.path, e.isDir);
                switch (ctxRes)
                {
                case OPEN:
                    openFile = true;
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

    ImGui::SameLine();
    {
        ImGui::BeginChild("ChildR", ImVec2(0, 0), ImGuiChildFlags_None | ImGuiChildFlags_ResizeX, ImGuiWindowFlags_HorizontalScrollbar);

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

        if (ImGui::Button(ICON_FA_FILE_PEN, ImVec2(-1.0f, 0.0f))) openFile = true;
        ImGui::SetItemTooltip("Open the file");

        ImGui::Spacing();

        if (ImGui::Button(ICON_FA_FOLDER_OPEN, ImVec2(-1.0f, 0.0f))) OpenFolder(selected);
        ImGui::SetItemTooltip("Find the file in explorer");

        ImGui::Spacing();

        if (ImGui::Button(ICON_FA_TRASH, ImVec2(-1.0f, 0.0f)) || Input::GetKeyDown(SDL_SCANCODE_DELETE) && !selected.empty()) ImGui::OpenPopup("Confirm delete");
        ImGui::SetItemTooltip("Delete the file");

        ImGui::EndDisabled();

        if (!ShowDeletePopup(selected)) ShowDeleteOriginalPopup(selected);

        ImGui::EndChild();
    }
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

void FileManagerWindow::MoveFiles()
{
    if (!toMove.empty());

    for (auto& [src, dst] : toMove)
        CopyOrCutFile(src, dst, true);

    toMove.clear();
    Reload();
}

void FileManagerWindow::DeleteFiles()
{
    if (!toDelete.empty())
    {
        std::vector<std::error_code> errors;
        for (const auto& f : toDelete)
        {
            if (auto& asset = SelectionManager::Get().GetAssetSelection())
            {
                std::error_code ec;
                if (fs::equivalent(asset->GetPath(), f, ec)) SelectionManager::Get().ClearSelection();
            }
            ec = FileSystem::Delete(f);
            if (ec) errors.push_back(ec);
        }
        MaterialManager::Get().FindMaterials();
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
    fs::path sceneFile = FileSystem::UniqueName(current, "NewScene.scene");
    selected = sceneFile;

    std::ofstream file(sceneFile);

    json j;
    j["scene"];
    j["scene"]["name"] = "NewScene";
    j["scene"]["id"] = ID::GetID();
    file << j.dump(3);

    file.close();

    Reload();
    ImGui::CloseCurrentPopup();
}

void FileManagerWindow::CreateMaterial()
{
    fs::path materialFile = FileSystem::UniqueName(current, "NewMaterial.mat");

    auto material = MaterialManager::Get().CreateMaterial(materialFile);
    selected = materialFile;
    SelectionManager::Get().SelectAsset(material);

    Reload();
    ImGui::CloseCurrentPopup();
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