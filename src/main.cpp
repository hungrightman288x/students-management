
#include "ui/App.h"
#include <string>

using namespace std;

// Chuyen thu muc lam viec ve thu muc goc du an (noi co data/students.txt),
// tim tu thu muc chua file .exe di len cac thu muc cha. Nho vay double-click
// exe o thu muc goc hay trong build/ deu doc dung du lieu.
static void UseProjectDirectory() {
    wchar_t buffer[MAX_PATH];
    DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);

    if (length == 0 || length >= MAX_PATH) {
        return;
    }

    wstring directory(buffer, length);

    for (int level = 0; level < 4; ++level) {
        size_t slash = directory.find_last_of(L"\\/");

        if (slash == wstring::npos) {
            return;
        }

        directory.erase(slash);

        wstring marker = directory + L"\\data\\students.txt";

        if (GetFileAttributesW(marker.c_str()) != INVALID_FILE_ATTRIBUTES) {
            SetCurrentDirectoryW(directory.c_str());
            return;
        }
    }
}

int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE,
    LPSTR,
    int showCommand
) {
    UseProjectDirectory();
    return RunApplication(instance, showCommand);
}
