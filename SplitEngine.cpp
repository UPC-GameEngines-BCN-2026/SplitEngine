#include <windows.h>
#include <filesystem>
#include <string>

int main()
{
    std::filesystem::path root = std::filesystem::current_path();
    std::filesystem::path editor = root / "src" / "Editor" / "Editor.exe";

    std::wstring workingDir = root.wstring();
    std::wstring exePath = editor.wstring();

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo{};

    std::wstring commandLine = L"\"" + exePath + L"\"";

    BOOL success = CreateProcessW(
        exePath.c_str(),
        commandLine.data(),
        nullptr,
        nullptr,
        FALSE,
        0,
        nullptr,
        workingDir.c_str(),
        &startupInfo,
        &processInfo
    );

    if (!success)
    {
        MessageBoxW(nullptr, L"Failed to launch Editor.exe", L"Launcher Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);

    return 0;
}