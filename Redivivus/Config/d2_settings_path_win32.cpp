// Settings file on Windows. D2.ini beside the executable, which is also the file the [VIDEO],
// [DEBUG] ... options are read from, as long as that folder can be written (a game installed under
// Program Files usually cannot). When it cannot, the file lives in the player's own folder:
//
//     <Documents>\My Games\Diablo II\D2.ini
//
// and a D2.ini beside the executable is copied there the first time, so options the player set by
// hand carry over. The choice is made once per run.

#include "Redivivus/Config/d2_settings_path.h"

#include <windows.h>
#include <shlobj.h>
#include <string.h>

namespace {

// True when szFile can be opened for writing, creating it if need be. A file made only for the
// test is removed again.
bool CanWrite(const char* szFile) {
    const HANDLE hFile = CreateFileA(szFile, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                                     FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        return false;
    }
    const bool bExisted = GetLastError() == ERROR_ALREADY_EXISTS;
    CloseHandle(hFile);
    if (!bExisted) {
        DeleteFileA(szFile);
    }
    return true;
}

// <Documents>\My Games\Diablo II\D2.ini, with its folders made. False when Documents is unknown.
bool PlayerFile(char* szOut, size_t cbOut) {
    char szDocs[MAX_PATH];
    if (FAILED(SHGetFolderPathA(nullptr, CSIDL_PERSONAL | CSIDL_FLAG_CREATE, nullptr, SHGFP_TYPE_CURRENT, szDocs))) {
        return false;
    }
    char szDir[MAX_PATH];
    if (strlen(szDocs) + sizeof("\\My Games\\Diablo II\\D2.ini") > sizeof(szDir) || cbOut < sizeof(szDir)) {
        return false;
    }
    strcpy(szDir, szDocs);
    strcat(szDir, "\\My Games");
    CreateDirectoryA(szDir, nullptr);
    strcat(szDir, "\\Diablo II");
    CreateDirectoryA(szDir, nullptr);
    strcpy(szOut, szDir);
    strcat(szOut, "\\D2.ini");
    return true;
}

void Choose(char* szPath, size_t cbPath) {
    // Beside the executable.
    char szModule[MAX_PATH];
    const DWORD nLen = GetModuleFileNameA(nullptr, szModule, MAX_PATH);
    char szBeside[MAX_PATH + 8] = "D2.ini";  // the current directory when the executable's is unknown
    if (nLen != 0 && nLen < MAX_PATH) {
        char* pSlash = strrchr(szModule, '\\');
        if (pSlash) {
            pSlash[1] = '\0';
            if (strlen(szModule) + sizeof("D2.ini") <= sizeof(szBeside)) {
                strcpy(szBeside, szModule);
                strcat(szBeside, "D2.ini");
            }
        }
    }
    if (CanWrite(szBeside)) {
        strncpy(szPath, szBeside, cbPath - 1);
        szPath[cbPath - 1] = '\0';
        return;
    }

    // The player's own folder.
    char szPlayer[MAX_PATH];
    if (PlayerFile(szPlayer, sizeof(szPlayer))) {
        CopyFileA(szBeside, szPlayer, TRUE);  // once: fails, harmlessly, when szPlayer exists
        strncpy(szPath, szPlayer, cbPath - 1);
    } else {
        strncpy(szPath, szBeside, cbPath - 1);  // nowhere better; writes will fail quietly
    }
    szPath[cbPath - 1] = '\0';
}

}  // namespace

const char* D2Settings_FilePath() {
    // Initialised once, thread-safely, on first use.
    static const struct Path {
        char sz[MAX_PATH + 8];
        Path() {
            Choose(sz, sizeof(sz));
        }
    } s_tPath;
    return s_tPath.sz;
}
