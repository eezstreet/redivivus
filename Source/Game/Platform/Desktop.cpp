// The Game::Platform steps shared by Windows, Linux and the modern Mac: the same file system and
// archive calls everywhere. The Carbon Mac shell has its own (MacShell/MacPlatform.cpp), so this file
// is empty there. See Source/Game/Platform.h. Hand-written.

#include "Source/Game/Platform.h"

#if !D2_MAC_CARBON

#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Hell/D2Hell.h"
#include "Source/D2Win/D2Win.h"
#include "Source/Fog/Fog.h"
#include "Source/Storm/Storm.h"

namespace Game::Platform {

bool AppDataPath(char * szOut, int nSize) {
    (void)nSize;  // the Fog call takes a 0x104 buffer, which every caller passes
    return Fog::Source::SFile::SFILE_GetBlizzardAppDataPath(szOut, 0x104) != 0;
}

FILE * OpenForWrite(const char * szPath) {
    return fopen(szPath, "w");
}

void StartSystemSurvey() {
    char szExePath[1024];
    Fog::Source::SFile::SFILE_GetExecutableDirectory(szExePath, 0x400);
    Storm::Source::SSTR::SStrPack(szExePath, "SystemSurvey.exe", 0x400);
    if (D2Hell::D2FILE_VerifyFileSignature(szExePath) != '\0') {
      D2Hell::D2FILE_CreateProcess(szExePath);
    }
}

bool LoadArchives(D2IniConfigStrc * pIni) {
#if D2_TARGET_CLIENT
    BOOL bLoaded = D2Win::Src::D2WinArchive::MPQ_LoadAllDataMpqFiles();
    if (!bLoaded || (bLoaded = D2Win::Src::D2WinArchive::MPQ_LoadAllMediaMpqFiles((::fpRequiredUserAction)D2Win::Src::D2WinArchive::MessageBoxA_InsertPlayDisc, (::fpRequiredUserAction)D2Win::Src::D2WinArchive::MessageBoxA_InsertExpansionDisc, 0, pIni), !bLoaded)) {
      D2Win::Src::D2WinArchive::MPQ_UnloadAllDataMpqFiles();
      return false;
    }
#else
    (void)pIni;
#endif
    return true;
}

int32_t FixedRenderer() {
    return -1;
}

void BeforeWindow() {
}

void OnVideoFailed() {
}

void AfterWindow() {
}

}  // namespace Game::Platform

#endif
