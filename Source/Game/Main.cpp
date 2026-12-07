#include "Source/Game/Main.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/Game/GameConfig.h"
#include "Source/Game/Platform.h"
#include "Redivivus/Config/d2_cmdline.h"
#include "Redivivus/Config/d2_settings_path.h"
#include "Source/D2Common/D2Common.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2MCPClient/D2MCPClient.h"
#include "Source/D2Sound/D2Sound.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/Fog/Fog.h"
#include "Source/globals/globals.h"
#include "Source/D2Client/ClientModeInGame.h"
#include "Source/D2Multi/Src/ChatDlg.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Launch/D2LaunchRoot.h"
#include "Source/Game/Main.data.h"
#if D2_TARGET_CLIENT
#elif D2_TARGET_SERVER
#include "Redivivus/Server/ServerHost.h"
static_assert(sizeof(void*) != 4 || sizeof(D2IniConfigStrc) == 0x3cd, "D2IniConfigStrc is 0x3cd bytes on 32-bit");
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E

#ifndef D2_ALLOC_AT
#define D2_ALLOC_AT(size, szFile, nLine) Fog::Memory::AllocClientMemory((size), (szFile), (nLine), 0)
#endif

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif


#ifndef RECON_FPTD_fpRequiredUserAction
#define RECON_FPTD_fpRequiredUserAction
typedef BOOL (*fpRequiredUserAction)();
#endif

namespace Game::Main {
fnAppModeRun * CurrentApplication = (fnAppModeRun *)0x00000000; D2_GLOBAL_GUARD(CurrentApplication, "Game::Main::CurrentApplication");
eD2ApplicationMode geModState = eD2ApplicationMode::Exit; D2_GLOBAL_GUARD(geModState, "Game::Main::geModState");
HINSTANCE WinMain_hInstance = (HINSTANCE)0x00000000; D2_GLOBAL_GUARD(WinMain_hInstance, "Game::Main::WinMain_hInstance");
} // namespace Game::Main

namespace Game::Main {

void * MISC_OperatorNewShim(uint32_t nSize) {
    void* pMemory = Storm::Source::SMem::SMemAlloc(nSize, "new", -1, 0);
    return pMemory;
}

void __stdcall CloseDiablo() {
    exit(-1);
}

// The ini file and the ignore list: what a run starts from before the command line is applied.
void MISC_InitD2IniBase(D2IniConfigStrc * pD2IniData) {
    memset(pD2IniData, 0, sizeof(*pD2IniData));
    Game::Config::LoadIni(pD2IniData);
    D2Common::Chat::Ignorelist::MISC_InitIgnorelist();
}

// Applies a command line given as one string (the Mac Carbon shell has only that). Everything
// else passes real arguments to Game::Config::ApplyArgs.
void __thiscall MISC_ParseCommandLineAndPutIntoD2IniData(char * szText, D2IniConfigStrc * pD2IniData) {
    D2Config::ArgList args;
    Game::Config::SplitLine(szText, "d2", &args);
    Game::Config::ApplyArgs(pD2IniData, args.argc, args.argv, 1, nullptr);
}

void __fastcall MISC_InitD2IniAndIgnorelist(D2IniConfigStrc * D2IniData, char * szCommandLine) {
    MISC_InitD2IniBase(D2IniData);
    MISC_ParseCommandLineAndPutIntoD2IniData(szCommandLine, D2IniData);
}

// Dispatch current app mode via ApplicationBootstrapArray: init -> run -> shutdown for selected mode.
int32_t __stdcall ApplicationRunCurrentMode(D2IniConfigStrc * pD2IniData) {
    // Static local variables (originally global data)
    // One row per app mode. Before 1.14 each mode was a DLL Game.exe loaded and asked for its
    // table (QueryInterface); the mode names are the command-line words above. 0 "modstate0"
    // (none.dll; also the loop's quit value), 1 "client" (D2Client.dll), 2 "server"
    // (D2Server.dll), 3 "multiplayer" (D2Multi.dll), 4 "launcher" (D2Launch.dll), 5 "expand"
    // (D2EClient.dll, already in 1.00, part of D2Client in 1.14d); 1.00 also had 6 "multilan"
    // (D2MultiLAN.dll). The server target puts its host in D2Server.dll's row.
#if D2_TARGET_CLIENT
    static D2AppModeBootstrapStrc sModStateFunc[6] = {
    {
        /* .init = */ nullptr,
        /* .destroy = */ nullptr
    },
    {
        /* .init = */ &D2Client::ClientModeInGame::AppModeClientInit,
        /* .destroy = */ &D2Client::ClientModeInGame::AppModeClientShutdown
    },
    {
        /* .init = */ nullptr,
        /* .destroy = */ nullptr
    },
    {
        /* .init = */ &D2Multi::ChatDlg::AppModeMultiplayerInit,
        /* .destroy = */ &D2Multi::ChatDlg::AppModeMultiplayerShutdown
    },
    {
        /* .init = */ &D2Launch::AppModeLauncherInit,
        /* .destroy = */ &D2Launch::AppModeLauncherShutdown
    },
    {
        /* .init = */ &D2Client::ClientModeInGame::AppModeClientInit,
        /* .destroy = */ &D2Client::ClientModeInGame::AppModeClientShutdown
    }
}; D2_STATIC_GUARD(sModStateFunc, "Game::Main::ApplicationRunCurrentMode::sModStateFunc");
#elif D2_TARGET_SERVER
    static D2AppModeBootstrapStrc sModStateFunc[6] = {
    {
        /* .init = */ nullptr,
        /* .destroy = */ nullptr
    },
    {
        /* .init = */ nullptr,
        /* .destroy = */ nullptr
    },
    {
        /* .init = */ &Redivivus::Server::ServerHost_Init,
        /* .destroy = */ &Redivivus::Server::ServerHost_Shutdown
    },
    {
        /* .init = */ nullptr,
        /* .destroy = */ nullptr
    },
    {
        /* .init = */ nullptr,
        /* .destroy = */ nullptr
    },
    {
        /* .init = */ nullptr,
        /* .destroy = */ nullptr
    }
}; D2_STATIC_GUARD(sModStateFunc, "Game::Main::ApplicationRunCurrentMode::sModStateFunc");
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif

    int32_t modeResult;
    if (static_cast<uint32_t>(geModState) - 1 <= 4) {
      if (!sModStateFunc[static_cast<uint32_t>(geModState)].init) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x133);
        exit(-1);
      } else {
        if (!sModStateFunc[static_cast<uint32_t>(geModState)].destroy) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x134);
          exit(-1);
        }

        CurrentApplication = sModStateFunc[static_cast<uint32_t>(geModState)].init(WinMain_hInstance);
        modeResult = (**CurrentApplication)(pD2IniData);
        sModStateFunc[static_cast<uint32_t>(geModState)].destroy();
        return modeResult;
      }
    }

    return 0;
}

// Main app init. Client path loads MPQ data/media, sets renderer/window, optional keyhook, sound/gamma/vsync, then loops ApplicationRunCurrentMode until exit. On exit unloads MPQs and cleans up.
int __fastcall ApplicationMain(HINSTANCE hInstance, D2IniConfigStrc * pD2IniData, eD2ApplicationMode eAppMode) {
    // Static local variables (originally global data)
    static uint32_t gbEnableKeyhookDll = 0x0; D2_STATIC_GUARD(gbEnableKeyhookDll, "Game::Main::ApplicationMain::gbEnableKeyhookDll");
    static HMODULE ghKeyhookDll = (HMODULE)0x00000000; D2_STATIC_GUARD(ghKeyhookDll, "Game::Main::ApplicationMain::ghKeyhookDll");

    BOOL bMpqLoaded;
    FARPROC pfnKeyhook;
    if (pD2IniData->bCRASHAPP == 1) {
      Fog::Src::ErrorManager::CrashGame();
    }

    geModState = eAppMode;
    eD2RendererMode eRenderer = eD2RendererMode::None;
    BOOL bSoundInit = 0;
    BOOL bWindowCreated = 0;
    Fog::Source::SFile::SFILE_InitializeFileSystem((uint32_t)pD2IniData->bDIRECT, 0);
    Fog::Src::AsyncData::STRUCT_AllocAsyncData(1, 0);
    Fog::Return();
    Fog::Src::D2Net::NET_SERVER_SentPacketLog_Clear();
    if (geModState != eD2ApplicationMode::Server) {
#if D2_TARGET_CLIENT
      if (!Game::Platform::LoadArchives(pD2IniData)) {
        return 0;
      }

      bMpqLoaded = Fog::D2CheckExpansionGame();
      *(BOOL*)pD2IniData->bD2ExpMpqExistsOrLanugageCode = bMpqLoaded;
#elif D2_TARGET_SERVER
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif
    }

    D2Lang::StrTable::strtable::MISC_GetLanguageCode();
    // Chosen once, in PreInitApplication (Game::Config::ResolveRenderer): -renderer, the legacy
    // flags, the platform's preference, then the build's default.
    eRenderer = Game::Config::GetResolvedRenderer();
    if (eRenderer == eD2RendererMode::None && geModState != eD2ApplicationMode::Server) {
      eRenderer = Game::Config::ResolveRenderer(pD2IniData);
    }

    BOOL bWindowed = pD2IniData->bWINDOW != 0;
    int nResolution = *(int*)pD2IniData->bD2ExpMpqExistsOrLanugageCode ? 2 : 0;
    if (geModState != eD2ApplicationMode::Server) {
#if D2_TARGET_CLIENT
      HWND hWnd;
      bMpqLoaded = D2Win::Src::D2WinMain::D2GFX_PreSetupBeforeCreatingWindow(hInstance, eRenderer, bWindowed, (uint32_t)!pD2IniData->bNOCOMPRESS);
      if (!bMpqLoaded) {
        Game::Platform::OnVideoFailed();
        return 0;
      }
      Game::Platform::BeforeWindow();
      if (pD2IniData->bPERSPECTIVE && D2gfx::Registry::HasCap(eRenderer, D2gfx::Registry::CAP_ACCELERATED)) {
        D2gfx::D2GFX::D2GFX_SetPerspective(1);
      }

      bMpqLoaded = D2Win::D2GFX::CreateWindowWithChecks(bWindowed, nResolution);
      if (!bMpqLoaded) {
        D2gfx::D2GFX::D2GFX_Release();
        Game::Platform::OnVideoFailed();
        return 0;
      }
#if defined(_WIN32)
      if (gbEnableKeyhookDll) {
        /* LPCSTR lpLibFileName for LoadLibraryA */ ghKeyhookDll = LoadLibraryA("Keyhook.dll");
      }
      /* LPCSTR lpProcName for GetProcAddress */ /* HMODULE hModule for GetProcAddress */ if (ghKeyhookDll) {
        pfnKeyhook = GetProcAddress(ghKeyhookDll, "InstallKeyboardHook");
        if (pfnKeyhook) {
          hWnd = D2gfx::D2GFX::GetHwnd();
          ((intptr_t (__stdcall *)(HWND))pfnKeyhook)(hWnd);
        }
      }
#endif
#elif D2_TARGET_SERVER
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif

      bWindowCreated = 1;
    }
    Game::Platform::AfterWindow();
#if D2_TARGET_CLIENT
    if (pD2IniData->bQUALITY) {
      D2gfx::D2GFX::D2GFX_ToggleLowQuality();
    }
    if (pD2IniData->nGAMMA) {
      D2gfx::D2GFX::D2GFX_SetGamma(pD2IniData->nGAMMA);
    }
    if (pD2IniData->bVSYNC) {
      D2gfx::D2GFX::D2GFX_EnableVSync();
    }
#elif D2_TARGET_SERVER
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif

    int32_t nFixedAspectRatio = 1;
    Storm::Source::SReg::SRegLoadValue("Diablo II", "Fixed Aspect Ratio", 0, &nFixedAspectRatio);
#if D2_TARGET_CLIENT
    if (pD2IniData->bASPECT || nFixedAspectRatio != 1) {
      D2gfx::D2GFX::D2GFX_DisableFixAspect();
    }
#elif D2_TARGET_SERVER
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif
    if (!*(int*)pD2IniData->bD2ExpMpqExistsOrLanugageCode) {
      Storm::Source::SReg::SRegSaveValue("Diablo II", "Resolution", 0, 0);
    }
#if D2_TARGET_CLIENT
    if (!pD2IniData->bNOSOUND && geModState != eD2ApplicationMode::Server) {
      D2Sound::Sound::SOUND_Initialize(*(uint32_t*)pD2IniData->bD2ExpMpqExistsOrLanugageCode, (uint32_t)pD2IniData->bSOUNDBKG);
      bSoundInit = 1;
    }
#elif D2_TARGET_SERVER
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif

    while (geModState != eD2ApplicationMode::Exit) {
      if (geModState == eD2ApplicationMode::Server) {
#if D2_TARGET_CLIENT
        if (bSoundInit) {
          D2Sound::Sound::SOUND_ShutdownDirectSound();
          bSoundInit = 0;
        }
        if (bWindowCreated) {
          D2Win::D2GFX::D2GFX_ShutdownSpriteCacheAndWindow();
          D2gfx::D2GFX::D2GFX_Release();
          bWindowCreated = 0;
        }
#elif D2_TARGET_SERVER
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif
      }

      geModState = static_cast<eD2ApplicationMode>(ApplicationRunCurrentMode(pD2IniData));
    }

#if D2_TARGET_CLIENT
    if (bSoundInit) {
      D2Sound::Sound::SOUND_ShutdownDirectSound();
    }
    if (bWindowCreated) {
      D2Win::D2GFX::D2GFX_ShutdownSpriteCacheAndWindow();
      D2gfx::D2GFX::D2GFX_Release();
    }

    D2Win::Src::D2WinArchive::MPQ_UnloadAllDataMpqFiles();
#elif D2_TARGET_SERVER
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif
#if D2_TARGET_CLIENT && defined(_WIN32)
    if (ghKeyhookDll) {
      /* LPCSTR lpProcName for GetProcAddress */ /* HMODULE hModule for GetProcAddress */ pfnKeyhook = GetProcAddress(ghKeyhookDll, "UninstallKeyboardHook");
      if (pfnKeyhook) {
        (*pfnKeyhook)();
      }

      /* HMODULE hLibModule for FreeLibrary */ FreeLibrary(ghKeyhookDll);
    }
#elif D2_TARGET_SERVER
#elif D2_TARGET_CLIENT
// The Mac build has no keyboard hook DLL.
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif

    Fog::Src::AsyncData::STRUCT_FreeAsyncData();
#if D2_TARGET_CLIENT
    D2MCPClient::McpConnect::FreeMCP();
#elif D2_TARGET_SERVER
#else
#error "Main.cpp: define exactly one of D2_TARGET_CLIENT or D2_TARGET_SERVER"
#endif
    if (pD2IniData->pBNetClientCallbacks) {
      pD2IniData->pBNetClientCallbacks->pfnDisconnect();
    }

    D2Common::Chat::Ignorelist::IGNORELIST_Shutdown();
    Fog::Memory::FreeMemoryPool(nullptr);
    return 0;
}

BOOL __stdcall ReturnTrue() {
    return 1;
}

// Early app bootstrap: set log path, parse cmdline/registry for app mode, init INI, then ApplicationMain.
void __fastcall PreInitApplication(int32_t argc, char * * argv) {
    D2IniConfigStrc pD2IniData;
    char szVersionString[260];
    // argv is the real argument vector: argv[0] the program, argv[1..] the arguments.
    Storm::Source::SSTR::SStrPrintf(szVersionString, 0x104, "v%d.%02d", 1, 0xe);
    Fog::Source::SFile::FILETOOLS_SetLogFilePathWithoutDateAndExtension2("D2");
    Fog::Src::ErrorManager::ERRORMANAGER_InitErrorManager("Diablo II", szVersionString, 1);
    // What the platform does first (Windows: the launcher's event, a relaunch's arguments).
    D2Config::ArgList platformArgs;
    Game::Platform::BeforeConfig(&argc, &argv, &platformArgs);

    // The whole configuration: defaults, then the settings ini, then argv, then the one decision
    // for the renderer. It rewrites bWINDOW to whether the run is windowed; which renderer was
    // chosen is asked of Game::Config::GetResolvedRenderer / D2gfx.
    eD2ApplicationMode eAppMode = eD2ApplicationMode::Launcher;
    Game::Config::LoadFromCommandLine(&pD2IniData, argc, argv, &eAppMode);
    pD2IniData.pTrueFunction = ReturnTrue;
    D2Common::Chat::Ignorelist::MISC_InitIgnorelist();

    ApplicationMain(WinMain_hInstance, &pD2IniData, eAppMode);
}


} // namespace Game::Main
