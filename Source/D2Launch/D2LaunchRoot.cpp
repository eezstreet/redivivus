#include "Source/D2Launch/D2LaunchRoot.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Launch/Src/CharSel.h"
#include "Source/D2Launch/Launcher.h"
#include "Source/D2Launch/Src/MainMenus.h"
#include "Source/D2Sound/D2Sound.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2Launch/D2Launch.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Win/D2WinScrollbar.h"

#ifndef RECON_FPTD_fnAppModeRun
#define RECON_FPTD_fnAppModeRun
typedef int32_t (__fastcall *fnAppModeRun)(D2IniConfigStrc * pD2IniConfig);
#endif

namespace D2Launch {

// App mode launcher init: stash module handle and return pointer to fAPPMODE_launcher_ReturnAppMode_Caller.
fnAppModeRun * (__fastcall AppModeLauncherInit)(HMODULE hModule) {
    // Static local variables (originally global data)
    static fnAppModeRun gpfnLauncherAppModeRun = &D2Launch::MainMenus::fAPPMODE_launcher_ReturnAppMode_Caller; D2_STATIC_GUARD(gpfnLauncherAppModeRun, "D2Launch::AppModeLauncherInit::gpfnLauncherAppModeRun");
    static HMODULE GameModuleOffset; D2_STATIC_GUARD_BSS(GameModuleOffset, "D2Launch::AppModeLauncherInit::GameModuleOffset");

    GameModuleOffset = hModule;
    return &gpfnLauncherAppModeRun;
}

// Launcher app mode shutdown (no-op).
void __stdcall AppModeLauncherShutdown() {

}

// 1.14d mac: 002c374a
BOOL __stdcall UIMENU_ToggleHardcoreMode(D2ControlMsg * pControlMsg) {
    MainMenus::D2IniData_launcher->eCTEMP_eD2PlayerStatus ^= eD2PlayerStatus::PLAYERSTATUS_Hardcore;
    return 1;
}

// 1.14d mac: 002c2aa8
BOOL __stdcall UIMENU_DisconnectAndReturnToMainMenu(D2ControlMsg * pControlMsg) {
    Launcher::LAUNCHER_DisconnectFromBnet();
    MainMenus::UIMENU_MainMenu();
    return 1;
}

// 1.14d mac: 002c3bf2
BOOL __stdcall MAINMENU_ConnectViaTCPIPAndSelectChar(D2ControlMsg * pControlMsg) {
    char cCurChar;
    MainMenus::D2IniData_launcher->nGAMETYPE = eD2GSGameType::GAMETYPE_LAN_HOST;
    char* pszLocalIp = Fog::Src::Safesock::NET_GetLocalIp();
    char* pszServerIp = MainMenus::D2IniData_launcher->szSERVERIP;
    do {
      cCurChar = *pszLocalIp;
      *pszServerIp = cCurChar;
      pszLocalIp++;
      pszServerIp++;
    } while (cCurChar != '\0');

    MainMenus::OogCurrentCharSelectionMode = eOogCurrentCharSelectionMode::CHAR_SELECTION_TCP_IP;
    MainMenus::D2IniData_launcher->eArenaFlags = eD2ArenaFlags::ARENAFLAG_ClientUpdate;
    BOOL bHasSaveFiles = MainMenus::SAVEFILE_FindAllSaveFiles();
    if (!bHasSaveFiles) {
      MainMenus::UIMENU_CreateHeroSinglePlayer();
    } else {
      D2Sound::Src::D2SoundFast::SOUND_FadeOutAllSoundEffects();
      MainMenus::FORMS_DestroyLists();
      CharSel::UIMENU_CharacterSelectAllGameTypes();
    }

    return 1;
}

BOOL __stdcall MAINMENU_OnPressSkipEmailAddress(D2ControlStrc * pControl) {
    Launcher::gpBNetCallbacks->pfnSendSetEmail("");
    D2Win::Src::D2WinMain::D2WINMAIN_ClearMessageLoopFlag();
    return 1;
}

BOOL __stdcall thunk_UIMENU_MainMenuAgain(D2ControlStrc * pControl) {
    MainMenus::UIMENU_MainMenuAgain();
    return 1;
}

} // namespace D2Launch