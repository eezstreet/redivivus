// The Windows process entry: WinMain, the DIABLO2SRV service, and what a Windows start needs
// before the configuration is read (the launcher's "ready" event, the arguments remembered for a
// relaunch after a patch, the service's working directory). See Source/Game/Platform.h.
// Built only on Windows (the other platforms have Platform/Posix).

#include "Source/Game/Main.h"
#include "Source/Game/Main.data.h"
#include "Source/Game/Platform.h"
#include "Source/Game/GameConfig.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Redivivus/Config/d2_cmdline.h"
#include "Source/Fog/Fog.h"
#include "Source/Storm/Storm.h"
#include "Source/globals/globals.h"
#include "Source/D2Headers/d2_platform.h"

#ifndef RECON_FPTD_pfnAllocateAndInitializeSid
#define RECON_FPTD_pfnAllocateAndInitializeSid
typedef BOOL (__stdcall *pfnAllocateAndInitializeSid)(void * pIdentifierAuthority, uint8_t nSubAuthorityCount, DWORD dwSubAuthority0, DWORD dwSubAuthority1, DWORD dwSubAuthority2, DWORD dwSubAuthority3, DWORD dwSubAuthority4, DWORD dwSubAuthority5, DWORD dwSubAuthority6, DWORD dwSubAuthority7, PSID * pSid);
#endif
#ifndef RECON_FPTD_pfnInitializeAcl
#define RECON_FPTD_pfnInitializeAcl
typedef BOOL (__stdcall *pfnInitializeAcl)(void * pAcl, DWORD nAclLength, DWORD dwAclRevision);
#endif
#ifndef RECON_FPTD_pfnAddAccessDeniedAce
#define RECON_FPTD_pfnAddAccessDeniedAce
typedef BOOL (__stdcall *pfnAddAccessDeniedAce)(void * pAcl, DWORD dwAceRevision, DWORD AccessMask, PSID pSid);
#endif
#ifndef RECON_FPTD_pfnSetSecurityInfo
#define RECON_FPTD_pfnSetSecurityInfo
typedef DWORD (__stdcall *pfnSetSecurityInfo)(HANDLE handle, DWORD ObjectType, DWORD SecurityInfo, PSID psidOwner, PSID psidGroup, void * pDacl, void * pSacl);
#endif

namespace Game::Main {
_SERVICE_STATUS lpServiceStatus_007065fc = {
    /* .dwServiceType = */ 0x10,
    /* .dwCurrentState = */ 0x4,
    /* .dwControlsAccepted = */ 0x5,
    /* .dwWin32ExitCode = */ 0x0,
    /* .dwServiceSpecificExitCode = */ 0x0,
    /* .dwCheckPoint = */ 0x0,
    /* .dwWaitHint = */ 0x0
}; D2_GLOBAL_GUARD(lpServiceStatus_007065fc, "Game::Main::lpServiceStatus_007065fc");
SERVICE_STATUS_HANDLE ghServiceCtrlHandler = nullptr; D2_GLOBAL_GUARD(ghServiceCtrlHandler, "Game::Main::ghServiceCtrlHandler");
uint32_t gnServiceRunning = 0x0; D2_GLOBAL_GUARD(gnServiceRunning, "Game::Main::gnServiceRunning");

// Relaunch. After a patch the launcher restarts the game with no arguments and asks for the
// arguments it last ran with ("UseCmdLine" is set, "CmdLine" holds them plus -skiptobnet). When the
// game starts with arguments they are remembered the same way. szLine is the joined argument line;
// true when it was replaced by the remembered one. These values live in SReg's store, which is the
// settings ini (D2.ini); nothing here touches the registry.
static bool RestoreRelaunchLine(char * szLine, size_t cbLine) {
    char szSaved[D2Config::MAX_LINE];
    int32_t bUseCmdLine = 0;
    bool bReplaced = false;
    if (szLine[0]) {
      if ((size_t)snprintf(szSaved, sizeof(szSaved), "%s -skiptobnet", szLine) < sizeof(szSaved)) {
        Storm::Source::SReg::SRegSaveString("Diablo II", "CmdLine", 0, szSaved);
      }
    } else {
      Storm::Source::SReg::SRegLoadValue("Diablo II", "UseCmdLine", 0, &bUseCmdLine);
      if (bUseCmdLine) {
        szSaved[0] = '\0';
        Storm::Source::SReg::SRegLoadString("Diablo II", "CmdLine", 0, szSaved, sizeof(szSaved));
        szSaved[sizeof(szSaved) - 1] = '\0';
        if (strlen(szSaved) < cbLine) {
          strcpy(szLine, szSaved);
          bReplaced = true;
        }
      } else {
        Storm::Source::SReg::SRegSaveString("Diablo II", "CmdLine", 0, "-skiptobnet");
      }
    }

    Storm::Source::SReg::SRegSaveValue("Diablo II", "UseCmdLine", 0, 0);
    if (gnServiceRunning) {
      szSaved[0] = '\0';
      Storm::Source::SReg::SRegLoadString("Diablo II", "SvcCmdLine", 0, szSaved, sizeof(szSaved));
      szSaved[sizeof(szSaved) - 1] = '\0';
      if (strlen(szSaved) < cbLine) {
        strcpy(szLine, szSaved);
        bReplaced = true;
      }
    }

    return bReplaced;
}

// A service starts in system32; the game's files are beside the executable.
void __stdcall ServiceSetWorkingDirectory() {
    char szInstallPath[MAX_PATH] = "";
    Fog::Source::SFile::SFILE_GetInstallPath(szInstallPath, sizeof(szInstallPath));
    if (gnServiceRunning) {
      /* LPCSTR lpPathName for SetCurrentDirectoryA */ SetCurrentDirectoryA(szInstallPath);
    }
}


BOOL __stdcall LIB_LoadAdvapi32() {
    pfnAllocateAndInitializeSid pfnAllocateSid;
    pfnInitializeAcl pInitializeAcl;
    pfnAddAccessDeniedAce pAddAccessDeniedAce;
    pfnSetSecurityInfo pSetSecurityInfo;
    BOOL nResult;
    _SID_IDENTIFIER_AUTHORITY sSidAuthority;
    uint8_t aclBuf[512];
    sSidAuthority.Value[0] = '\0';
    sSidAuthority.Value[1] = '\0';
    sSidAuthority.Value[2] = '\0';
    sSidAuthority.Value[3] = '\0';
    sSidAuthority.Value[4] = '\0';
    sSidAuthority.Value[5] = '\x01';
    HANDLE hProcess = GetCurrentProcess();
    PSID pSid = (PSID)0x0;
    BOOL bResult = FALSE;
    HMODULE hModule = LoadLibraryA("advapi32.dll");
    if (hModule) {
      /* LPCSTR lpProcName for GetProcAddress */ /* HMODULE hModule for GetProcAddress */ pfnAllocateSid = (pfnAllocateAndInitializeSid)GetProcAddress(hModule, "AllocateAndInitializeSid");
      /* LPCSTR lpProcName for GetProcAddress */ /* HMODULE hModule for GetProcAddress */ /* LPCSTR lpProcName for GetProcAddress */ /* HMODULE hModule for GetProcAddress */ /* LPCSTR lpProcName for GetProcAddress */ /* HMODULE hModule for GetProcAddress */ if (pfnAllocateSid) {
        pInitializeAcl = (pfnInitializeAcl)GetProcAddress(hModule, "InitializeAcl");
        if (pInitializeAcl) {
          pAddAccessDeniedAce = (pfnAddAccessDeniedAce)GetProcAddress(hModule, "AddAccessDeniedAce");
          if (pAddAccessDeniedAce) {
            pSetSecurityInfo = (pfnSetSecurityInfo)GetProcAddress(hModule, "SetSecurityInfo");
            if (pSetSecurityInfo) {
              nResult = (*pfnAllocateSid)(&sSidAuthority, 1, 0, 0, 0, 0, 0, 0, 0, 0, &pSid);
              if (nResult) {
                nResult = (*pInitializeAcl)(aclBuf, 0x200, 2);
                if (nResult) {
                  nResult = (*pAddAccessDeniedAce)(aclBuf, 2, -266338306, pSid);
                  if (nResult) {
                    if ((*pSetSecurityInfo)(hProcess, 6, 0x80000004, (PSID)0x0, (PSID)0x0, aclBuf, nullptr) == 0) {
                      bResult = TRUE;
                    }
                  }
                }
              }
            }
          }
        }
      }

      /* HMODULE hLibModule for FreeLibrary */ FreeLibrary(hModule);
    }
    if (pSid) {
      /* PSID pSid for FreeSid */ FreeSid(pSid);
    }
    return bResult;
}


// lpHandlerProc parameter of RegisterServiceCtrlHandlerA
void __stdcall ERRORMANAGER_ServiceControlHandler(int32_t nServiceControl) {
    // Static local variables (originally global data)
    static BOOL gbApplicationModeCommandLineArgumentFound = 0x1; D2_STATIC_GUARD(gbApplicationModeCommandLineArgumentFound, "Game::Main::ERRORMANAGER_ServiceControlHandler::gbApplicationModeCommandLineArgumentFound");

    switch (nServiceControl) {
      case 4:
        {
          /* LPSERVICE_STATUS lpServiceStatus for SetServiceStatus */ /* SERVICE_STATUS_HANDLE hServiceStatus for SetServiceStatus */ SetServiceStatus(ghServiceCtrlHandler, &lpServiceStatus_007065fc);
          return;
        }
      default:
        {
          return;
        }
      case 1:
        case 5:
          {
            /* LPSERVICE_STATUS lpServiceStatus for SetServiceStatus */ /* SERVICE_STATUS_HANDLE hServiceStatus for SetServiceStatus */ lpServiceStatus_007065fc.dwCurrentState = 3;
            SetServiceStatus(ghServiceCtrlHandler, &lpServiceStatus_007065fc);
            gbApplicationModeCommandLineArgumentFound = 1;
            return;
          }
    }
}



// ServiceMain for the DIABLO2SRV service. Registers the control handler, reports
// SERVICE_RUNNING via SetServiceStatus, runs PreInitApplication(argc, argv), then reports stopped.
// Signature fixed by RET 0x8 and the two [EBP+8]/[EBP+0xc] argument reads; installed as
// lpServiceProc in StartDiablo2ServerAsService, so it is an LPSERVICE_MAIN_FUNCTIONA.
void __stdcall main(DWORD dwNumServicesArgs, LPSTR * lpServiceArgVectors) {
    /* LPHANDLER_FUNCTION lpHandlerProc for RegisterServiceCtrlHandlerA */ /* LPCSTR lpServiceName for RegisterServiceCtrlHandlerA */ gnServiceRunning = 1;
    ghServiceCtrlHandler = RegisterServiceCtrlHandlerA(s_DIABLO2SRV_007065dc, (LPHANDLER_FUNCTION)ERRORMANAGER_ServiceControlHandler);
    /* LPSERVICE_STATUS lpServiceStatus for SetServiceStatus */ /* SERVICE_STATUS_HANDLE hServiceStatus for SetServiceStatus */ SetServiceStatus(ghServiceCtrlHandler, &lpServiceStatus_007065fc);
    PreInitApplication(dwNumServicesArgs, lpServiceArgVectors);
    /* LPSERVICE_STATUS lpServiceStatus for SetServiceStatus */ /* SERVICE_STATUS_HANDLE hServiceStatus for SetServiceStatus */ lpServiceStatus_007065fc.dwCurrentState = 1;
    SetServiceStatus(ghServiceCtrlHandler, &lpServiceStatus_007065fc);
    gnServiceRunning = 0;
}

BOOL StartDiablo2ServerAsService() {
    SERVICE_TABLE_ENTRYA aServiceTable[2];
    if (!(GetVersion() & 0x80000000)) {
      SC_HANDLE hSCManager = OpenSCManagerA((LPCSTR)0x0, (LPCSTR)0x0, 0xf003f);
      if (hSCManager) {
        SC_HANDLE hSCObject = OpenServiceA(hSCManager, s_DIABLO2SRV_007065dc, 0xf01ff);
        if (hSCObject) {
          CloseServiceHandle(hSCObject);
        }

        CloseServiceHandle(hSCManager);
        if (hSCObject) {
          aServiceTable[1].lpServiceName = (LPSTR)0x0;
          aServiceTable[1].lpServiceProc = (LPSERVICE_MAIN_FUNCTIONA)0x0;
          aServiceTable[0].lpServiceName = s_DIABLO2SRV_007065dc;
          aServiceTable[0].lpServiceProc = (LPSERVICE_MAIN_FUNCTIONA)main;
          return StartServiceCtrlDispatcherA(aServiceTable) != 0;
        }
      }
    }

    return 0;
}

// WinMain: decide server/service vs client, load advapi, then PreInitApplication.
int32_t __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int32_t nShowCmd) {
    // Static local variables (originally global data)
    static BOOL WinMain_nShowCmd = 0x0; D2_STATIC_GUARD(WinMain_nShowCmd, "Game::Main::WinMain::WinMain_nShowCmd");

    WinMain_hInstance = hInstance;
    WinMain_nShowCmd = nShowCmd;
    BOOL bStartedAsService = StartDiablo2ServerAsService();
    if (!bStartedAsService) {
      // WinMain hands over the command line as one string, without the program name.
      D2Config::ArgList args;
      Game::Config::SplitLine(lpCmdLine, "d2", &args);
      LIB_LoadAdvapi32();
      PreInitApplication(args.argc, args.argv);
    }

    return 0;
}


} // namespace Game::Main

// Process entry point — the linker resolves `WinMain` at root scope,
// not `Game::Main::WinMain`.
extern "C" int32_t __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int32_t nShowCmd) {
    return Game::Main::WinMain(hInstance, hPrevInstance, lpCmdLine, nShowCmd);
}

namespace Game::Platform {

void BeforeConfig(int32_t * pArgc, char *** pArgv, D2Config::ArgList * pStore) {
    // The launcher waits for this event to know the game is up.
    HANDLE hDiabloOkEvent = OpenEventA(2, 1, "DIABLO_II_OK");
    if (hDiabloOkEvent) {
      SetEvent(hDiabloOkEvent);
      CloseHandle(hDiabloOkEvent);
    }

    // After a patch the launcher restarts the game with no arguments, and the arguments it last ran
    // with are used instead.
    char szLine[D2Config::MAX_LINE];
    if (!D2Config::JoinArgs(*pArgc, *pArgv, 1, szLine, sizeof(szLine))) {
      Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Command line too long; the rest is ignored");
    }
    if (Game::Main::RestoreRelaunchLine(szLine, sizeof(szLine))) {
      Game::Config::SplitLine(szLine, "d2", pStore);
      *pArgc = pStore->argc;
      *pArgv = pStore->argv;
    }
    Game::Main::ServiceSetWorkingDirectory();
}

int RunFromLine(const char * szLine) {
    // WinMain may write into the line it parses: it gets a copy.
    const size_t cb = strlen(szLine) + 1;
    char * szCopy = (char *)malloc(cb);
    if (!szCopy) {
      return 1;
    }
    memcpy(szCopy, szLine, cb);
    const int32_t nResult = Game::Main::WinMain(GetModuleHandleA(nullptr), nullptr, szCopy, SW_SHOWDEFAULT);
    free(szCopy);
    return nResult;
}

}  // namespace Game::Platform

namespace Game::Platform {
bool PreferOpenGL() {
    return false;
}
}  // namespace Game::Platform
