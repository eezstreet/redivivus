// The Carbon Mac shell's half of Game::Platform (Source/Game/Platform.h): what ApplicationMain does
// differently there. The other platforms use Source/Game/Platform/Desktop.cpp. Hand-written.

#include "Source/D2Headers/d2_platform.h"

#if !defined(_WIN32) && D2_MAC_CARBON

#include "Source/Game/Platform.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Win/D2Win.h"
#include "Source/Storm/Storm.h"
#include "Source/MacSpecific/Source/MacShell/MacShell.h"
#include <Carbon/Carbon.h>

namespace Game::Platform {

bool AppDataPath(char * szOut, int nSize) {
    return FOG_MacGetBlizzardSupportPath(szOut, nSize) != 0;
}

FILE * OpenForWrite(const char * szPath) {
    return FOpenResolveMacPath(szPath, "w");
}

void StartSystemSurvey() {
    char szExePath[1024];
    if (MAC_GetSharedSupportPath(szExePath, 0x400)) {
      Storm::Source::SSTR::SStrPack(szExePath, "/SystemSurvey", 0x400);
      if (MACSEC_IsBlizzardSigned(szExePath) == 1) {
        MAC_SpawnProcess(szExePath);
      }
    }
}

bool LoadArchives(D2IniConfigStrc * pIni) {
    BOOL bLoaded = D2Win::Src::D2WinArchive::MPQ_LoadAllDataMpqFiles();
    if (!bLoaded || (bLoaded = D2Win::Src::D2WinArchive::MPQ_LoadAllMediaMpqFiles((::fpRequiredUserAction)0, (::fpRequiredUserAction)0, 0, pIni), !bLoaded)) {
      Str255 szMpqError;
      GetIndString(szMpqError, 200, 0xd);
      ParamText(szMpqError, "\p", "\p", "\p");
      StopAlert(0x211, 0);
      D2Win::Src::D2WinArchive::MPQ_UnloadAllDataMpqFiles();
      return false;
    }
    return true;
}

int32_t FixedRenderer() {
    // The Mac 1.14d (0019ebbe) has only the OpenGL row and always asks for it.
    return RENDERER_OpenGL;
}

void BeforeWindow() {
    MAC_ApplyDisplayModuleSettings();
}

void OnVideoFailed() {
    MAC_ResetVideoSettingsAndExit();
}

void AfterWindow() {
    MAC_EnableMenus();
}

}  // namespace Game::Platform

#endif
