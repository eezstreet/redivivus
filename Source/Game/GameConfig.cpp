// Game configuration glue. See GameConfig.h. Hand-written.

#include "Source/Game/GameConfig.h"
#include "Source/Game/Main.h"
#include "Source/Game/Main.data.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/globals/globals.h"
#include "Source/Fog/Fog.h"
#include "Redivivus/Config/d2_cmdline.h"
#if D2_TARGET_CLIENT
#include "Source/D2gfx/Src/RendererRegistry.h"
#endif

#include <string.h>
#include <stdlib.h>

namespace Game::Config {

namespace {

char gszRendererName[32] = "";
bool gbFullscreen = false;
int32_t gnResolvedRenderer = -1;

struct ModeWord {
    const char* szName;
    eD2ApplicationMode eMode;
};
const ModeWord kModeWords[] = {
    {"server", APPMODE_server},
    {"multiplayer", APPMODE_multiplayer},
    {"launcher", APPMODE_launcher},
    {"expand", APPMODE_expand},
};

struct Ctx {
    D2IniConfigStrc* pIni;
    eD2ApplicationMode* pMode;
};

const ModeWord* FindModeWord(const char* szName) {
    for (const ModeWord& w : kModeWords) {
        if (!strcmp(w.szName, szName)) {
            return &w;
        }
    }
    return nullptr;
}

int FindTableIndex(const char* szName) {
    char szCopy[64];
    strncpy(szCopy, szName, sizeof(szCopy) - 1);
    szCopy[sizeof(szCopy) - 1] = '\0';
    return Game::Main::INI_FindConfigValueIndex((uint8_t*)szCopy);
}

// Size of the string field at nOffset: the room up to the next field the table knows about, at most 24.
int StringFieldSize(int nOffset) {
    int nNext = nOffset + 24;
    for (int i = 0; i < (int)_countof(Game::Main::D2IniConfigValues); i++) {
        const int nOther = Game::Main::D2IniConfigValues[i].nOffset;
        if (nOther > nOffset && nOther < nNext) {
            nNext = nOther;
        }
    }
    return nNext - nOffset;
}

int TypeOf(const char* szName, void*) {
    if (FindModeWord(szName) || !strcmp(szName, "fullscreen")) {
        return D2Config::OPT_BOOL;
    }
    if (!strcmp(szName, "renderer")) {
        return D2Config::OPT_STRING;
    }
    const int nIdx = FindTableIndex(szName);
    return nIdx < 0 ? (int)D2Config::OPT_UNKNOWN : (int)Game::Main::D2IniConfigValues[nIdx].nType;
}

void OnOption(const char* szName, const char* szValue, void* pCtx) {
    Ctx* pC = (Ctx*)pCtx;
    if (const ModeWord* pMode = FindModeWord(szName)) {
        if (D2Config::ParseBool(szValue) && pC->pMode) {
            *pC->pMode = pMode->eMode;
        }
        return;
    }
    if (!strcmp(szName, "fullscreen")) {
        gbFullscreen = D2Config::ParseBool(szValue);
        return;
    }
    if (!strcmp(szName, "renderer")) {
        D2Config::ToLowerAscii(szValue, gszRendererName, sizeof(gszRendererName));
        return;
    }
    const int nIdx = FindTableIndex(szName);
    if (nIdx < 0) {
        return;
    }
    const int nOffset = Game::Main::D2IniConfigValues[nIdx].nOffset;
    char* pField = pC->pIni->bD2ExpMpqExistsOrLanugageCode + nOffset;
    switch (Game::Main::D2IniConfigValues[nIdx].nType) {
      case D2Config::OPT_BOOL:
        *pField = D2Config::ParseBool(szValue) ? 1 : 0;
        break;
      case D2Config::OPT_INT: {
        const int32_t nValue = (int32_t)atoi(szValue);
        memcpy(pField, &nValue, sizeof(nValue));  // the struct is packed: the field may be unaligned
        break;
      }
      case D2Config::OPT_STRING: {
        const int nCap = StringFieldSize(nOffset);
        strncpy(pField, szValue, (size_t)nCap - 1);
        pField[nCap - 1] = '\0';
        break;
      }
    }
}

void OnProblem(const char* szArg, const char* szReason, void*) {
    Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Command line: ignored '%s' (%s)", szArg, szReason);
}

#if D2_TARGET_CLIENT
bool Available(int32_t nId) {
    return D2gfx::Registry::IsAvailable(nId);
}
#endif

}  // namespace

void SetRendererName(const char* szName) {
    D2Config::ToLowerAscii(szName ? szName : "", gszRendererName, sizeof(gszRendererName));
}

void ApplyArgs(D2IniConfigStrc* pIni, int argc, char** argv, int nFirst, eD2ApplicationMode* pMode) {
    Ctx ctx = {pIni, pMode};
    D2Config::Handler handler = {TypeOf, OnOption, OnProblem, &ctx};
    D2Config::ParseArgs(argc, argv, nFirst, handler);
}

int32_t GetResolvedRenderer() {
    return gnResolvedRenderer;
}

#if D2_TARGET_CLIENT
int32_t ResolveRenderer(D2IniConfigStrc* pIni) {
    using namespace D2gfx::Registry;
    int32_t nWant = -1;

    // 1. -renderer= / [VIDEO] RENDERER=
    if (gszRendererName[0] && strcmp(gszRendererName, "auto")) {
        const Descriptor* pDesc = FindByName(gszRendererName);
        if (!pDesc) {
            Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Renderer '%s' is not a renderer name; choosing one", gszRendererName);
        } else if (!pDesc->fns) {
            Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Renderer '%s' is not in this build; choosing another", gszRendererName);
        } else {
            nWant = pDesc->id;
        }
    }

    // 2. the legacy flags, in the order the old selector tested them
    if (nWant < 0) {
        if (pIni->bOPENGL && Available(5)) {
            nWant = 5;
        } else if (pIni->b3DFX && Available(4)) {
            nWant = 4;
        } else if (pIni->bWINDOW && Available(1)) {
            nWant = 1;
        } else if (pIni->bD3D && Available(6)) {
            nWant = 6;
        }
    }

    // 3. the default: a window if one was asked for, else the best full-screen driver
    if (nWant < 0) {
        static const int32_t kWindowed[] = {1, 2, 5};
        static const int32_t kFullscreen[] = {6, 3, 2, 5};
        const int32_t* pList = pIni->bWINDOW ? kWindowed : kFullscreen;
        const int nCount = pIni->bWINDOW ? (int)_countof(kWindowed) : (int)_countof(kFullscreen);
        for (int i = 0; i < nCount && nWant < 0; i++) {
            if (Available(pList[i])) {
                nWant = pList[i];
            }
        }
    }

    // Windowed or full screen: what was asked, unless the driver cannot do it.
    bool bWindowed = pIni->bWINDOW && !gbFullscreen;
    if (nWant >= 0 && bWindowed && !HasCap(nWant, CAP_WINDOWED)) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Renderer '%s' cannot run in a window; using full screen", Find(nWant)->name);
        bWindowed = false;
    }

    pIni->bWINDOW = bWindowed;
    pIni->b3DFX = nWant == 4;
    pIni->bOPENGL = nWant == 5;
    pIni->bD3D = nWant == 6;
    pIni->bRAVE = nWant == 7;
    gnResolvedRenderer = nWant;
    if (nWant >= 0) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Renderer: %s (%s)", Find(nWant)->name, bWindowed ? "windowed" : "full screen");
    }
    return nWant;
}
#else
int32_t ResolveRenderer(D2IniConfigStrc*) {
    // The server renders nothing.
    gnResolvedRenderer = -1;
    return -1;
}
#endif

}  // namespace Game::Config
