#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/UI/MiniPanel.h"
#include "Source/D2Client/ClientModeInGame.h"
#include "Source/D2Client/Core/Archive.h"
#include "Source/D2Client/Engine/Cursor.h"
#include "Source/D2Client/D2GfxDataStrc.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/UI/CmdTbl.h"
#include "Source/D2Client/UI/EscMenu.h"
#include "Source/D2Client/UI/Panel.h"
#include "Source/D2Client/UI/QuestLog.h"
#include "Source/D2Client/UI/SkillBookUi.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Client/UI/EscMenu.data.h"
#include "Source/D2Client/UI/MiniPanel.data.h"
#include "Source/D2Common/Units/Units.inline.h"

#define MINIPANEL_SKILLBOOK_BUTTON 100 // the button's id, after the vanilla ones (0 to 7)
static int gnMiniPanelButtonX[10] = {}; D2_STATIC_GUARD(gnMiniPanelButtonX, "gnMiniPanelButtonX");
static uint32_t gnMiniPanelButtonY[10] = {}; D2_STATIC_GUARD(gnMiniPanelButtonY, "gnMiniPanelButtonY");
static uint32_t gnMiniPanelButtonFrame[10] = {}; D2_STATIC_GUARD(gnMiniPanelButtonFrame, "gnMiniPanelButtonFrame");
static uint32_t gnMiniPanelButtonState[10] = {}; D2_STATIC_GUARD(gnMiniPanelButtonState, "gnMiniPanelButtonState");
static uint32_t gnMiniPanelButtonState6[10] = {}; D2_STATIC_GUARD(gnMiniPanelButtonState6, "gnMiniPanelButtonState6");
static DC6 * gpMiniPanelBackgroundDC6 = 0; D2_STATIC_GUARD(gpMiniPanelBackgroundDC6, "gpMiniPanelBackgroundDC6");
static DC6 * gpMiniPanelButtonsDC6 = 0; D2_STATIC_GUARD(gpMiniPanelButtonsDC6, "gpMiniPanelButtonsDC6");
static uint32_t gnMiniPanelRightScreen = 0; D2_STATIC_GUARD(gnMiniPanelRightScreen, "gnMiniPanelRightScreen");
static uint32_t gnMiniPanelLeftScreen = 0; D2_STATIC_GUARD(gnMiniPanelLeftScreen, "gnMiniPanelLeftScreen");
static uint32_t gnMiniPanelMouseOverButton = 0; D2_STATIC_GUARD(gnMiniPanelMouseOverButton, "gnMiniPanelMouseOverButton");
uint32_t gnMiniPanelClickedButton = 0; D2_GLOBAL_GUARD(gnMiniPanelClickedButton, "gnMiniPanelClickedButton");
static uint32_t gbMiniPanelSinglePlayer = 0; D2_STATIC_GUARD(gbMiniPanelSinglePlayer, "gbMiniPanelSinglePlayer");
static uint32_t gnMiniPanelHoverState = 0; D2_STATIC_GUARD(gnMiniPanelHoverState, "gnMiniPanelHoverState");

namespace D2Client::UI::MiniPanel {

// 1.14d mac: 000daa99 D2Client::UI::MiniPanel::SetGlobalAlwaysRun
void __stdcall SetGlobalAlwaysRun() {
    int32_t nResult = 0;
    Storm::Source::SReg::SRegLoadValue("Diablo II", "Always Run", 0, &nResult);
    GAME::Game::SetGlobalAlwaysRun(nResult);
}

void __stdcall UpdateGlobalAlwaysRun() {
    BOOL nValue = GAME::Game::GetGlobalAlwaysRun();
    Storm::Source::SReg::SRegSaveValue("Diablo II", "Always Run", 0, nValue);
}

// 1.14d mac: 000dae51
static void MINIPANEL_DrawBackground(int32_t nPanelSection) {
    int nXOffset;
    D2GfxDataStrc sGfxData;
    if (!nPanelSection) {
      return;
    }

    memset(&sGfxData, 0, sizeof(sGfxData));
    sGfxData.pDC6 = gpMiniPanelBackgroundDC6;
    switch (nPanelSection) {
      case 1:
        {
          D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, ui::ScreenSizeX / 2 - 0xcd, Inv::ScreenSizeY - 0x2f, -1, DRAW_SOLID, nullptr);
          break;
        }
      case 2:
        {
          if (gbMiniPanelSinglePlayer) {
            nXOffset = ui::ScreenSizeX / 2 - 0x4a;
          } else {
            nXOffset = ui::ScreenSizeX / 2 - 0x54;
          }

          D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, nXOffset - 3, Inv::ScreenSizeY - 0x2f, -1, DRAW_SOLID, nullptr);
          return;
        }
      case 3:
        {
          if (gbMiniPanelSinglePlayer) {
            nXOffset = ui::ScreenSizeX / 2 + 0x38;
          } else {
            nXOffset = ui::ScreenSizeX / 2 + 0x23;
          }

          D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, nXOffset - 2, Inv::ScreenSizeY - 0x2f, -1, DRAW_SOLID, nullptr);
          return;
        }
    }
}

// 1.14d mac: 000daf53
static void MINIPANEL_CalculateButtonPositions(int32_t bIsExpansion) {
    int bSinglePlayer = gbMiniPanelSinglePlayer;
    int nButtonCount = 9;
    if (bSinglePlayer) {
      nButtonCount = 8;
    }

    int nFrameAdjust = 0;
    int nStateAdjust = 0;
    if (!bIsExpansion) {
      return;
    }

    int nCenterX = ui::ScreenSizeX / 2;
    int nButtonX = nCenterX - 0x54;
    if (bSinglePlayer) {
      nButtonX = nCenterX - 0x4a;
    }

    uint32_t nButtonY = Inv::ScreenSizeY - 0x32;
    if (bIsExpansion == 1) {
      nButtonX = nCenterX - 0xca;
    } else if (bIsExpansion == 3) {
      nButtonX = nCenterX + 0x39;
      if (!bSinglePlayer) {
        nButtonX = nCenterX + 0x23;
      }
    }

    gnMiniPanelButtonFrame[0] = 0;
    gnMiniPanelButtonState6[0] = 0;
    gnMiniPanelButtonX[0] = nButtonX;
    gnMiniPanelButtonY[0] = nButtonY;
    nButtonX += 0x15;
    for (int nButton = 1; nButton < nButtonCount - 1; nButton++) {
      gnMiniPanelButtonX[nButton] = nButtonX;
      gnMiniPanelButtonY[nButton] = nButtonY;
      if (bSinglePlayer) {
        if (nButton == 3) {
          nFrameAdjust += 2;
          nStateAdjust++;
        }

        gnMiniPanelButtonFrame[nButton] = nStateAdjust + nButton;
        gnMiniPanelButtonState6[nButton] = nFrameAdjust + nButton * 2;
      } else {
        gnMiniPanelButtonFrame[nButton] = nButton;
        gnMiniPanelButtonState6[nButton] = nButton * 2;
      }

      nButtonX += 0x15;
    }

    // Redivivus: the Skill Book button goes right after the skill tree's (slot 2). Every button after it moves one place on. It is drawn with
    // the skill tree's art.
    {
      const int nLastSlot = nButtonCount - 1;
      gnMiniPanelButtonX[nLastSlot] = gnMiniPanelButtonX[nLastSlot - 1] + 0x15;
      gnMiniPanelButtonY[nLastSlot] = gnMiniPanelButtonY[nLastSlot - 1];
      for (int nSlot = nLastSlot; nSlot > 3; nSlot--) {
        gnMiniPanelButtonFrame[nSlot] = gnMiniPanelButtonFrame[nSlot - 1];
        gnMiniPanelButtonState6[nSlot] = gnMiniPanelButtonState6[nSlot - 1];
      }

      gnMiniPanelButtonFrame[3] = MINIPANEL_SKILLBOOK_BUTTON;
      gnMiniPanelButtonState6[3] = gnMiniPanelButtonState6[2];
    }
}

// 1.14d mac: 000db05c
void __stdcall MINIPANEL_DrawAllButtons(int32_t bVisible) {
    int nButtonCount = 9;
    if (!bVisible) {
      return;
    }
    if (gbMiniPanelSinglePlayer) {
      nButtonCount = 8;
    }

    for (int nButtonIndex = 0; nButtonIndex < nButtonCount; nButtonIndex++) {
      if (gnMiniPanelButtonState[nButtonIndex] == 1) {
        D2GfxDataStrc sGfxData;
        memset(&sGfxData, 0, sizeof(sGfxData));
        sGfxData.pDC6 = gpMiniPanelButtonsDC6;
        sGfxData.nFrameNumber = gnMiniPanelButtonState6[nButtonIndex] + 1;
        D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, gnMiniPanelButtonX[nButtonIndex], gnMiniPanelButtonY[nButtonIndex], -1, DRAW_SOLID, nullptr);
      } else {
        D2GfxDataStrc sGfxData;
        memset(&sGfxData, 0, sizeof(sGfxData));
        sGfxData.pDC6 = gpMiniPanelButtonsDC6;
        sGfxData.nFrameNumber = gnMiniPanelButtonState6[nButtonIndex];
        D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, gnMiniPanelButtonX[nButtonIndex], gnMiniPanelButtonY[nButtonIndex], -1, DRAW_SOLID, nullptr);
      }
    }
}

BOOL __stdcall IsLeftScreenOpen() {
    int _bIsOpen;
    bool bIsOpen;
    _bIsOpen = 0;
    BOOL bFlagSet;
    bFlagSet = ui::GetUIFlag(eD2UIvars::UI_MPTRADE);
    if (!bFlagSet) {
      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_STASH);
      if (!bFlagSet) {
        bFlagSet = ui::GetUIFlag(eD2UIvars::UI_CUBE);
        if (!bFlagSet) {
          bFlagSet = ui::GetUIFlag(eD2UIvars::UI_NPCSHOP);
          if (!bFlagSet) {
            bFlagSet = ui::GetUIFlag(eD2UIvars::UI_GUILDVAULT);
            if (!bFlagSet) {
              bFlagSet = ui::GetUIFlag(eD2UIvars::UI_0x1D);
              if (!bFlagSet) {
                bFlagSet = ui::GetUIFlag(eD2UIvars::UI_MSGLOG);
                if (!bFlagSet) {
                  bFlagSet = ui::GetUIFlag(eD2UIvars::UI_SKILLSELECT);
                  if (!bFlagSet) {
                    bFlagSet = ui::GetUIFlag(eD2UIvars::UI_QUESTSCROLL);
                    if (!bFlagSet) {
                      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_PARTYSCREEN);
                      if (!bFlagSet) {
                        bFlagSet = ui::GetUIFlag(eD2UIvars::UI_MERCINV);
                        if (!bFlagSet) {
                          bFlagSet = ui::GetUIFlag(eD2UIvars::UI_STATSCREEN);
                          if (!bFlagSet) {
                            bFlagSet = ui::GetUIFlag(eD2UIvars::UI_QUESTSCREEN);
                            if (!bFlagSet) {
                              bFlagSet = ui::GetUIFlag(eD2UIvars::UI_WAYPOINT);
                              if (!bFlagSet) {
                                bFlagSet = ui::GetUIFlag(eD2UIvars::UI_STEEGSTONE);
                                if (!bFlagSet) {
                                  goto store_and_check_merc;
                                }
                              }
                            }
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }

    _bIsOpen = 1;
    store_and_check_merc:
    if (SkillBookUi::IsOpen()) {
      _bIsOpen = 1;
    }

    gnMiniPanelLeftScreen = _bIsOpen;
    bFlagSet = ui::GetUIFlag(eD2UIvars::UI_MERCINV);
    if (bFlagSet) {
      _bIsOpen = 1;
      gnMiniPanelLeftScreen = _bIsOpen;
    }

    return _bIsOpen;
}

BOOL __stdcall IsRightScreenOpen() {
    int _bIsOpen;
    bool bIsOpen;
    _bIsOpen = 0;
    BOOL bFlagSet;
    bFlagSet = ui::GetUIFlag(eD2UIvars::UI_MPTRADE);
    if (!bFlagSet) {
      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_STASH);
      if (bFlagSet) {
        goto right_panel_open;
      }

      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_GUILDVAULT);
      if (bFlagSet) {
        goto right_panel_open;
      }

      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_CUBE);
      if (bFlagSet) {
        goto right_panel_open;
      }

      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_NPCSHOP);
      if (bFlagSet) {
        goto right_panel_open;
      }

      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_MSGLOG);
      if (bFlagSet) {
        goto right_panel_open;
      }

      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_STEEGSTONE);
      if (bFlagSet) {
        goto right_panel_open;
      }

      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_SKILLSELECT);
      if (bFlagSet) {
        goto right_panel_open;
      }
    } else {
      right_panel_open:
      _bIsOpen = 1;
      gnMiniPanelRightScreen = 1;
    }

    bFlagSet = ui::GetUIFlag(eD2UIvars::UI_BELTROWS);
    if (!bFlagSet) {
      uint32_t bBeltHover;
      bBeltHover = Panel::PANEL_GetBeltSlotHoverFlag();
      if (!bBeltHover) {
        goto check_inv_or_skilltree;
      }
    }

    int nBeltUseBlocked;
    nBeltUseBlocked = Panel::PANEL_CheckBeltUseBlocked();
    if (nBeltUseBlocked > 1) {
      _bIsOpen = 1;
      gnMiniPanelRightScreen = 1;
    }

    check_inv_or_skilltree:
    if (ui::GetUIFlag(eD2UIvars::UI_INVENTORY) || ui::GetUIFlag(eD2UIvars::UI_SKILLTREE)) {
      _bIsOpen = 1;
      gnMiniPanelRightScreen = 1;
    } else {
      gnMiniPanelRightScreen = 0;
    }
    return _bIsOpen;
}

// 1.14d mac: 000db66a
static void MINIPANEL_HandleButtonClick(int32_t nButtonId) {
    BOOL _bFlagActive;
    eD2GSGameType eGameType;
    BOOL bFlagSet;
    eD2UIvars eUI;
    switch (nButtonId) {
      case 0:
        bFlagSet = ui::GetUIFlag(eD2UIvars::UI_STATSCREEN);
      if (bFlagSet) {
        ui::SetUIFlag(eD2UIvars::UI_STATSCREEN, eD2UIvarsSetType::UI_RESET, 0);
        return;
      }

      ui::SetUIFlag(eD2UIvars::UI_STATSCREEN, eD2UIvarsSetType::UI_TOGGLE, 0);
      break;
      case 1:
        bFlagSet = ui::GetUIFlag(eD2UIvars::UI_INVENTORY);
      if (bFlagSet) {
        ui::SetUIFlag(eD2UIvars::UI_INVENTORY, eD2UIvarsSetType::UI_RESET, 0);
        return;
      }
      ui::SetUIFlag(eD2UIvars::UI_INVENTORY, eD2UIvarsSetType::UI_TOGGLE, 0);
      return;
      case 2:
        _bFlagActive = ui::GetUIFlag(eD2UIvars::UI_SKILLTREE);
      eUI = eD2UIvars::UI_SKILLTREE;
      if (_bFlagActive) {
        ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_RESET, 0);
      } else {
        ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_TOGGLE, 0);
      }
      return;
      case 3:
        eGameType = GAME::Game::CLIENT_GetD2GSGameType();
      if (eGameType != eD2GSGameType::GAMETYPE_SINGLEPLAYER) {
        _bFlagActive = ui::GetUIFlag(eD2UIvars::UI_PARTYSCREEN);
        eUI = eD2UIvars::UI_PARTYSCREEN;
        if (_bFlagActive) {
          ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_RESET, 0);
        } else {
          ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_TOGGLE, 0);
        }
        return;
      }

      break;
      case 4:
        _bFlagActive = ui::GetUIFlag(eD2UIvars::UI_AUTOMAP);
      eUI = eD2UIvars::UI_AUTOMAP;
      if (_bFlagActive) {
        ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_RESET, 0);
      } else {
        ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_TOGGLE, 0);
      }
      return;
      case 5:
        bFlagSet = ui::GetUIFlag(eD2UIvars::UI_BELTROWS);
      if (bFlagSet) {
        ui::SetUIFlag(eD2UIvars::UI_BELTROWS, eD2UIvarsSetType::UI_RESET, 0);
      }

      _bFlagActive = ui::GetUIFlag(eD2UIvars::UI_MSGLOG);
      eUI = eD2UIvars::UI_MSGLOG;
      if (_bFlagActive) {
        ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_RESET, 0);
      } else {
        ui::SetUIFlag(eUI, eD2UIvarsSetType::UI_TOGGLE, 0);
      }
      return;
      case 6:
        /* LPCSTR lpOutputString for OutputDebugStringA */ OutputDebugStringA("Panel quest log toggle\n");
      QuestLog::QUESTLOG_ToggleQuestScreen(0);
      return;
      case MINIPANEL_SKILLBOOK_BUTTON:
        SkillBookUi::Toggle();
      return;
      case 7:
        ui::UI_CloseActivePanels(0, 0);
      ui::UI_ClearCursorAnimationState();
      EscMenu::ESCMENU_ShowMenu(1, 0);
      ui::UI_SetCursorAnimationFlag();
      ui::UI_UpdateCursorAnimationTimer();
      return;
    }
}

void __stdcall INPUT_MiniPanelMouseUp(D2UIMouseMsgStrc * pMsg) {
    uint32_t bBeltHover;
    int32_t nMouseX;
    int nButtonFrame;
    int32_t nMouseY;
    D2UnitStrc* pPlayer = UNIT::Player::GetPlayerUnit_UI();
    if (!gnMiniPanelHoverState) {
      return;
    }

    gnMiniPanelHoverState = 0;
    if (!(pPlayer && pPlayer->pInventory)) {
      return;
    }

    pPlayer = D2Common::INVENTORY::Inventory::INVENTORY_GetHandItem(pPlayer->pInventory);
    if (pPlayer) {
      return;
    }

    int nCenterX = Cursor::GetItemType();
    if (nCenterX != 7) {
      Cursor::ITEM_SetItemOnHand(nullptr);
    }

    int nButtonCount = 9;
    if (gbMiniPanelSinglePlayer) {
      nButtonCount = 8;
    }
    if (!gnMiniPanelMouseOverButton) {
      uint32_t nButtonId;
      pPlayer = UNIT::Player::GetPlayerUnit_UI();
      nMouseX = (int32_t)::D2Client::UI::Layout::MsgX(pMsg);
      nMouseY = (int32_t)::D2Client::UI::Layout::MsgY(pMsg);
      nCenterX = 0;
      for (nButtonFrame = 0; nButtonFrame < nButtonCount; nButtonFrame++) {
        gnMiniPanelButtonState[nButtonFrame] = 0;
      }

      bBeltHover = Panel::PANEL_GetBeltSlotHoverFlag();
      if (bBeltHover) {
        nButtonFrame = Panel::PANEL_CheckBeltUseBlocked();
        if (nButtonFrame > 1) {
          nCenterX = -0x76;
        }
      }
      if (gnMiniPanelRightScreen) {
        nCenterX += -0x76;
      }
      if (gnMiniPanelLeftScreen) {
        nCenterX += 0x77;
      }

      if (nMouseX > ui::ScreenSizeX / 2 + nCenterX - 0x54 && nMouseX < ui::ScreenSizeX / 2 + nCenterX + 0x6e && nMouseY > Inv::ScreenSizeY - 0x45 && nMouseY < Inv::ScreenSizeY - 0x2f) {
        for (nCenterX = 0; nCenterX < nButtonCount; nCenterX++) {
          if (nMouseX > gnMiniPanelButtonX[nCenterX] && nMouseX < gnMiniPanelButtonX[nCenterX] + 0x14) {
            nButtonId = gnMiniPanelButtonFrame[nCenterX];
            if (nButtonId == 7) {
              MINIPANEL_HandleButtonClick(nButtonId);
            } else if (D2Common::Units::GetType(pPlayer) == eD2UnitType::UNIT_PLAYER && D2Common::Units::GetAnimMode(pPlayer) != eD2PlayerAnimMode::Dead) {
              MINIPANEL_HandleButtonClick(nButtonId);
            }
          }
        }

        GAME::Game::UI_ResetInputState();
        GAME::Game::GAMEDATA_ClearQueuedClicks();
        pMsg->bHandled = 1;
        pMsg->dwResult = 0;
        Storm::SMsgBreakHandlerChain(pMsg);
        return;
      }

      pMsg->bHandled = 0;
    }

    gnMiniPanelClickedButton = 0;
}

// 1.14d mac: 000db8d4
void __stdcall INPUT_MiniPanelMouseDown(D2UIMouseMsgStrc * pMsg) {
    BOOL bEscMenuOpen;
    eD2GSGameType eGameType;
    int nButtonCount;
    nButtonCount = 9;
    if (gbMiniPanelSinglePlayer) {
      nButtonCount = 8;
    }

    D2UnitStrc* pPlayer;
    pPlayer = UNIT::Player::GetPlayerUnit_UI();
    if (!pPlayer) {
      return;
    }
    if (!pPlayer->pInventory) {
      return;
    }

    pPlayer = D2Common::INVENTORY::Inventory::INVENTORY_GetHandItem(pPlayer->pInventory);
    if (pPlayer) {
      return;
    }
    if (gnMiniPanelMouseOverButton) {
      return;
    }

    pPlayer = UNIT::Player::GetPlayerUnit_UI();
    if (!pPlayer) {
      return;
    }

    int32_t nMouseY;
    nMouseY = (int32_t)::D2Client::UI::Layout::MsgY(pMsg);
    int32_t nMouseX;
    nMouseX = (int32_t)::D2Client::UI::Layout::MsgX(pMsg);
    int nOffsetX;
    nOffsetX = 0;
    uint32_t bBeltHover;
    bBeltHover = Panel::PANEL_GetBeltSlotHoverFlag();
    if (bBeltHover) {
      int nBeltUseBlocked;
      nBeltUseBlocked = Panel::PANEL_CheckBeltUseBlocked();
      if (nBeltUseBlocked > 1) {
        nOffsetX = -0x76;
      }
    }
    if (gnMiniPanelRightScreen) {
      nOffsetX += -0x76;
    }
    if (gnMiniPanelLeftScreen) {
      nOffsetX += 0x77;
    }

    int nCenterX = ui::ScreenSizeX / 2 + nOffsetX;
    if (nMouseX <= nCenterX - 0x54) {
      return;
    }
    if (nMouseX >= nCenterX + 0x6e) {
      return;
    }
    if (nMouseY <= Inv::ScreenSizeY - 0x45) {
      return;
    }
    if (nMouseY >= Inv::ScreenSizeY - 0x2f) {
      return;
    }

    int nButtonIndex = 0;
    if (nButtonCount <= 0) {
      return;
    }

    while (nMouseX <= gnMiniPanelButtonX[nButtonIndex] || nMouseX >= gnMiniPanelButtonX[nButtonIndex] + 0x14) {
      nButtonIndex++;
      if (nButtonIndex >= nButtonCount) {
        return;
      }
    }

    if (gnMiniPanelButtonFrame[nButtonIndex] != 7) {
      if (pPlayer->eUnitType != eD2UnitType::UNIT_PLAYER || pPlayer->eAnimMode.ePlayerMode == eD2PlayerAnimMode::Dead) {
        goto consume_click;
      }

      bEscMenuOpen = ui::GetUIFlag(eD2UIvars::UI_ESCMENU);
      if (bEscMenuOpen) {
        eGameType = GAME::Game::CLIENT_GetD2GSGameType();
        if (eGameType == eD2GSGameType::GAMETYPE_SINGLEPLAYER) {
          if (nButtonIndex < 4) {
            goto consume_click;
          }
        } else if (nButtonIndex < 5) {
          goto consume_click;
        }
      }
    }

    gnMiniPanelButtonState[nButtonIndex] = 1;
    consume_click:
    Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
    gnMiniPanelHoverState = 1;
    pMsg->bHandled = 1;
    pMsg->dwResult = 0;
    Storm::SMsgBreakHandlerChain(pMsg);
}

// 1.14d mac: 000dba87
void __stdcall MINIPANEL_Init() {
    int nButtonCount;
    if (GAME::Game::CLIENT_GetD2GSGameType() != eD2GSGameType::GAMETYPE_SINGLEPLAYER) {
      gpMiniPanelBackgroundDC6 = ui::ARCHIVE_LoadOverlayImageUsedInGame("Panel\\minipanel");
      gbMiniPanelSinglePlayer = 0;
    } else {
      gpMiniPanelBackgroundDC6 = ui::ARCHIVE_LoadOverlayImageUsedInGame("Panel\\minipanel_s");
      gbMiniPanelSinglePlayer = 1;
    }

    gpMiniPanelButtonsDC6 = ui::ARCHIVE_LoadOverlayImageUsedInGame("Panel\\minipanelbtn");
    nButtonCount = 9;
    if (gbMiniPanelSinglePlayer) {
      nButtonCount = 8;
    }

    for (int i = 0; i < nButtonCount; i++) {
      gnMiniPanelButtonState[i] = 0;
    }
}

// 1.14d mac: 000dbb0b
void __stdcall MINIPANEL_Shutdown() {
    BOOL bRegValue = FALSE;
    if (!gaEscMenuUIFlags[0x15].nSavedState) {
      bRegValue = TRUE;
    }

    Storm::Source::SReg::SRegSaveValue("Diablo II", "Mini Panel", 1, bRegValue);
    if (gpMiniPanelBackgroundDC6) {
      Core::Archive::DC6_FreeAndDelete(gpMiniPanelBackgroundDC6);
      gpMiniPanelBackgroundDC6 = 0;
    }
    if (!gpMiniPanelButtonsDC6) {
      return;
    }

    Core::Archive::DC6_FreeAndDelete(gpMiniPanelButtonsDC6);
    gpMiniPanelButtonsDC6 = 0;
}

// 1.14d mac: 000dbb8a
BOOL __fastcall MINIPANEL_IsMouseInArea(int32_t nMouseX, int32_t nMouseY) {
    if (nMouseX > ui::ScreenSizeX / 2 - 0x4a && nMouseX < ui::ScreenSizeX / 2 + 0x5c && nMouseY < Inv::ScreenSizeY - 0x32 && nMouseY > Inv::ScreenSizeY - 0x45) {
      return 1;
    }

    return 0;
}

// 1.14d mac: 000dbbd9
void __stdcall SetupMiniPanel() {
    int32_t nResolution;
    int bReadOk = Storm::Source::SReg::SRegLoadValue("Diablo II", "Resolution", 0, &nResolution);
    if (!bReadOk) {
      nResolution = 1;
    }

    DWORD nScreenMode_lcl = 2;
    if (!nResolution) {
      nScreenMode_lcl = 0;
    }

    ClientModeInGame::CLIENT_SetScreenResolution(nScreenMode_lcl);
}

BOOL __stdcall WAYPOINT_IsMouseInMiniPanel() {
    int nButtonCount;
    int nMouseX = ::D2Client::UI::Layout::UiMouseX();
    int nMouseY = ::D2Client::UI::Layout::UiMouseY();
    BOOL bFlagSet = ui::GetUIFlag(eD2UIvars::UI_WAYPOINT);
    if (bFlagSet) {
      int nPanelX;
      bFlagSet = ui::GetUIFlag(eD2UIvars::UI_MINIPANEL);
      if (bFlagSet) {
        if (gbMiniPanelSinglePlayer) {
          nPanelX = ui::ScreenSizeX / 2 + 0x38;
        } else {
          nPanelX = ui::ScreenSizeX / 2 + 0x23;
        }

        int nPanelY = Inv::ScreenSizeY - 0x32;
        nButtonCount = 9;
        if (gbMiniPanelSinglePlayer) {
          nButtonCount = 8;
        }
        if (nMouseX > nPanelX && nMouseX < nPanelX + nButtonCount * 0x14 && nMouseY > nPanelY - 0x1a && nMouseY < nPanelY) {
          return 1;
        }
      }
    }

    return 0;
}

static void __stdcall MINIPANEL_ShowTooltip(int32_t nX, int32_t nY, int32_t nButtonFrame) {
    int i;
    uint16_t nStringIndex;
    uint16_t wszTooltip[200];
    int bHasCommand = false;
    int nCommandId = 0x39;
    switch (nButtonFrame) {
      case 0:
        nStringIndex = 0x1049;
      bHasCommand = true;
      nCommandId = 0;
      break;
      case 1:
        bHasCommand = true;
      nStringIndex = 0x104a;
      nCommandId = 1;
      break;
      case 2:
        bHasCommand = true;
      nStringIndex = 0x104b;
      nCommandId = 0xc;
      break;
      case 3:
        bHasCommand = true;
      nStringIndex = 0x104c;
      nCommandId = 2;
      break;
      case 4:
        bHasCommand = true;
      nStringIndex = 0x104d;
      nCommandId = 7;
      break;
      case 5:
        bHasCommand = true;
      nStringIndex = 0x104e;
      nCommandId = 3;
      break;
      case 6:
        bHasCommand = true;
      nStringIndex = 0x104f;
      nCommandId = 4;
      break;
      case 7:
        nStringIndex = 0x1050;
      break;
      case MINIPANEL_SKILLBOOK_BUTTON:
        {
          static const uint16_t wszSkillBook[] = { 'S', 'k', 'i', 'l', 'l', ' ', 'B', 'o', 'o', 'k', 0 };
          D2Win::Src::D2WinFont::TEXT_TooltipSetAttributes((uint16_t*)wszSkillBook, nX - 3, nY - 0x1a, 0, 1);
          return;
        }
      default:
        return;
    }

    for (i = 0; i < 200; i++) {
      wszTooltip[i] = L'\0';
    }

    uint16_t* pLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(nStringIndex);
    D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszTooltip, pLocaleStr);
    if (bHasCommand && nCommandId != 0x39) {
      uint16_t wszKeyText[30];
      Fog::File::CONTAINER_InitializeBuffer(wszKeyText, 2, 0x1e, D2Lang::Unicode::UNISYS::STRING_ZeroOneWCHAR);
      nStringIndex = CmdTbl::CMD_GetKeyForCommand(nCommandId, 1);
      if (nStringIndex != 0xffff) {
        memset(wszKeyText, 0, 0x3c);
        pLocaleStr = CmdTbl::CMD_GetKeyNameForCommand(nCommandId, 1);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x1e, wszKeyText, D2Lang::StrTable::strtable::GetLocaleString(0x1052), pLocaleStr);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltip, wszKeyText);
      }

      nStringIndex = CmdTbl::CMD_GetKeyForCommand(nCommandId, 0);
      if (nStringIndex != 0xffff) {
        memset(wszKeyText, 0, 0x3c);
        pLocaleStr = CmdTbl::CMD_GetKeyNameForCommand(nCommandId, 0);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x1e, wszKeyText, D2Lang::StrTable::strtable::GetLocaleString(0x1052), pLocaleStr);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltip, wszKeyText);
      }
    }

    D2Win::Src::D2WinFont::TEXT_TooltipSetAttributes(wszTooltip, nX - 3, nY - 0x1a, 0, 1);
}

// 1.14d mac: 000db141
static void MINIPANEL_HandleMouseHover(int32_t nLayout) {
    int nMouseX = ::D2Client::UI::Layout::UiMouseX();
    int nMouseY = ::D2Client::UI::Layout::UiMouseY();
    int nOffsetX = 0;
    int nButtonCount = 9;
    if (gbMiniPanelSinglePlayer) {
      nButtonCount = 8;
    }
    if (!nLayout) {
      return;
    }
    if (nLayout == 1) {
      nOffsetX = -0x76;
    } else if (nLayout == 3) {
      nOffsetX = 0x77;
    }

    int nCenterX = ui::ScreenSizeX / 2 + nOffsetX;
    if (!(nMouseX > nCenterX - 0x54 && nMouseX < nCenterX + 0x6e && nMouseY > Inv::ScreenSizeY - 0x45 && nMouseY < Inv::ScreenSizeY - 0x2f)) {
      return;
    }

    for (int nButtonIndex = 0; nButtonIndex < nButtonCount; nButtonIndex++) {
      int nButtonX = gnMiniPanelButtonX[nButtonIndex];
      if (nMouseX > nButtonX && nMouseX < nButtonX + 0x14) {
        MINIPANEL_ShowTooltip(nButtonX, gnMiniPanelButtonY[nButtonIndex], gnMiniPanelButtonFrame[nButtonIndex]);
      }
    }
}

// 1.14d mac: 000dab1f
void __stdcall DRAW_UI_MiniPanel() {
    D2GfxDataStrc sGfxData;
    int nButtonX;
    BOOL bLeftOpen = IsLeftScreenOpen();
    BOOL bRightOpen = IsRightScreenOpen();
    if (::D2Client::UI::Layout::WideWorld()) {
      // The panels are at the screen's edges and the bar in the middle: the mini panel has nothing to make room for.
      // The belt's rows still open in the middle of the bar, so that stays.
      const BOOL bBeltRows = (ui::GetUIFlag(eD2UIvars::UI_BELTROWS) || Panel::PANEL_GetBeltSlotHoverFlag()) && Panel::PANEL_CheckBeltUseBlocked() > 1;
      bLeftOpen = 0;
      bRightOpen = bBeltRows;
      gnMiniPanelLeftScreen = 0;
      gnMiniPanelRightScreen = bBeltRows;
    }
    if (bLeftOpen && !bRightOpen) {
      memset(&sGfxData, 0, sizeof(sGfxData));
      sGfxData.pDC6 = gpMiniPanelBackgroundDC6;
      if (gbMiniPanelSinglePlayer) {
        nButtonX = ui::ScreenSizeX / 2 + 0x38;
      } else {
        nButtonX = ui::ScreenSizeX / 2 + 0x23;
      }

      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, nButtonX - 2, Inv::ScreenSizeY - 0x2f, -1, DRAW_SOLID, nullptr);
      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, nButtonX - 2 + 0x15, Inv::ScreenSizeY - 0x2f, -1, DRAW_SOLID, nullptr);
      MINIPANEL_CalculateButtonPositions(3);
      MINIPANEL_DrawAllButtons(1);
      MINIPANEL_HandleMouseHover(3);
      gnMiniPanelMouseOverButton = 0;
    } else if (!bLeftOpen && !bRightOpen) {
      memset(&sGfxData, 0, sizeof(sGfxData));
      sGfxData.pDC6 = gpMiniPanelBackgroundDC6;
      if (gbMiniPanelSinglePlayer) {
        nButtonX = ui::ScreenSizeX / 2 - 0x4a;
      } else {
        nButtonX = ui::ScreenSizeX / 2 - 0x54;
      }

      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, nButtonX - 3, Inv::ScreenSizeY - 0x2f, -1, DRAW_SOLID, nullptr);
      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, nButtonX - 3 + 0x15, Inv::ScreenSizeY - 0x2f, -1, DRAW_SOLID, nullptr);
      MINIPANEL_CalculateButtonPositions(2);
      MINIPANEL_DrawAllButtons(1);
      MINIPANEL_HandleMouseHover(2);
      gnMiniPanelMouseOverButton = 0;
    } else if (!bLeftOpen) {
      memset(&sGfxData, 0, sizeof(sGfxData));
      sGfxData.pDC6 = gpMiniPanelBackgroundDC6;
      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, ui::ScreenSizeX / 2 - 0xcd, Inv::ScreenSizeY - 0x2f, -1, DRAW_SOLID, nullptr);
      D2gfx::D2GFX::D2GFX_DrawImage(&sGfxData, ui::ScreenSizeX / 2 - 0xcd + 0x15, Inv::ScreenSizeY - 0x2f, -1, DRAW_SOLID, nullptr);
      MINIPANEL_CalculateButtonPositions(1);
      MINIPANEL_DrawAllButtons(1);
      MINIPANEL_HandleMouseHover(1);
      gnMiniPanelMouseOverButton = 0;
    } else {
      ::D2Client::UI::Layout::UiMouseX();
      ::D2Client::UI::Layout::UiMouseY();
      gnMiniPanelMouseOverButton = 1;
    }
}

static void * keep_0047e770 = (0 ? (MINIPANEL_DrawBackground(*(int32_t *)0), (void *)0) : (void *)0);

} // namespace D2Client::UI::MiniPanel