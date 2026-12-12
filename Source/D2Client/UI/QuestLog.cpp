#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/UI/QuestLog.h"
#include "Source/D2Client/UI/QuestLogList.h"
#include "Source/D2CMP/D2CMP.h"
#include "Source/D2Client/Core/Archive.h"
#include "Source/D2Client/Engine/Cursor.h"
#include "Source/D2Client/D2ClientRoot.h"
#include "Source/D2Client/D2GSPacketSrv0x5D.h"
#include "Source/D2Client/D2GfxDataStrc.h"
#include "Source/D2Client/Engine/Gfx.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/Game/Msg.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/Source/ClientEngine.h"
#include "Source/D2Client/UI/EscMenu.h"
#include "Source/D2Client/UI/Path.h"
#include "Source/D2Client/UI/SkillDesc.h"
#include "Source/D2Client/UI/Text.h"
#include "Source/D2Client/UI/npcmenu.h"
#include "Source/D2Client/UI/npcmenu/Merc.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/Unit/CUnit.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/Fog/Fog.h"
#include "Source/globals/globals.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Client/Game/Game.data.h"
#include "Source/D2Client/UI/QuestLog.data.h"
#include "Source/D2Client/UI/ui.data.h"

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif

#ifndef RECON_FPTD_fnUnitIterCallback
#define RECON_FPTD_fnUnitIterCallback
typedef void (__fastcall *fnUnitIterCallback)(void * pUnit);
#endif

// also labelled: gaQuestIconData_SevenTombs
// The quest a quest-log string index stands for (the index NPCs and the 0x5E packet use), or -1 for none.
static const int8_t gaQuestIdByIndex[0x25] = {
    -1, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, -1,
    0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, -1, 0x11,
    0x12, 0x13, 0x14, 0x15, 0x16, -1, 0x19, 0x1a,
    0x1b, -1, -1, -1, -1, -1, 0x22, 0x23,
    0x24, 0x25, 0x26, 0x27, 0x28
}; D2_STATIC_GUARD(gaQuestIdByIndex, "gaQuestIdByIndex");
static D2QuestLogPanelRectStrc gaQuestLogPanelRects[4] = {
    {
        /* .nLeft = */ 0x28,
        /* .nRight = */ 0x4b,
        /* .nTop = */ 0x0,
        /* .nBottom = */ 0x0,
        /* .nTextY = */ 0x0
    },
    {},
    {
        /* .nLeft = */ 0x28,
        /* .nRight = */ 0x4b,
        /* .nTop = */ 0x0,
        /* .nBottom = */ 0x0,
        /* .nTextY = */ 0x0
    },
    {}
}; D2_STATIC_GUARD(gaQuestLogPanelRects, "gaQuestLogPanelRects");
D2QuestLogStrc gQuestLog = {}; D2_GLOBAL_GUARD(gQuestLog, "gQuestLog");

namespace D2Client::UI::QuestLog {

void __stdcall QUESTLOG_ResetState() {
    gQuestLog.bQuestLogIconPressed = 0;
    gQuestLog.bQuestLogOpenBtnPressed = 0;
    gQuestLog.bQuestLogWindowOpen = '\0';
    gQuestLog.nQuestLogSelectedIcon = -1;
    gQuestLog.bQuestLogCloseBtnPressed = 0;
    gQuestLog.bQuestLogLevelUpCinematicPlayed = 0;
    gQuestLog.bQuestLogBossCinematicPlayed = 0;
    gQuestLog.bZooSpawnArmed = 0;
    gQuestLog.bZooMonsterSpawned = 0;
}

// Lazy-loads all quest log DC6 image assets on first call. Checks INV_GetItemDescDirtyFlag to avoid redundant loads, then conditionally loads 6 DC6 files via IMAGE_LoadDC6Ex: questbackground, questtabs (classic vs expansion variant), questsockets, questdone, invps, and questlast. All file paths are sprintf-formatted into a 260-byte buffer using format strings from gTxtCompilationMemPool.pOverflow with "DATA\\GLOBAL" directory prefix.
// 1.14d mac: 000d698e
void __stdcall LoadQuestimages() {
    char szPathBuffer[260];
    uint8_t bAlreadyLoaded = INV_GetItemDescDirtyFlag();
    if (bAlreadyLoaded != '\0') {
      return;
    }
    if (!gQuestLog.questbackground) {
      sprintf(szPathBuffer, "%s\\ui\\menu\\questbackground", "DATA\\GLOBAL");
      gQuestLog.questbackground = Core::Archive::IMAGE_LoadDC6Ex(szPathBuffer, 0);
    }
    if (!gQuestLog.questtabs) {
      BOOL bIsExpansion;
      bIsExpansion = Fog::D2CheckExpansionGame();
      if (!bIsExpansion || (bIsExpansion = GAME::Game::CLIENT_CheckExpansion() , !bIsExpansion)) {
        sprintf(szPathBuffer, "%s\\ui\\menu\\questtabs", "DATA\\GLOBAL");
      } else {
        sprintf(szPathBuffer, "%s\\ui\\menu\\expquesttabs", "DATA\\GLOBAL");
      }

      gQuestLog.questtabs = Core::Archive::IMAGE_LoadDC6Ex(szPathBuffer, 0);
    }
    if (!gQuestLog.questsockets) {
      sprintf(szPathBuffer, "%s\\ui\\menu\\questsockets", "DATA\\GLOBAL");
      gQuestLog.questsockets = Core::Archive::IMAGE_LoadDC6Ex(szPathBuffer, 0);
    }
    if (!gQuestLog.questdone) {
      sprintf(szPathBuffer, "%s\\ui\\menu\\questdone", "DATA\\GLOBAL");
      gQuestLog.questdone = Core::Archive::IMAGE_LoadDC6Ex(szPathBuffer, 0);
    }
    if (!gQuestLog.invps) {
      sprintf(szPathBuffer, "%s\\ui\\menu\\invps", "DATA\\GLOBAL");
      gQuestLog.invps = Core::Archive::IMAGE_LoadDC6Ex(szPathBuffer, 0);
    }
    if (gQuestLog.questlast) {
      return;
    }

    sprintf(szPathBuffer, "%s\\ui\\menu\\questlast", "DATA\\GLOBAL");
    gQuestLog.questlast = Core::Archive::IMAGE_LoadDC6Ex(szPathBuffer, 0);
}

// 1.14d mac: 000d5c1a
void __stdcall FreeQuestImages() {
    if (gQuestLog.questbackground) {
      Core::Archive::DC6_FreeAndDelete(gQuestLog.questbackground);
      gQuestLog.questbackground = 0;
    }
    if (gQuestLog.questtabs) {
      Core::Archive::DC6_FreeAndDelete(gQuestLog.questtabs);
      gQuestLog.questtabs = 0;
    }
    if (gQuestLog.questlast) {
      Core::Archive::DC6_FreeAndDelete(gQuestLog.questlast);
      gQuestLog.questlast = 0;
    }
    if (gQuestLog.questsockets) {
      Core::Archive::DC6_FreeAndDelete(gQuestLog.questsockets);
      gQuestLog.questsockets = 0;
    }
    if (gQuestLog.questdone) {
      Core::Archive::DC6_FreeAndDelete(gQuestLog.questdone);
      gQuestLog.questdone = 0;
    }
    if (gQuestLog.invps) {
      Core::Archive::DC6_FreeAndDelete(gQuestLog.invps);
      gQuestLog.invps = 0;
    }

    DC6** ppActImage = gQuestLog.pQuestLogActImages;
    do {
      if (*ppActImage) {
        Core::Archive::DC6_FreeAndDelete(*ppActImage);
        *ppActImage = 0;
      }

      ppActImage++;
    } while ((intptr_t)ppActImage < (intptr_t)&gQuestLog.questlast);
}

// JMP thunk
// 1.14d mac: 000d5c11
void __stdcall QUESTLOG_FreeQuestImages_Thunk() {
    ::D2Client::UI::QuestLog::FreeQuestImages();
}

static bool QUESTLOG_HitTestCloseButton(int32_t nPanelX, int32_t nPanelY) {
    if (nPanelX >= 0xe6 && nPanelX <= 0x103 && nPanelY >= 0x187 && nPanelY <= 0x1a7) {
      return true;
    }

    return false;
}

static bool QUESTLOG_HitTestOpenButton(int32_t nPanelX, int32_t nPanelY) {
    if (nPanelX >= 0x116 && nPanelX <= 0x139 && nPanelY >= 0x188 && nPanelY <= 0x1a9) {
      return true;
    }

    return false;
}

// 1.14d mac: 000d6938
int __stdcall CloseQuestLogWeird(DWORD bAdjustMouse) {
    if (gQuestLog.bQuestLogOpen == 2) {
      gQuestLog.bQuestLogOpen = 0;
      gQuestLog.bQuestLogWindowOpen = '\0';
      gQuestLog.bQuestLogButtonDown = 0;
    }

    FreeQuestImages();
    ui::SetUIFlag(eD2UIvars::UI_QUESTSCREEN, eD2UIvarsSetType::UI_RESET, bAdjustMouse);
    return 1;
}

// 1.14d mac: 000d80ac
void __stdcall QUESTLOG_OnCloseClick(D2UIMouseMsgStrc * pMsg) {
    pMsg->bHandled = 1;
    pMsg->dwResult = 0;
    Storm::SMsgBreakHandlerChain(pMsg);
    if (gQuestLog.bQuestLogOpen == 2) {
      gQuestLog.bQuestLogOpen = 0;
      gQuestLog.bQuestLogWindowOpen = '\0';
      gQuestLog.bQuestLogButtonDown = 0;
    }

    FreeQuestImages();
    ui::SetUIFlag(eD2UIvars::UI_QUESTSCREEN, eD2UIvarsSetType::UI_RESET, 1);
    gQuestLog.bQuestLogScreenOpen = GetTickCount();
}

void __stdcall QUESTLOG_CloseAndFreeImages() {
    gQuestLog.bQuestLogWindowOpen = '\0';
    gQuestLog.bQuestLogOpen = 0;
    gQuestLog.bQuestLogButtonDown = 0;
    FreeQuestImages();
}

// 1.14d mac: 000d864b
static uint32_t QUESTLOG_GetDrawPosition(int32_t nBorderType) {
    DWORD nResolutionMode_lcl;
    BOOL bUIFlag = ui::GetUIFlag(eD2UIvars::UI_NEWSTATS);
    if (bUIFlag) {
      bUIFlag = ui::GetUIFlag(eD2UIvars::UI_STATSCREEN);
      if (!bUIFlag) {
        nResolutionMode_lcl = D2gfx::D2GFX::D2GFX_GetResolutionMode();
        if (nBorderType != 2) {
          return nResolutionMode_lcl != 2 ? 2 : 0;
        }

        return nResolutionMode_lcl != 2 ? 0x3U : 0x1U;
      }
    }

    nResolutionMode_lcl = D2gfx::D2GFX::D2GFX_GetResolutionMode();
    if (nBorderType == 2) {
      if (nResolutionMode_lcl != 2) {
        bUIFlag = ui::GetUIFlag(eD2UIvars::UI_STATSCREEN);
        if (!bUIFlag) {
          return 3;
        }
      }

      return 1;
    } else {
      return nResolutionMode_lcl != 2 ? 2 : 0;
    }
}

// 1.14d mac: 000d8287
bool __stdcall QUESTLOG_IsPointInQuestLog(int32_t nX, int32_t nY) {
    uint32_t nBorderType = Path::DRAW_GetTypeOfBorder();
    uint32_t nDrawPos = QUESTLOG_GetDrawPosition(nBorderType);
    int nLeft = gaQuestLogPanelRects[nDrawPos].nLeft + (nBorderType == 2 ? (ui::ScreenSizeX - 0x280) / 2 : 0);
    int nTop = gaQuestLogPanelRects[nDrawPos].nTop + Inv::ScreenSizeY - 0x1e0;
    int nRight = gaQuestLogPanelRects[nDrawPos].nRight + (nBorderType == 2 ? (ui::ScreenSizeX - 0x280) / 2 : 0);
    return nX > nLeft && nX < nRight && nY > nTop && nY < gaQuestLogPanelRects[nDrawPos].nBottom + Inv::ScreenSizeY - 0x1e0;
}

// 1.14d mac: 000d8201
void __stdcall QUESTLOG_OnQuestLogMouseDown(D2UIMouseMsgStrc * pMsg) {
    const int nMouseX = ::D2Client::UI::Layout::MsgX(pMsg);
    const int nMouseY = ::D2Client::UI::Layout::MsgY(pMsg);
    if (QUESTLOG_IsPointInQuestLog(nMouseX, nMouseY)) {
      gQuestLog.bQuestLogWindowOpen = '\x01';
      Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
      pMsg->bHandled = 1;
      pMsg->dwResult = 0;
      Storm::SMsgBreakHandlerChain(pMsg);
      return;
    }

    gQuestLog.bQuestLogWindowOpen = '\0';
    pMsg->bHandled = 0;
}

// 1.14d mac: 000d83f9
void __stdcall QUESTLOG_DrawQuestLogButton() {
    int nMouseY;
    D2GfxDataStrc sGfxData;
    uint32_t nDrawPos;
    nDrawPos = UNIT::Player::IsPlayerDead();
    if (nDrawPos) {
      ui::SetUIFlag(eD2UIvars::UI_QUESTLOG, eD2UIvarsSetType::UI_RESET, 0);
      if (gQuestLog.bQuestLogOpen != 1) {
        return;
      }

      gQuestLog.bQuestLogWindowOpen = '\0';
      gQuestLog.bQuestLogOpen = 0;
      return;
    }

    nDrawPos = Path::DRAW_GetTypeOfBorder();
    if (nDrawPos == 3) {
      return;
    }

    BOOL bUIFlag;
    bUIFlag = ui::GetUIFlag(eD2UIvars::UI_QUESTSCREEN);
    if (bUIFlag) {
      return;
    }

    memset(&sGfxData, 0, sizeof(sGfxData));
    sGfxData.nDirection = 0;
    sGfxData.pDC6 = gpUIStatLevelUpButtonImages;
    sGfxData.nFrameNumber = 0;
    nDrawPos = QUESTLOG_GetDrawPosition(nDrawPos);
    DC6Block* pDC6Block;
    pDC6Block = D2CMP::SRC::CelCmp::CELCMP_GetDC6BlockFromGfxData(&sGfxData);
    int32_t nImageWidth;
    nImageWidth = D2CMP::SRC::CelCmp::GetDC6Width(pDC6Block);
    uint16_t* pText;
    pText = D2Lang::StrTable::strtable::GetLocaleString(0xf58);
    int32_t nTextWidth;
    nTextWidth = D2Win::Src::D2WinFont::DRAW_text0(pText);
    int iVar2;
    iVar2 = nImageWidth / 2 - nTextWidth / 2 + 1 + gaQuestLogPanelRects[nDrawPos].nLeft;
    int nTextX;
    nTextX = gaQuestLogPanelRects[nDrawPos].nTextY - 0x1e0 + Inv::ScreenSizeY;
    uint32_t nBorderType;
    nBorderType = Path::DRAW_GetTypeOfBorder();
    if (nBorderType == 2) {
      iVar2 += (ui::ScreenSizeX - 0x280) / 2;
    }

    D2Win::Src::D2WinFont::DRAW_text(D2Lang::StrTable::strtable::GetLocaleString(0xf58), iVar2, nTextX, 0, 0);
    nTextX = gaQuestLogPanelRects[nDrawPos].nLeft;
    iVar2 = gaQuestLogPanelRects[nDrawPos].nBottom - 0x1e0 + Inv::ScreenSizeY;
    nDrawPos = Path::DRAW_GetTypeOfBorder();
    if (nDrawPos == 2) {
      nTextX += (ui::ScreenSizeX - 0x280) / 2;
    }

    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, nTextX, iVar2, -1, DRAW_SOLID, nullptr);
    sGfxData.pDC6 = gpUIStatLevelUpPanelImages;
    if (gQuestLog.bQuestLogWindowOpen != '\0') {
      bool bVar1;
      nMouseY = ::D2Client::UI::Layout::UiMouseY();
      bVar1 = QUESTLOG_IsPointInQuestLog(::D2Client::UI::Layout::UiMouseX(), nMouseY);
      sGfxData.nFrameNumber = 1;
      if (bVar1) {
        goto draw_button_frame;
      }
    }

    sGfxData.nFrameNumber = 0;
    draw_button_frame:
    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, nTextX + 3, iVar2 - 4, -1, DRAW_SOLID, nullptr);
}

// 1.14d mac: 000d8b98
void __fastcall QUESTLOG_ClearMissileFlagCb_Missile146(D2UnitStrc * pUnit) {
    if (!(pUnit && pUnit->nClassId == 0x92)) {
      return;
    }

    pUnit->eUnitFlags &= ~eD2UnitFlags::UNITFLAG_TARGETABLE;
}

// 1.14d mac: 000d8bb4
void __fastcall QUESTLOG_ClearMissileFlagCb_Missile527(D2UnitStrc * pUnit) {
    if (!(pUnit && pUnit->nClassId == 0x20f)) {
      return;
    }

    pUnit->eUnitFlags &= ~eD2UnitFlags::UNITFLAG_TARGETABLE;
}

// QuestLog.cpp - Client handler for 0x5D quest state packets, plays sounds and updates UI
// 1.14d mac: 000d8701
void __fastcall QUESTLOG_HandleQuestStatePacket(uint32_t dwUnused, D2GSPacketSrv0x5D * pPacket) {
    DWORD nSetFlagResult;
    D2BitBufferStrc* pBitBuffer;
    BOOL bQuestState;
    int32_t nQuestIndex;
    int32_t nQuestIndex1;
    int32_t nQuestIndex2;
    uint8_t byToggleFlags;
    short int nPacketValue;
    if (pPacket) {
      uint16_t* pText;
      byToggleFlags = pPacket->nAlertFlags;
      if (byToggleFlags & 1) {
        switch (pPacket->nQuestId) {
          case 0xd:
            Engine::Gfx::GFX_PrecacheMonsterAllModes(0xd3, 1);
          return;
          case 0x17:
            GAME::Game::D2CLIENT_SetExitVar3ToTrue();
          return;
          case 3:
            pText = D2Lang::StrTable::strtable::GetLocaleString(0xe7c);
          Text::TEXT_PrintGameString(pText, 0);
          return;
          case 4:
            UNIT::CUnit::CUNIT_IterateMissilesWithCallback((fnUnitIterCallback)QUESTLOG_ClearMissileFlagCb_Missile146);
          return;
          default:
            return;
          case 0xf:
            pText = D2Lang::StrTable::strtable::GetLocaleString(0xe7e);
          Text::TEXT_PrintGameString(pText, 0);
          return;
          case 10:
            GAME::Game::GAMEDATA_InitializeEclipseEnvironment();
          return;
          case 0x21:
            Sound::SOUND_PlaySound(eD2Sounds::SOUND_ITEM_WOODSHIELD, nullptr, 0, 0, 0);
          return;
        }
      }
      if (byToggleFlags & 2) {
        switch (pPacket->nQuestId) {
          case 0x17:
            {
              bQuestState = GAME::Game::CLIENT_CheckExpansion();
              if (bQuestState) {
                INV_SetItemDescHighlight();
                return;
              }

              GAME::Game::GAMEDATA_ShowEndGameCutscene();
              INV_SetItemDescFlag();
              return;
            }
          case 4:
            Sound::SOUND_PlaySound(eD2Sounds::SOUND_WEAPON_PUNCH_4, nullptr, 0, 0, 0);
          return;
          default:
            return;
          case 0x20:
            Sound::SOUND_PlaySound(eD2Sounds::SOUND_ITEM_KEY, nullptr, 0, 0, 0);
          return;
          case 0x21:
            Sound::SOUND_PlaySound(eD2Sounds::SOUND_WEAPON_KICK_2, nullptr, 0, 0, 0);
          return;
          case 8:

          case 0xf:

          case 0x12:

          case 0x16:

          case 0x23:
            Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_LEVEL_UP, nullptr, 0, 0, 0);
          return;
          case 0x24:
            GAME::Game::SetPendingExitCutsceneId(1);
          return;
        }
      }
      if (byToggleFlags == 0x10) {
        if (pPacket->nQuestId == 10) {
          Sound::SOUND_PlaySound(eD2Sounds::SOUND_NECROMANCER_NEEDKEY_1, nullptr, 0, 0, 0);
          Sound::SOUND_PlaySound(eD2Sounds::SOUND_NECROMANCER_ACT1_FIND_TREE, nullptr, 0, 0, 0);
          return;
        }
        if (pPacket->nQuestId != 0x21) {
          return;
        }

        Sound::SOUND_PlaySound(static_cast<eD2Sounds>(pPacket->nExtra), nullptr, 0, 0, 0);
        return;
      }
      if (byToggleFlags & 0x20) {
        if (pPacket->nQuestId == 0x20) {
          gQuestLog.pQuestLogData = pPacket->nExtra;
        } else {
          if (pPacket->nQuestId == 0x21) {
            UNIT::CUnit::CUNIT_IterateMissilesWithCallback((fnUnitIterCallback)QUESTLOG_ClearMissileFlagCb_Missile527);
            return;
          }

          if (npcmenu::NPCMENU_HasQuestState(eD2Quests::QUEST_DenOfEvil, eD2QuestState::QUESTSTATE_Completed)
              || npcmenu::NPCMENU_HasQuestState(eD2Quests::QUEST_DenOfEvil, eD2QuestState::QUESTSTATE_RewardAwaits)) {
            return;
          }

          gQuestLog.MonstersleftInDenOfEvil = pPacket->nExtra;
          if (gQuestLog.MonstersleftInDenOfEvil > 5 || gQuestLog.MonstersleftInDenOfEvil < 0) {
            gQuestLog.MonstersleftInDenOfEvil = 0x29a;
          }

          if (gQuestLog.MonstersleftInDenOfEvil != 5) {
            return;
          }

          if (pPacket->nQuestId == 0x17) {
            nPacketValue = pPacket->nExtra;
            if (nPacketValue < 1) {
              nQuestIndex = 1;
            } else {
              nQuestIndex = (int32_t)nPacketValue;
            }

            Source::ClientEngine::CLIENT_SetQuestGameEndTimer(nQuestIndex);
            return;
          }
        }
      }
    }

}

void __stdcall QUESTLOG_ResetNpcDialogState() {
    if (gQuestLog.bQuestLogOpen != 1) {
      return;
    }

    gQuestLog.bQuestLogOpen = 0;
}

// 1.14d mac: 000d5bf0
void __stdcall QUESTLOG_ResetQuestFilterArrays() {
    int i = 0;
    do {
      gQuestLog.anQuestStepArray1[i] = 0;
      gQuestLog.anQuestStepArray2[i] = 0;
      i++;
    } while (i < 0x29);
}

// 1.14d mac: 000d8d5d
void __stdcall QUESTLOG_PlayLevelUpCinematic() {
    if (gQuestLog.bQuestLogLevelUpCinematicPlayed != '\0') {
      return;
    }

    gQuestLog.bQuestLogLevelUpCinematicPlayed = 1;
    Engine::Gfx::GFX_PrecacheMonsterAllModes(0xd3, 1);
}

// 1.14d mac: 000d8d92
void __stdcall QUESTLOG_PlayActBossCinematic() {
    if (gQuestLog.bQuestLogBossCinematicPlayed != '\0') {
      return;
    }

    gQuestLog.bQuestLogBossCinematicPlayed = 1;
    Engine::Gfx::GFX_PrecacheMonsterAllModes(0x219, 0);
    Engine::Gfx::GFX_PrecacheMonsterAllModes(0x21a, 0);
    Engine::Gfx::GFX_PrecacheMonsterAllModes(0x21b, 0);
}

void __stdcall GameOverWtf() {
    Storm::Source::SReg::SRegSaveValue("Diablo II", "GAMEOVER", 0, 0);
    gQuestLog.bQuestLogOpen = 0;
    gQuestLog.questbackground = 0;
    gQuestLog.questtabs = 0;
    gQuestLog.questsockets = 0;
    gQuestLog.questdone = 0;
    gQuestLog.invps = 0;
    gQuestLog.questlast = 0;
    memset(gQuestLog.pQuestLogActImages, 0, sizeof(gQuestLog.pQuestLogActImages));
    gQuestLog.MonstersleftInDenOfEvil = 0;
    gQuestLog.pQuestLogData = 0;
    gQuestLog.bQuestLogScreenOpen = 0;
    int i = 0;
    do {
      gQuestLog.anQuestStepArray1[i] = 0;
      gQuestLog.anQuestStepArray2[i] = 0;
      i++;
    } while (i < 0x29);

    gQuestLog.bQuestLogIconPressed = 0;
    gQuestLog.bQuestLogOpenBtnPressed = 0;
    gQuestLog.bQuestLogWindowOpen = '\0';
    gQuestLog.bQuestLogCloseBtnPressed = 0;
    gQuestLog.bQuestLogLevelUpCinematicPlayed = 0;
    gQuestLog.bQuestLogBossCinematicPlayed = 0;
    gQuestLog.bZooSpawnArmed = 0;
    gQuestLog.bZooMonsterSpawned = 0;
    gQuestLog.bQuestLogButtonDown = 0;
    gQuestLog.nQuestLogSelectedIcon = -1;
    gQuestLog.aQuestLogSelectedQuestByAct[0] = -1;
    gQuestLog.aQuestLogSelectedQuestByAct[1] = -1;
    gQuestLog.aQuestLogSelectedQuestByAct[2] = -1;
    gQuestLog.aQuestLogSelectedQuestByAct[3] = -1;
    gQuestLog.aQuestLogSelectedQuestByAct[4] = -1;
}

// Draws quest log UI. Uses gQuestIconsPerActTable to map act to quest icon ranges, draws quest list with completion status, highlights selected quest. Main rendering loop for quest UI panel.
// 1.14d mac: 000d5cfe
void __stdcall DRAW_UI_Quest() {
    D2GfxDataStrc sGfxData;
    memset(&sGfxData, 0, sizeof(sGfxData));
    sGfxData.nDirection = 0;
    if (UNIT::Player::IsPlayerDead()) {
      if (gQuestLog.bQuestLogOpen == 2) {
        gQuestLog.bQuestLogOpen = 0;
        gQuestLog.bQuestLogWindowOpen = 0;
        gQuestLog.bQuestLogButtonDown = 0;
      }

      FreeQuestImages();
      ui::SetUIFlag(eD2UIvars::UI_QUESTSCREEN, eD2UIvarsSetType::UI_RESET, 0);
      return;
    }
    if (ui::GetUIFlag(eD2UIvars::UI_NODRAW) || INV_GetItemDescDirtyFlag()) {
      CloseQuestLogWeird(0);
      return;
    }
    if (!gQuestLog.questbackground) {
      LoadQuestimages();
    }
    if (gQuestLog.questbackground) {
      sGfxData.pDC6 = gQuestLog.questbackground;
      sGfxData.nFrameNumber = 0;
      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX, Inv::ScreenSizeY + Inv::gnPanelOffsetY - 0xe0, -1, DRAW_SOLID, nullptr);
      sGfxData.nFrameNumber = 1;
      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX + 0x100, Inv::ScreenSizeY + Inv::gnPanelOffsetY - 0xe0, -1, DRAW_SOLID, nullptr);
      sGfxData.nFrameNumber = 2;
      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX, Inv::ScreenSizeY + Inv::gnPanelOffsetY - 0x30, -1, DRAW_SOLID, nullptr);
      sGfxData.nFrameNumber = 3;
      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX + 0x100, Inv::ScreenSizeY + Inv::gnPanelOffsetY - 0x30, -1, DRAW_SOLID, nullptr);
    }

    QuestList::QUESTLIST_Draw(Inv::gnPanelOffsetX, Inv::gnPanelOffsetY);
    sGfxData.pDC6 = ui::GetBuySellBtnDC6();
    sGfxData.nFrameNumber = (gQuestLog.bQuestLogOpenBtnPressed != 0) + 10;
    D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, Inv::gnPanelOffsetX + 0x116, Inv::ScreenSizeY + Inv::gnPanelOffsetY - 0x3a, -1, DRAW_SOLID, nullptr);
    int nMouseX = ::D2Client::UI::Layout::UiMouseX() - Inv::gnPanelOffsetX;
    int nMouseY = ::D2Client::UI::Layout::UiMouseY() + Inv::gnPanelOffsetY;
    if (nMouseX >= 0x116 && nMouseX <= 0x139 && nMouseY >= 0x188 && nMouseY <= 0x1a9) {
      D2Win::Src::D2WinFont::SetAndReturnLastFont(9);
      uint16_t* pwszHelp = D2Lang::StrTable::strtable::GetLocaleString(0x1030);
      D2Win::Src::D2WinFont::TEXT_TooltipSetAttributes(pwszHelp, Inv::gnPanelOffsetX + 0x128, Inv::ScreenSizeY + Inv::gnPanelOffsetY - 0x5f, 0, 1);
    }
}

// QuestLog.cpp - Main mouse down handler for quest screen: act tabs, quest icons, buttons
// QUESTLOG_HitTestCloseButton returns a bool; only AL is tested after the call (004a3f9d).
void __stdcall QUESTLOG_OnMouseDown(D2UIMouseMsgStrc * pMsg) {
    int nX = ::D2Client::UI::Layout::MsgX(pMsg);
    int nY = ::D2Client::UI::Layout::MsgY(pMsg);
    if (INV_GetItemDescDirtyFlag() || nX > ui::ScreenSizeX / 2) {
      return;
    }

    if (D2gfx::D2GFX::D2GFX_GetResolutionMode() == 2) {
      if (nY > Inv::ScreenSizeY - 0x2f) {
        return;
      }
    } else if (nY > Inv::ScreenSizeY - 0x31) {
      return;
    }

    nX -= Inv::gnPanelOffsetX;
    nY += Inv::gnPanelOffsetY;
    if (!QuestList::QUESTLIST_OnMouseDown(nX, nY) && QUESTLOG_HitTestOpenButton(nX, nY)) {
      gQuestLog.bQuestLogOpenBtnPressed = 1;
      Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
    }

    pMsg->bHandled = 1;
    pMsg->dwResult = 0;
    Storm::SMsgBreakHandlerChain(pMsg);
}

// Redivivus: a registry quest changed (QuestView): flash the quest log button like a vanilla quest update does.
void QUESTLOG_NotifyRegistryNews() {
    if (!gQuestLog.bQuestLogOpen && ui::SetUIFlag(eD2UIvars::UI_QUESTLOG, eD2UIvarsSetType::UI_SET, 0) == 1) {
      gQuestLog.bQuestLogOpen = 1;
    }
}

void __fastcall QUESTLOG_ToggleQuestScreen(DWORD bAdjustMouse) {
    uint8_t bItemDescDirty;
    DWORD dwTickOrFlag;
    if (!gQuestLog.bQuestLogOpen) {
      uint32_t bPlayerDead;
      dwTickOrFlag = GetTickCount();
      if (dwTickOrFlag - gQuestLog.bQuestLogScreenOpen >= 0xfa) {
        bPlayerDead = UNIT::Player::IsPlayerDead();
        if (!bPlayerDead) {
          bItemDescDirty = INV_GetItemDescDirtyFlag();
          if (bItemDescDirty == '\0') {
            dwTickOrFlag = ui::SetUIFlag(eD2UIvars::UI_QUESTSCREEN, eD2UIvarsSetType::UI_SET, bAdjustMouse);
            if (dwTickOrFlag == 1) {
              LoadQuestimages();
              gQuestLog.bQuestLogOpen = 2;
              GAME::Msg::NET_D2GS_CLIENT_Send_CMD(0x40);
              return;
            }
          }
        }
      }
    } else {
      if (gQuestLog.bQuestLogOpen == 1) {
        gQuestLog.bQuestLogOpen = 0;
        bItemDescDirty = INV_GetItemDescDirtyFlag();
        if (bItemDescDirty == '\0') {
          dwTickOrFlag = ui::SetUIFlag(eD2UIvars::UI_QUESTSCREEN, eD2UIvarsSetType::UI_SET, bAdjustMouse);
          if (dwTickOrFlag == 1) {
            LoadQuestimages();
            gQuestLog.bQuestLogOpen = 2;
            GAME::Msg::NET_D2GS_CLIENT_Send_CMD(0x40);
            return;
          }
        }
      } else {
        CloseQuestLogWeird(bAdjustMouse);
        gQuestLog.bQuestLogScreenOpen = GetTickCount();
        Text::TEXT_HandleEscapeKey_Thunk();
        return;
      }
    }
}

// 1.14d mac: 000d836e
void __stdcall QUESTLOG_OnButtonMouseUp(D2UIMouseMsgStrc * pMsg) {
    uint32_t nMouseX = (uint32_t)::D2Client::UI::Layout::MsgX(pMsg);
    bool bVar1 = QUESTLOG_IsPointInQuestLog(nMouseX, (uint32_t)::D2Client::UI::Layout::MsgY(pMsg));
    if (bVar1 && gQuestLog.bQuestLogWindowOpen != '\0') {
      ui::SetUIFlag(eD2UIvars::UI_QUESTLOG, eD2UIvarsSetType::UI_RESET, 0);
      QUESTLOG_ToggleQuestScreen(0);
      gQuestLog.bQuestLogWindowOpen = '\0';
      pMsg->bHandled = 1;
      pMsg->dwResult = 0;
      Storm::SMsgBreakHandlerChain(pMsg);
      return;
    }

    gQuestLog.bQuestLogWindowOpen = '\0';
    pMsg->bHandled = 0;
}

// Checks quest availability by index. Scans gQuestIconsPerActTable to map index to quest ID, validates quest state (not just completed, reward awaits, can complete). Returns 1 if quest is available for interaction.
// 1.14d mac: 000d8c2e
BOOL __fastcall QUESTLOG_IsQuestAvailableForInteraction(int32_t nQuestIconIndex) {
    if (nQuestIconIndex < 0 || nQuestIconIndex >= 0x25 || !GetQuestAvailabilityByIndex(0, nQuestIconIndex)) {
      return 0;
    }

    const int32_t nQuestId = gaQuestIdByIndex[nQuestIconIndex];
    if (nQuestId < 0 || nQuestId == (int32_t)eD2Quests::QUEST_ActIntroduced) {
      return 0;
    }

    const eD2Quests eQuestId = static_cast<eD2Quests>(nQuestId);
    if (npcmenu::NPCMENU_HasGameQuestState(eQuestId, eD2QuestState::QUESTSTATE_JustCompleted)
        || !npcmenu::GetQuestInfo()
        || npcmenu::NPCMENU_HasQuestState(eQuestId, eD2QuestState::QUESTSTATE_RewardAwaits)
        || npcmenu::NPCMENU_HasQuestState(eQuestId, eD2QuestState::QUESTSTATE_Completed)
        || npcmenu::NPCMENU_HasQuestState(eQuestId, eD2QuestState::QUESTSTATE_CannotCompleteQuestInGame)) {
      return 0;
    }

    return 1;
}

void __stdcall QUESTLOG_OnMouseUp(D2UIMouseMsgStrc * pMsg) {
    int nPanelRelX = (uint32_t)::D2Client::UI::Layout::MsgX(pMsg) - Inv::gnPanelOffsetX;
    int nPanelRelY = (uint32_t)::D2Client::UI::Layout::MsgY(pMsg) + Inv::gnPanelOffsetY;
    if (gQuestLog.bQuestLogOpenBtnPressed != '\0' && QUESTLOG_HitTestOpenButton(nPanelRelX, nPanelRelY)) {
      QUESTLOG_ToggleQuestScreen(0);
    }

    gQuestLog.bQuestLogIconPressed = 0;
    gQuestLog.bQuestLogOpenBtnPressed = 0;
    gQuestLog.bQuestLogWindowOpen = '\0';
    gQuestLog.nQuestLogSelectedIcon = -1;
    gQuestLog.bQuestLogCloseBtnPressed = 0;
    gQuestLog.bQuestLogLevelUpCinematicPlayed = 0;
    gQuestLog.bQuestLogBossCinematicPlayed = 0;
    if (::D2Client::UI::Layout::MsgX(pMsg) > ui::ScreenSizeX / 2) {
      return;
    }

    if (D2gfx::D2GFX::D2GFX_GetResolutionMode() == 2) {
      if (HIWORD(pMsg->uLParam.nLParam) > Inv::ScreenSizeY - 0x2f) { // steer-ok: windef.h HIWORD
        return;
      }
    } else if (HIWORD(pMsg->uLParam.nLParam) > Inv::ScreenSizeY - 0x31) { // steer-ok: windef.h HIWORD
      return;
    }

    GAME::Game::GAMEDATA_ClearQueuedClicks();
    pMsg->bHandled = 1;
    pMsg->dwResult = 0;
    Storm::SMsgBreakHandlerChain(pMsg);
}

void StaticInit_gaQuestLogPanelRects() {
    gaQuestLogPanelRects[0].nTop = Inv::ScreenSizeY - 0x8c;
    gaQuestLogPanelRects[0].nBottom = Inv::ScreenSizeY - 0x69;
    gaQuestLogPanelRects[0].nTextY = Inv::ScreenSizeY - 0x8f;
    gaQuestLogPanelRects[1].nLeft = ui::ScreenSizeX / 2 + 0x28;
    gaQuestLogPanelRects[1].nRight = ui::ScreenSizeX / 2 + 0x4b;
    gaQuestLogPanelRects[1].nTop = Inv::ScreenSizeY - 0x8c;
    gaQuestLogPanelRects[1].nBottom = Inv::ScreenSizeY - 0x69;
    gaQuestLogPanelRects[1].nTextY = Inv::ScreenSizeY - 0x8f;
    gaQuestLogPanelRects[2].nTop = Inv::ScreenSizeY - 0xc3;
    gaQuestLogPanelRects[2].nBottom = Inv::ScreenSizeY - 0xa0;
    gaQuestLogPanelRects[2].nTextY = Inv::ScreenSizeY - 0xc6;
    gaQuestLogPanelRects[3].nLeft = ui::ScreenSizeX / 2 + 0x28;
    gaQuestLogPanelRects[3].nRight = ui::ScreenSizeX / 2 + 0x4b;
    gaQuestLogPanelRects[3].nTop = Inv::ScreenSizeY - 0xc3;
    gaQuestLogPanelRects[3].nBottom = Inv::ScreenSizeY - 0xa0;
    gaQuestLogPanelRects[3].nTextY = Inv::ScreenSizeY - 0xc6;
}

void StaticInit_gQuestLog() {
    SkillDesc::SKILLDESC_InitMissileBuffers(&gQuestLog);
}

#if !defined(_WIN32) && D2_OS_MAC
// 1.14d mac: 000d8bd0
void __stdcall QUESTLOG_ClearOpenState1() {
    if (gQuestLog.bQuestLogOpen == 1) {
      gQuestLog.bQuestLogOpen = 0;
    }
}
#endif


} // namespace D2Client::UI::QuestLog
