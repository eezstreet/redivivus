#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/UI/EscMenu.h"
#include "Source/D2Client/UI/Path.h"
#include "Source/D2CMP/D2CMP.h"
#include "Source/D2Client/ClientModeInGame.h"
#include "Source/D2Client/Core/Archive.h"
#include "Source/D2Client/Engine/Cursor.h"
#include "Source/D2Client/D2GfxDataStrc.h"
#include "Source/D2Client/Engine/Gfx.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/Game/Rendering.h"
#include "Source/D2Client/Game/Sound.h"
#include "Source/D2Client/Game/View.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/UI/Automap.h"
#include "Source/D2Client/UI/Text.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/Unit/Missile.h"
#include "Source/D2Client/Warden/WardenClient.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Sound/D2Sound.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Client/D2ClientRoot.h"
#include "Source/D2Client/UI/EscMenu.data.h"

// The ESC menu. Every label and value is text from redivivus.tbl (keys EscMenu*), drawn in the game's Exocet fonts;
// a key that is not in the table shows as its name without the EscMenu prefix. The rows of each page are in the
// tables below, next to the functions that read and change the setting each row stands for.

D2EscMenuUIFlagStrc gaEscMenuUIFlags[38] = {
    {},
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x1,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x1,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {},
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x1,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x1,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x1,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x1,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    },
    {
        /* .nEnabled = */ 0x1,
        /* .nHideable = */ 0x0,
        /* .nSavedState = */ 0x0
    }
}; D2_GLOBAL_GUARD(gaEscMenuUIFlags, "gaEscMenuUIFlags");

namespace D2Client::UI::EscMenu {

namespace {

enum Kind { ROW_TITLE, ROW_LINK, ROW_CHOICE, ROW_SLIDER, ROW_NUMBER };
enum Page { PAGE_MAIN, PAGE_OPTIONS, PAGE_SOUND, PAGE_VIDEO, PAGE_AUTOMAP, PAGE_GAMEPLAY, PAGE_COUNT };
enum Action { ACT_EXIT = -1, ACT_RETURN = -2, ACT_CONTROLS = -3 };
enum Resolution { RES_640, RES_800, RES_CUSTOM };

// One line of a page. ROW_TITLE: a heading. ROW_LINK: opens page nTarget, or runs an Action. ROW_CHOICE: steps
// through the values named by aszValue. ROW_SLIDER: nMin to nMax in steps of nStep. ROW_NUMBER: a number typed in,
// from nMin to nMax. pfnShown hides the row when it returns 0 (null: always shown).
struct Row {
    Kind eKind;
    const char* szLabel;
    const char* aszValue[4];
    int nMin, nMax, nStep;
    int (*pfnGet)();
    void (*pfnSet)(int);
    BOOL (*pfnShown)();
    int nTarget;
};

struct PageRows {
    const Row* aRows;
    int nRows;
};

const int kFontRow = 2;       // Exocet, as the names on the character select screen
const int kFontTitle = 3;
const int kMaxRows = 16;
const int kMaxEdge = 300;     // the label starts and the value ends this far from the centre of the screen
const int kBarWidth = 289;    // the slider art, and the 265 px its knob travels
const int kTravel = 265;
const int kMinWidth = 800, kMinHeight = 600, kMaxSize = 8192;

// 300 px from the centre, less on the 640x480 screen so that the pentagrams beside the text stay on it.
int Edge();

// ---- State ------------------------------------------------------------------------------------------------

int gnPage = PAGE_MAIN;
int gnSel = 0;                 // the selected row of the page
bool gbPressed = false;        // the mouse button is down on a row
bool gbDragging = false;       // ... on a slider
bool gbEditing = false;        // a number is being typed
bool gbEditFresh = false;      // nothing typed yet: the first key replaces the number
char gszEdit[8] = "";
int gnCustomW = 1280, gnCustomH = 720;
int gnLight = 2, gnShadows = 1, gnPerspective = 1, gnGamma = 0x9b, gnContrast = 100;
DC6* gpBarColorDC6 = nullptr;
DC6* gpSkullDC6 = nullptr;
int gnStarW = 0, gnStarH = 0;

// ---- Settings ---------------------------------------------------------------------------------------------

int Edge() {
    const int nRoom = ui::ScreenSizeX / 2 - 12 - gnStarW - 8;
    return nRoom < kMaxEdge ? nRoom : kMaxEdge;
}

int Clamp(int n, int nLow, int nHigh) { return n < nLow ? nLow : (n > nHigh ? nHigh : n); }

void SaveIni(const char* szSection, const char* szKey, int nValue) {
    char szValue[16];
    snprintf(szValue, sizeof(szValue), "%d", nValue);
    Storm::Source::SIni::SetString(szSection, szKey, szValue);
}

void SaveReg(const char* szKey, int nValue) {
    Storm::Source::SReg::SRegSaveValue((char*)"Diablo II", (char*)szKey, 0, nValue);
}

int LoadReg(const char* szKey, int nDefault) {
    int32_t nValue = nDefault;
    Storm::Source::SReg::SRegLoadValue((char*)"Diablo II", (char*)szKey, 0, &nValue);
    return nValue;
}

// sound
BOOL SoundOn() { return GAME::Sound::SOUND_IsInitializedDup(); }
int GetVolume() { return D2Sound::Src::D2SoundFast::SOUND_GetMasterVolume(); }
void SetVolume(int n) { D2Sound::Src::D2SoundFast::SOUND_SetMasterVolume(n); }
int GetMusic() { return D2Sound::Src::D2SoundFast::SOUND_GetMusicVolume(); }
void SetMusic(int n) { D2Sound::Src::D2SoundFast::SOUND_SetMusicVolume(n); }
BOOL Has3D() { return Sound::SOUND_IsDirectSoundAvailable(); }
int Get3D() { return GAME::Sound::SOUND_Is3DMixerActive(); }
void Set3D(int n) { if (n != Get3D()) Sound::SOUND_ToggleSoundMixerBinary(); }
BOOL HasEax() { return Sound::SOUND_IsEaxAvailable(); }
int GetEax() { return GAME::Sound::SOUND_IsEaxMixerActive(); }
void SetEax(int n) { if (n != GetEax()) Sound::SOUND_CycleSoundMixerMode(); }
BOOL Is3DOn() { return GAME::Sound::SOUND_Is3DMixerActive(); }
int GetBias() { return D2Sound::Src::D2SoundFast::SOUND_GetPositionalBias(); }
void SetBias(int n) { D2Sound::Src::D2SoundFast::SOUND_SetPositionalBias(n); }
int GetSpeech() { return D2Sound::Src::D2SoundFast::SOUND_GetNpcSpeech(); }

// NPC speech: 0 audio only, 1 text only, 2 both.
void SetSpeech(int n) {
    D2Sound::Src::D2SoundFast::SOUND_SetNpcSpeech(n);
#if defined(_WIN32)
    Warden::WARDEN_SetGlobalFlag(n != 1);
#endif
    Text::TEXT_SetTextDisplayMode(n != 0);
}

// video
int GetResolution() {
    int nW = 0, nH = 0;
    if (!D2gfx::D2GFX::D2GFX_GetResolutionMode()) {
        return RES_640;
    }
    D2gfx::D2GFX::D2GFX_GetWindowSizeByResolutionMode(2, &nW, &nH);
    return nW == 800 && nH == 600 ? RES_800 : RES_CUSTOM;
}

// 640x480 is mode 0; the others are mode 2, at 800x600 or at the custom size. The size is also kept in the ini file
// ([VIDEO] WIDTH and HEIGHT, which -res sets for one run).
void SetResolution(int n) {
    SaveReg("Resolution", n != RES_640);
    if (n == RES_640) {
        ClientModeInGame::CLIENT_SetScreenResolution(0);
        return;
    }
    const int nW = n == RES_CUSTOM ? gnCustomW : 0, nH = n == RES_CUSTOM ? gnCustomH : 0;
    D2gfx::D2GFX::D2GFX_SetCustomResolution(nW, nH);
    SaveIni("VIDEO", "WIDTH", nW);
    SaveIni("VIDEO", "HEIGHT", nH);
    ClientModeInGame::CLIENT_SetScreenResolution(2, 1);
}

BOOL IsCustom() { return GetResolution() == RES_CUSTOM; }
int GetWidth() { return gnCustomW; }
int GetHeight() { return gnCustomH; }

// A new custom size takes effect at once when the custom size is the one in use.
void SetSize(int nW, int nH) {
    gnCustomW = Clamp(nW, kMinWidth, kMaxSize);
    gnCustomH = Clamp(nH, kMinHeight, kMaxSize);
    if (IsCustom()) {
        SetResolution(RES_CUSTOM);
    }
}
void SetWidth(int n) { SetSize(n, gnCustomH); }
void SetHeight(int n) { SetSize(gnCustomW, n); }

// Colour grading and vertical sync belong to the OpenGL renderer; the other renderers have neither.
BOOL HasVideoHooks() { return D2gfx::D2GFX::D2GFX_VideoSetting(D2gfx::D2GFX::D2GFX_VIDEO_VSYNC, 0, nullptr, 0) >= 0; }
int GetGrading() { return D2gfx::D2GFX::D2GFX_VideoSetting(D2gfx::D2GFX::D2GFX_VIDEO_LUT, 0, nullptr, 0); }
void SetGrading(int n) {
    const char* szLut = n ? "act" : "";  // the LUT of the current act (act1..act5), until /lut or -lut picks one
    D2gfx::D2GFX::D2GFX_VideoSetting(D2gfx::D2GFX::D2GFX_VIDEO_LUT, 1, szLut, n);
    Storm::Source::SIni::SetString("VIDEO", "LUT", szLut);
}
int GetVSync() { return D2gfx::D2GFX::D2GFX_VideoSetting(D2gfx::D2GFX::D2GFX_VIDEO_VSYNC, 0, nullptr, 0); }
void SetVSync(int n) {
    D2gfx::D2GFX::D2GFX_VideoSetting(D2gfx::D2GFX::D2GFX_VIDEO_VSYNC, 1, nullptr, n);
    ClientModeInGame::D2IniData_client->bVSYNC = n != 0;
    SaveIni("VIDEO", "VSYNC", n);
}

// Interpolate Frames: draw at 60 Hz and glide the camera and the player between the 25 Hz game ticks.
int GetInterp() { return ClientModeInGame::D2IniData_client->bUNLOCKFPS && ClientModeInGame::D2IniData_client->bFRAMEINTERP; }
void SetInterp(int n) {
    ClientModeInGame::D2IniData_client->bUNLOCKFPS = n != 0;
    ClientModeInGame::D2IniData_client->bFRAMEINTERP = n != 0;
    D2gfx::D2GFX::D2GFX_SetUnlockedFrames(n != 0);
    SaveIni("VIDEO", "UNLOCKFPS", n);
    SaveIni("VIDEO", "FRAMEINTERP", n);
}

// Light quality: 0 low, 1 medium, 2 high.
void ApplyLight(int n) {
    D2gfx::D2GFX::D2GFX_SetLowQuality(n == 0);
    UNIT::Missile::LIGHTMAP_SetQualityLevel(n == 2);
}
int GetLight() { return gnLight; }
void SetLight(int n) { gnLight = n; SaveReg("Light Quality", n); ApplyLight(n); }
int GetShadows() { return gnShadows; }
void SetShadows(int n) { gnShadows = n; SaveReg("Blended Shadows", n); D2gfx::D2GFX::D2GFX_SetBlendedShadows(n); }
BOOL CanPerspective() { return D2gfx::D2GFX::D2GFX_GetPerspectiveCapable(); }
int GetPerspective() { return gnPerspective; }
void SetPerspective(int n) {
    gnPerspective = n;
    SaveReg("Perspective", n);
    D2gfx::D2GFX::D2GFX_SetPerspective(n);
    // The view is the world area of the layout (beside any open panels), not the whole window: Path sets it the same way.
    UI::Path::TypeOfUiOverlayOverWorld(UI::Path::DRAW_GetWorldTypeOfBorder());
}
BOOL CanGamma() { return D2gfx::D2GFX::D2GFX_CheckGamma(); }
int GetGamma() { return gnGamma; }
void SetGamma(int n) { gnGamma = n; SaveReg("Gamma", n); GAME::Rendering::SetupGamma(n); }
void SetContrast(int n) {
    gnContrast = n;
    SaveReg("Contrast", n);
    D2gfx::D2GFX::D2GFX_SetOption(0xb, n);
    D2gfx::D2GFX::D2GFX_SetGamma(0);
}

// gameplay
int GetAutoGold() { return ClientModeInGame::D2IniData_client->bAUTOGOLD; }
void SetAutoGold(int n) {
    ClientModeInGame::D2IniData_client->bAUTOGOLD = n != 0;
    SaveIni("GAMEPLAY", "AUTOGOLD", n);
}

int GetIlvl() { return ClientModeInGame::D2IniData_client->bSHOWILVL; }
void SetIlvl(int n) { ClientModeInGame::D2IniData_client->bSHOWILVL = n != 0; SaveIni("GAMEPLAY", "SHOWILVL", n); }
int GetSockets() { return ClientModeInGame::D2IniData_client->bSHOWSOCKETS; }
void SetSockets(int n) { ClientModeInGame::D2IniData_client->bSHOWSOCKETS = n != 0; SaveIni("GAMEPLAY", "SHOWSOCKETS", n); }
int GetHpMp() { return ClientModeInGame::D2IniData_client->bALWAYSHPMP; }
void SetHpMp(int n) { ClientModeInGame::D2IniData_client->bALWAYSHPMP = n != 0; SaveIni("GAMEPLAY", "ALWAYSHPMP", n); }

// automap
int GetMapMode() { return Automap::AUTOMAP_GetMiniMapType(); }
void SetMapMode(int n) { Automap::AUTOMAP_SetMiniMapType(n); SaveReg("AutoMapMode", n); }
int GetMapFade() { return Automap::AUTOMAP_GetFade(); }
void SetMapFade(int n) { Automap::AUTOMAP_SetFade(n); SaveReg("AutoMapFade", n); }
int GetMapCenters() { return Automap::AUTOMAP_GetCenters(); }
void SetMapCenters(int n) { Automap::AUTOMAP_SetCenters(n); }
BOOL HasParty() { return Automap::AUTOMAP_GetParty(); }
int GetParty() { return Automap::AUTOMAP_GetParty(); }
void SetParty(int n) { Automap::AUTOMAP_SetParty(n); }
int GetPartyNames() { return Automap::AUTOMAP_GetParty() && Automap::AUTOMAP_GetPartyNames(); }
void SetPartyNames(int n) { Automap::AUTOMAP_SetPartyNames(n); }

// ---- Pages ------------------------------------------------------------------------------------------------

#define OFF_ON "EscMenuSmallOff", "EscMenuSmallOn"
#define NO_YES "EscMenuSmallNo", "EscMenuSmallYes"
#define BACK { ROW_LINK, "EscMenuPrevious", {}, 0, 0, 0, nullptr, nullptr, nullptr, PAGE_OPTIONS }

const Row kMain[] = {
    { ROW_LINK, "EscMenuOptions", {}, 0, 0, 0, nullptr, nullptr, nullptr, PAGE_OPTIONS },
    { ROW_LINK, "EscMenuSaveAndExit", {}, 0, 0, 0, nullptr, nullptr, nullptr, ACT_EXIT },
    { ROW_LINK, "EscMenuReturnToGame", {}, 0, 0, 0, nullptr, nullptr, nullptr, ACT_RETURN },
};

const Row kOptions[] = {
    { ROW_LINK, "EscMenuSoundOptions", {}, 0, 0, 0, nullptr, nullptr, SoundOn, PAGE_SOUND },
    { ROW_LINK, "EscMenuVideoOptions", {}, 0, 0, 0, nullptr, nullptr, nullptr, PAGE_VIDEO },
    { ROW_LINK, "EscMenuGameplayOptions", {}, 0, 0, 0, nullptr, nullptr, nullptr, PAGE_GAMEPLAY },
    { ROW_LINK, "EscMenuAutomapOptions", {}, 0, 0, 0, nullptr, nullptr, nullptr, PAGE_AUTOMAP },
    { ROW_LINK, "EscMenuControls", {}, 0, 0, 0, nullptr, nullptr, nullptr, ACT_CONTROLS },
    { ROW_LINK, "EscMenuPrevious", {}, 0, 0, 0, nullptr, nullptr, nullptr, PAGE_MAIN },
};

const Row kSound[] = {
    { ROW_TITLE, "EscMenuSoundOptions" },
    { ROW_SLIDER, "EscMenuSoundVolume", {}, 0, 100, 5, GetVolume, SetVolume, SoundOn },
    { ROW_SLIDER, "EscMenuMusicVolume", {}, 0, 100, 5, GetMusic, SetMusic, SoundOn },
    { ROW_CHOICE, "EscMenu3DSound", { OFF_ON }, 0, 0, 0, Get3D, Set3D, Has3D },
    { ROW_CHOICE, "EscMenuEAX", { OFF_ON }, 0, 0, 0, GetEax, SetEax, HasEax },
    { ROW_SLIDER, "EscMenu3DBias", {}, 0, 100, 5, GetBias, SetBias, Is3DOn },
    { ROW_CHOICE, "EscMenuNpcSpeech", { "EscMenuAudioOnly", "EscMenuTextOnly", "EscMenuAudioText" }, 0, 0, 0, GetSpeech, SetSpeech, SoundOn },
    BACK,
};

const Row kVideo[] = {
    { ROW_TITLE, "EscMenuVideoOptions" },
    { ROW_CHOICE, "EscMenuResolution", { "EscMenu640x480", "EscMenu800x600", "EscMenuCustom" }, 0, 0, 0, GetResolution, SetResolution },
    { ROW_NUMBER, "EscMenuWidth", {}, kMinWidth, kMaxSize, 0, GetWidth, SetWidth, IsCustom },
    { ROW_NUMBER, "EscMenuHeight", {}, kMinHeight, kMaxSize, 0, GetHeight, SetHeight, IsCustom },
    { ROW_CHOICE, "EscMenuColorGrading", { OFF_ON }, 0, 0, 0, GetGrading, SetGrading, HasVideoHooks },
    { ROW_CHOICE, "EscMenuVSync", { OFF_ON }, 0, 0, 0, GetVSync, SetVSync, HasVideoHooks },
    { ROW_CHOICE, "EscMenuInterpolateFrames", { OFF_ON }, 0, 0, 0, GetInterp, SetInterp },
    { ROW_CHOICE, "EscMenuLightQuality", { "EscMenuLow", "EscMenuMedium", "EscMenuHigh" }, 0, 0, 0, GetLight, SetLight },
    { ROW_CHOICE, "EscMenuBlendedShadows", { OFF_ON }, 0, 0, 0, GetShadows, SetShadows },
    { ROW_CHOICE, "EscMenuPerspective", { OFF_ON }, 0, 0, 0, GetPerspective, SetPerspective, CanPerspective },
    { ROW_SLIDER, "EscMenuGamma", {}, 0x37, 0xff, 10, GetGamma, SetGamma, CanGamma },
    BACK,
};

const Row kAutomap[] = {
    { ROW_TITLE, "EscMenuAutomapOptions" },
    { ROW_CHOICE, "EscMenuAutomapMode", { "EscMenuFull", "EscMenuMini" }, 0, 0, 0, GetMapMode, SetMapMode },
    { ROW_CHOICE, "EscMenuAutoMapFade", { "EscMenuSmallNo", "EscMenuCenter", "EscMenuEverything", "EscMenuAuto" }, 0, 0, 0, GetMapFade, SetMapFade },
    { ROW_CHOICE, "EscMenuAutomapCenter", { NO_YES }, 0, 0, 0, GetMapCenters, SetMapCenters },
    { ROW_CHOICE, "EscMenuAutomapParty", { NO_YES }, 0, 0, 0, GetParty, SetParty },
    { ROW_CHOICE, "EscMenuAutomapPartyNames", { NO_YES }, 0, 0, 0, GetPartyNames, SetPartyNames, HasParty },
    BACK,
};

const Row kGameplay[] = {
    { ROW_TITLE, "EscMenuGameplayOptions" },
    { ROW_CHOICE, "EscMenuAutoGoldPickup", { OFF_ON }, 0, 0, 0, GetAutoGold, SetAutoGold },
    { ROW_CHOICE, "EscMenuShowItemLevel", { OFF_ON }, 0, 0, 0, GetIlvl, SetIlvl },
    { ROW_CHOICE, "EscMenuShowItemSockets", { OFF_ON }, 0, 0, 0, GetSockets, SetSockets },
    { ROW_CHOICE, "EscMenuAlwaysShowHealthMana", { OFF_ON }, 0, 0, 0, GetHpMp, SetHpMp },
    BACK,
};

#define PAGE_OF(a) { a, (int)(sizeof(a) / sizeof(a[0])) }
const PageRows kPages[PAGE_COUNT] = { PAGE_OF(kMain), PAGE_OF(kOptions), PAGE_OF(kSound), PAGE_OF(kVideo), PAGE_OF(kAutomap), PAGE_OF(kGameplay) };

// ---- Rows on the screen -----------------------------------------------------------------------------------

const Row& RowOf(int n) { return kPages[gnPage].aRows[n]; }
bool IsShown(const Row& r) { return !r.pfnShown || r.pfnShown(); }
bool IsSelectable(const Row& r) { return r.eKind != ROW_TITLE && IsShown(r); }

int ValueCount(const Row& r) {
    int n = 0;
    while (n < 4 && r.aszValue[n]) {
        n++;
    }
    return n;
}

// The rows of the page that are shown, in order; how many.
int ShownRows(int* aRows) {
    int n = 0;
    for (int i = 0; i < kPages[gnPage].nRows && n < kMaxRows; i++) {
        if (IsShown(RowOf(i))) {
            aRows[n++] = i;
        }
    }
    return n;
}

int PitchOf(int nShown) {
    const int nRoom = Inv::ScreenSizeY - 0x50 - 20;
    return nShown * 40 > nRoom ? nRoom / nShown : 40;
}

int TopOf(int nShown, int nPitch) {
    return (Inv::ScreenSizeY - 0x50) / 2 - nPitch * nShown / 2;
}

// The row under a y position, or -1 when there is none that can be selected.
int RowAtY(int nY) {
    int aRows[kMaxRows];
    const int nShown = ShownRows(aRows);
    const int nPitch = PitchOf(nShown);
    const int nTop = TopOf(nShown, nPitch);
    const int nIndex = (nY - nTop) / nPitch;
    if (nY < nTop || nIndex >= nShown || !IsSelectable(RowOf(aRows[nIndex]))) {
        return -1;
    }
    return aRows[nIndex];
}

void OpenPage(int nPage) {
    gbEditing = false;
    gnPage = nPage;
    gnSel = kPages[nPage].nRows - 1;  // the last row: Back, or Return to Game
}

void Play(eD2Sounds eSound) {
    Sound::SOUND_PlaySound(eSound, nullptr, 0, 0, 0);
}

void Consume(D2UIMouseMsgStrc* pMsg) {
    pMsg->bHandled = 1;
    pMsg->dwResult = 0;
    Storm::SMsgBreakHandlerChain(pMsg);
}

// ---- Typed numbers ----------------------------------------------------------------------------------------

void EndEdit(bool bApply) {
    if (gbEditing && bApply && gszEdit[0]) {
        RowOf(gnSel).pfnSet(atoi(gszEdit));
    }
    gbEditing = false;
}

void BeginEdit() {
    snprintf(gszEdit, sizeof(gszEdit), "%d", RowOf(gnSel).pfnGet());
    gbEditing = true;
    gbEditFresh = true;
}

// ---- Changing a row ---------------------------------------------------------------------------------------

// One step of a choice (round the ends) or a slider (stopping at them).
void Step(int nDir) {
    const Row& r = RowOf(gnSel);
    if (r.eKind == ROW_CHOICE) {
        const int n = ValueCount(r);
        r.pfnSet((r.pfnGet() + nDir + n) % n);
    } else if (r.eKind == ROW_SLIDER) {
        const int nOld = r.pfnGet();
        const int nNew = Clamp(nOld + nDir * r.nStep, r.nMin, r.nMax);
        if (nNew == nOld) {
            return;
        }
        r.pfnSet(nNew);
    } else {
        return;
    }
    Play(eD2Sounds::SOUND_CURSOR_PASS);
}

void Activate(D2UIMouseMsgStrc* pMsg) {
    const Row& r = RowOf(gnSel);
    if (!IsSelectable(r)) {
        return;
    }
    if (r.eKind == ROW_NUMBER) {
        if (gbEditing) {
            EndEdit(true);
        } else {
            BeginEdit();
        }
    } else if (r.eKind == ROW_CHOICE) {
        Step(1);
    } else if (r.eKind == ROW_LINK) {
        Play(eD2Sounds::SOUND_CURSOR_SELECT);
        if (r.nTarget >= 0) {
            OpenPage(r.nTarget);
        } else if (r.nTarget == ACT_EXIT) {
            ClientModeInGame::D2CLIENT_SetExitVar1(0);
            SendMessageA(pMsg->hWnd, 0x10, 0, 0);
            GAME::Game::D2CLIENT_SetExitVar2(1);
            ESCMENU_RestoreUIState(1);
        } else if (r.nTarget == ACT_RETURN) {
            ESCMENU_RestoreUIState(1);
        } else {
            ui::SetUIFlag(eD2UIvars::UI_ESCMENU, eD2UIvarsSetType::UI_RESET, 0);
            ui::SetUIFlag(eD2UIvars::UI_CONFIG, eD2UIvarsSetType::UI_SET, 0);
        }
    }
}

// A slider row: the right end of its art is at the edge of the values, the knob travels kTravel px inside it.
int BarRight() { return ui::ScreenSizeX / 2 + Edge(); }
int TrackLeft() { return BarRight() - kBarWidth - 1 + 12; }

// The slider row is set from the mouse.
void DragSlider(int nMouseX) {
    const Row& r = RowOf(gnSel);
    const int nSteps = (r.nMax - r.nMin) / r.nStep;
    const int nPos = Clamp(nMouseX - TrackLeft(), 0, kTravel);
    const int nNew = r.nMin + (nPos * nSteps + kTravel / 2) / kTravel * r.nStep;
    if (nNew != r.pfnGet()) {
        r.pfnSet(nNew);
        Play(eD2Sounds::SOUND_CURSOR_PASS);
    }
}

void Navigate(int nDir) {
    EndEdit(true);
    int aRows[kMaxRows];
    const int nShown = ShownRows(aRows);
    int nAt = 0;
    for (int i = 0; i < nShown; i++) {
        if (aRows[i] == gnSel) {
            nAt = i;
        }
    }
    for (int n = 0; n < nShown; n++) {
        nAt = (nAt + nDir + nShown) % nShown;
        if (IsSelectable(RowOf(aRows[nAt]))) {
            gnSel = aRows[nAt];
            break;
        }
    }
    Play(eD2Sounds::SOUND_CURSOR_PASS);
}

// ---- Text -------------------------------------------------------------------------------------------------

// The text of a key of redivivus.tbl; a key that is not there comes out as its name without "EscMenu".
const uint16_t* TextOf(const char* szKey, uint16_t* wszFallback) {
    uint16_t* pText = nullptr;
    if (D2Lang::StrTable::strtable::STRTABLE_LookupString((uint8_t*)szKey, &pText)) {
        return pText;
    }
    const char* szName = !strncmp(szKey, "EscMenu", 7) ? szKey + 7 : szKey;
    int n = 0;
    for (; szName[n] && n < 47; n++) {
        wszFallback[n] = (uint8_t)szName[n];
    }
    wszFallback[n] = 0;
    return wszFallback;
}

// Draws white text in the font set now, its left edge at nX and its baseline at nY.
void DrawLabel(const uint16_t* wszText, int nX, int nY) {
    D2Win::Src::D2WinFont::DRAW_text((uint16_t*)wszText, nX, nY, 0, 0);  // colour 0 is white
}

// Centred on nCenter by the HD font's own widths: the string goes in a box as wide as the sprite font makes it (plus
// the 8 px DRAW_text adds) and the renderer centres it there.
void DrawCentered(const uint16_t* wszText, int nCenter, int nY) {
    D2Win::Src::D2WinFont::DRAW_text((uint16_t*)wszText, nCenter - (D2Win::Src::D2WinFont::DRAW_text0((uint16_t*)wszText) + 8) / 2, nY, 0, 1);
}

int WidthOf(const uint16_t* wszText) {
    return D2Win::Src::D2WinFont::DRAW_text0((uint16_t*)wszText);
}

// A number, or the digits being typed with a cursor, ending at nRight.
void DrawNumber(const char* szDigits, bool bCursor, int nRight, int nBaseline) {
    uint16_t wsz[16];
    int n = 0;
    for (; szDigits[n] && n < 10; n++) {
        wsz[n] = (uint8_t)szDigits[n];
    }
    if (bCursor) {
        wsz[n++] = '_';
    }
    wsz[n] = 0;
    DrawLabel(wsz, nRight - WidthOf(wsz), nBaseline);
}

// A slider: the bar art of the original menu, the filled part, and the skull on the value.
void DrawSlider(const Row& r, int nRowTop, int nPitch) {
    const int nBottom = nRowTop + nPitch / 2 + 15;
    const int nBoxLeft = BarRight() - kBarWidth;
    const int nOffset = kTravel * (r.pfnGet() - r.nMin) / (r.nMax - r.nMin);
    const int nFilled = nOffset + 12;
    Engine::Gfx::D2GFX_DrawSolidRectExBySize(nBoxLeft, nBottom - 0x1e, nFilled, 0x1e, 0, DRAW_TRANSPARENT);
    Engine::Gfx::D2GFX_DrawSolidRectExBySize(nBoxLeft + nFilled, nBottom - 0x1e, kBarWidth - nFilled, 0x1e, 0, 1);
    D2Win::Src::D2WinFont::IMAGE_DrawDC6ImageOnScreen(gpBarColorDC6, BarRight(), nBottom, 2, DRAW_SOLID, -1);
    D2GfxDataStrc sSkull;
    memset(&sSkull, 0, sizeof(sSkull));
    sSkull.pDC6 = gpSkullDC6;
    D2gfx::D2GFX::D2GFX_DrawImage(&sSkull, nBoxLeft - 1 + nOffset, nBottom - 1, -1, DRAW_SOLID, nullptr);
}

} // namespace

// ---- Input ------------------------------------------------------------------------------------------------

void __stdcall INPUT_EscMenuMouseDown(D2UIMouseMsgStrc* pMsg) {
    EndEdit(true);
    const int nRow = RowAtY(::D2Client::UI::Layout::MsgY(pMsg));
    if (nRow != -1) {
        gnSel = nRow;
    }
    gbPressed = nRow != -1;
    gbDragging = nRow != -1 && RowOf(nRow).eKind == ROW_SLIDER && ::D2Client::UI::Layout::MsgX(pMsg) > TrackLeft() - 40;
    if (gbDragging) {
        DragSlider(::D2Client::UI::Layout::MsgX(pMsg));
    }
    Consume(pMsg);
}

void __stdcall INPUT_EscMenuMouseUp(D2UIMouseMsgStrc* pMsg) {
    if (gbPressed && !gbDragging && RowAtY(::D2Client::UI::Layout::MsgY(pMsg)) == gnSel) {
        Activate(pMsg);
    }
    GAME::Game::UI_ResetInputState();
    gbPressed = gbDragging = false;
    Consume(pMsg);
}

void __stdcall INPUT_EscMenuNavigateNext(D2UIMouseMsgStrc* pMsg) {
    Navigate(1);
    Consume(pMsg);
}

void __stdcall INPUT_EscMenuNavigatePrev(D2UIMouseMsgStrc* pMsg) {
    Navigate(-1);
    Consume(pMsg);
}

void __stdcall INPUT_EscMenuOptionDecrease(D2UIMouseMsgStrc* pMsg) {
    Step(-1);
    Consume(pMsg);
}

void __stdcall INPUT_EscMenuOptionIncrease(D2UIMouseMsgStrc* pMsg) {
    Step(1);
    Consume(pMsg);
}

void __stdcall INPUT_EscMenuExecuteSelection(D2UIMouseMsgStrc* pMsg) {
    Activate(pMsg);
    Consume(pMsg);
}

// Digits (top row or number pad), backspace and escape. Only while a number is being typed; at any other time the
// key goes on to whatever else wants it.
void __stdcall INPUT_EscMenuEditKey(D2UIMouseMsgStrc* pMsg) {
    if (!gbEditing) {
        return;
    }
    const int nKey = (int)(pMsg->nWParam & 0xff);
    int nLen = (int)strlen(gszEdit);
    if (gbEditFresh) {
        gszEdit[0] = 0;
        nLen = 0;
        gbEditFresh = false;
    }
    if (nKey == 0x1b) {
        EndEdit(false);
    } else if (nKey == 8) {
        if (nLen) {
            gszEdit[nLen - 1] = 0;
        }
    } else if (nLen < 4) {
        gszEdit[nLen] = (char)('0' + (nKey >= 0x60 ? nKey - 0x60 : nKey - 0x30));
        gszEdit[nLen + 1] = 0;
    }
    Consume(pMsg);
}

// ---- Setup ------------------------------------------------------------------------------------------------

// Loads the widgets and puts the settings the player saved back in force.
void __stdcall ESCMENU_Initialize() {
    gpBarColorDC6 = Core::Archive::IMAGE_LoadDC6Ex("DATA\\GLOBAL\\UI\\Widgets\\OptBarC", 0);
    gpSkullDC6 = Core::Archive::IMAGE_LoadDC6Ex("DATA\\GLOBAL\\UI\\Widgets\\OptSkull", 0);

    // The spinning star's largest frame.
    D2GfxDataStrc sStar;
    memset(&sStar, 0, sizeof(sStar));
    sStar.pDC6 = ui::UI_GetCursorIconIndex();
    gnStarW = gnStarH = 0;
    const uint32_t nFrames = D2CMP::SRC::CelCmp::IMAGE_GetFramesCount(sStar.pDC6);
    for (sStar.nFrameNumber = 0; (uint32_t)sStar.nFrameNumber < nFrames; sStar.nFrameNumber++) {
        DC6Block* pFrame = D2CMP::SRC::CelCmp::CELCMP_GetDC6BlockFromGfxData(&sStar);
        gnStarW = Clamp(D2CMP::SRC::CelCmp::GetDC6Width(pFrame), gnStarW, 1 << 16);
        gnStarH = Clamp(D2CMP::SRC::CelCmp::GetDC6Height(pFrame), gnStarH, 1 << 16);
    }

    int nW = 0, nH = 0;
    D2gfx::D2GFX::D2GFX_GetWindowSizeByResolutionMode(2, &nW, &nH);
    if (nW != 800 || nH != 600) {
        gnCustomW = nW;
        gnCustomH = nH;
    }

    gnLight = LoadReg("Light Quality", 2);
    ApplyLight(gnLight);
    gnShadows = LoadReg("Blended Shadows", 1);
    D2gfx::D2GFX::D2GFX_SetBlendedShadows(gnShadows);
    if (D2gfx::D2GFX::D2GFX_GetPerspectiveCapable()) {
        SetPerspective(LoadReg("Perspective", 1));
    } else {
        gnPerspective = 0;
    }
    gnGamma = LoadReg("Gamma", 0x9b);
    if (D2gfx::D2GFX::D2GFX_CheckGamma()) {
        SetGamma(gnGamma);
    }
    SetContrast(LoadReg("Contrast", D2gfx::D2GFX::D2GFX_GetRendererMode() != eD2RendererMode::Glide ? 100 : 0));
    const int nMapMode = LoadReg("AutoMapMode", 0), nMapFade = LoadReg("AutoMapFade", 0);
    Automap::AUTOMAP_SetMiniMapType(nMapMode > 2 ? 0 : nMapMode);
    Automap::AUTOMAP_SetFade(nMapFade > 4 ? 0 : nMapFade);
    if (GAME::Sound::SOUND_IsInitializedDup()) {
        SetSpeech(GetSpeech());
    }
    ClientModeInGame::CLIENT_SetScreenResolution(LoadReg("Resolution", 1) ? 2 : 0);
    OpenPage(PAGE_MAIN);
}

void __stdcall ESCMENU_Shutdown() {
    DC6** appWidgets[2] = { &gpBarColorDC6, &gpSkullDC6 };
    for (DC6** ppWidget : appWidgets) {
        if (*ppWidget) {
            Core::Archive::DC6_FreeAndDelete(*ppWidget);
            *ppWidget = nullptr;
        }
    }
}

// Opens the menu on a page, after putting the panels that are open out of the way (and remembering them).
void __fastcall ESCMENU_ShowMenu(int32_t bHideUI, int32_t nMenuIndex) {
    if (bHideUI) {
        eD2UIvars eUI = eD2UIvars::UI_GAME;
        for (int i = 0; i < 38; i++, eUI += eD2UIvars::UI_INVENTORY) {
            gaEscMenuUIFlags[i].nSavedState = 0;
            if (gaEscMenuUIFlags[i].nEnabled) {
                if (gaEscMenuUIFlags[i].nHideable) {
                    gaEscMenuUIFlags[i].nSavedState = ui::GetUIFlag(eUI);
                }
                if (ui::GetUIFlag(eUI)) {
                    ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_RESET, 0);
                }
            }
        }
    }

    ui::SetUIFlag(eD2UIvars::UI_ESCMENU, eD2UIvarsSetType::UI_SET, 0);
    OpenPage(nMenuIndex >= 0 && nMenuIndex < PAGE_COUNT ? nMenuIndex : PAGE_MAIN);
}

void __fastcall ESCMENU_RestoreUIState(int32_t bRestoreFlags) {
    gbEditing = false;
    if (ui::GetUIFlag(eD2UIvars::UI_ESCMENU)) {
        ui::SetUIFlag(eD2UIvars::UI_ESCMENU, eD2UIvarsSetType::UI_RESET, 0);
    }
    if (!bRestoreFlags) {
        return;
    }

    eD2UIvars eUI = eD2UIvars::UI_GAME;
    for (int i = 0; i < 38; i++, eUI += eD2UIvars::UI_INVENTORY) {
        if (gaEscMenuUIFlags[i].nSavedState) {
            ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_SET, 0);
        }
    }
}

// ---- Drawing ----------------------------------------------------------------------------------------------

void __stdcall DRAW_EscMenu() {
    static uint32_t nStarFrame;
    static int nLastMouseX, nLastMouseY;

    const int nMouseX = ::D2Client::UI::Layout::UiMouseX();
    const int nMouseY = ::D2Client::UI::Layout::UiMouseY();
    if (nMouseX != nLastMouseX || nMouseY != nLastMouseY) {
        nLastMouseX = nMouseX;
        nLastMouseY = nMouseY;
        if (gbDragging) {
            DragSlider(nMouseX);
        } else if (!gbEditing && RowAtY(nMouseY) != -1) {
            gnSel = RowAtY(nMouseY);
        }
    }

    int aRows[kMaxRows];
    const int nShown = ShownRows(aRows);
    const int nPitch = PitchOf(nShown);
    const int nTop = TopOf(nShown, nPitch);
    const int nCenter = ui::ScreenSizeX / 2;
    if (!IsShown(RowOf(gnSel))) {
        gnSel = aRows[nShown - 1];
    }

    uint16_t wszLabel[48], wszValue[48];
    const int nPrevFont = D2Win::Src::D2WinFont::SetAndReturnLastFont(kFontRow);
    int nSelTop = nTop;
    for (int i = 0; i < nShown; i++) {
        const Row& r = RowOf(aRows[i]);
        const int nRowTop = nTop + i * nPitch;
        if (aRows[i] == gnSel) {
            nSelTop = nRowTop;
        }
        D2Win::Src::D2WinFont::SetAndReturnLastFont(r.eKind == ROW_TITLE ? kFontTitle : kFontRow);
        const uint16_t* wszText = TextOf(r.szLabel, wszLabel);
        const int nBaseline = nRowTop + (nPitch + (int)D2Win::Src::D2WinFont::D2WINFONT_GetCurrentFontHeight()) / 2;
        if (r.eKind == ROW_TITLE || r.eKind == ROW_LINK) {
            DrawCentered(wszText, nCenter, nBaseline);
            continue;
        }

        DrawLabel(wszText, nCenter - Edge(), nBaseline);
        if (r.eKind == ROW_CHOICE) {
            const int nValue = r.pfnGet();
            const uint16_t* wszChoice = TextOf(r.aszValue[nValue >= 0 && nValue < ValueCount(r) ? nValue : 0], wszValue);
            DrawLabel(wszChoice, nCenter + Edge() - WidthOf(wszChoice), nBaseline);
        } else if (r.eKind == ROW_NUMBER) {
            const bool bTyping = gbEditing && aRows[i] == gnSel;
            char szNumber[16];
            snprintf(szNumber, sizeof(szNumber), "%d", r.pfnGet());
            DrawNumber(bTyping ? gszEdit : szNumber, bTyping, nCenter + Edge(), nBaseline);
        } else {
            DrawSlider(r, nRowTop, nPitch);
        }
    }
    D2Win::Src::D2WinFont::SetAndReturnLastFont(nPrevFont);

    // The pentagram spins on both sides of the selected row.
    D2GfxDataStrc sStar;
    memset(&sStar, 0, sizeof(sStar));
    sStar.pDC6 = ui::UI_GetCursorIconIndex();
    const int nStarY = nSelTop + (nPitch + gnStarH) / 2;
    sStar.nFrameNumber = nStarFrame ? 8 - nStarFrame : 0;
    D2gfx::D2GFX::D2GFX_DrawImage(&sStar, nCenter - Edge() - 12 - gnStarW, nStarY, -1, DRAW_SOLID, nullptr);
    sStar.nFrameNumber = nStarFrame;
    D2gfx::D2GFX::D2GFX_DrawImage(&sStar, nCenter + Edge() + 12, nStarY, -1, DRAW_SOLID, nullptr);
    if (ui::DRAW_CheckTickRateLimiter()) {
        nStarFrame = (nStarFrame + 1) % 8;
    }
}

#if !defined(_WIN32) && D2_OS_MAC
void __stdcall ESCMENU_ShowConfirmMenuSave() {
    ui::UI_CloseActivePanels(0, 0);
    ui::UI_ClearCursorAnimationState();
    ESCMENU_ShowMenu(1, PAGE_MAIN);
    ui::UI_SetCursorAnimationFlag();
    ui::UI_UpdateCursorAnimationTimer();
}

BOOL __stdcall ESCMENU_IsQuitRequested() {
    return 0;
}

void __stdcall ESCMENU_ShowConfirmMenuQuit() {
    ESCMENU_ShowConfirmMenuSave();
}
#endif

} // namespace D2Client::UI::EscMenu
