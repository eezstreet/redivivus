// The Game::Platform steps shared by Windows, Linux and the modern Mac: the same file system and
// archive calls everywhere. The Carbon Mac shell has its own (MacShell/MacPlatform.cpp), so this file
// is empty there. See Source/Game/Platform.h. Hand-written.

#include "Source/Game/Platform.h"


#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Win/D2Win.h"
#include "Source/Fog/Fog.h"

namespace Game::Platform {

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

