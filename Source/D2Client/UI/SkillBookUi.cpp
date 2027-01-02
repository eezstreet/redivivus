#include "Source/D2Client/UI/SkillBookUi.h"
#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/UI/EscMenu.h"
#include "Source/D2Client/UI/SpellSel.h"
#include "Source/D2Client/UI/Path.h"
#include "Source/D2Client/UI/Text.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Headers/d2_pool.h"
#include "Source/D2Client/Message.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Client/D2GfxDataStrc.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Common/Skills/Skills.h"
#include "Source/D2Common/Skills/SkillExperience.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/Fog/Fog.h"
#include "Source/Storm/Storm.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Headers/d2_platform.h"

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif

namespace D2Client::UI::SkillBookUi {

// Positions are in the layout of a panel of the left (320 x 432, its corner at 0, 0): the offsets the vanilla panels add are in PX / PY.
#define BOOK_ROWS 5
#define BOOK_ROW_H 0x44
#define BOOK_FIRST_Y 0x3c
#define BOOK_ICON_X 0x1c
#define BOOK_TEXT_X 0x58
#define BOOK_TEXT_R 0x110     // the right edge of the text
#define BOOK_MAX_SKILLS 64
#define BOOK_CLOSE_X 0x10a
#define BOOK_CLOSE_Y 0x10
#define BOOK_WIDTH 0x140
#define BOOK_HEIGHT 0x1b0
#define BOOK_PAGE_Y 0x196

#define PX(n) (Inv::gnPanelOffsetX + (n))
#define PY(n) ((n) - Inv::gnPanelOffsetY)

enum {
    COLOR_WHITE = 0,
    COLOR_RED = 1,
    COLOR_GOLD = 4,
    COLOR_GRAY = 5,
};

static int32_t gbOpen = 0;
static int32_t gnPage = 0;
static int32_t gaSkills[BOOK_MAX_SKILLS];
static int32_t gnSkills = 0;

static void OnMouseDown(D2UIMouseMsgStrc * pMsg);
static void OnMouseUp(D2UIMouseMsgStrc * pMsg);
static void OnEscape(D2UIMouseMsgStrc * pMsg);

static D2UIFlagInitStrc gaHandlers[3] = {
    { 0x0, 0x201, &OnMouseDown },
    { 0x0, 0x202, &OnMouseUp },
    { 0x3, 0x1b, &OnEscape }
};

int32_t IsOpen() {
    return gbOpen;
}

// The skills the player has learned, by skill id.
static void Collect() {
    gnSkills = 0;
    D2UnitStrc* pUnit = UNIT::Player::GetPlayerUnit_UI();
    if (!pUnit || !pUnit->pSkillsList) {
      return;
    }

    for (D2SkillStrc* pSkill = D2Common::Skills::GetFirstSkill(pUnit->pSkillsList); pSkill && gnSkills < BOOK_MAX_SKILLS; pSkill = D2Common::Skills::GetNext(pSkill)) {
      if (!pSkill->pRecord || pSkill->pRecord->nKind != 1 || pSkill->bItemSkill || pSkill->nOwnerGUID != -1 || pSkill->nLevel <= 0) {
        continue;
      }

      int32_t k = gnSkills - 1;
      const int32_t nId = pSkill->pRecord->skill;
      while (k >= 0 && gaSkills[k] > nId) {
        gaSkills[k + 1] = gaSkills[k];
        k--;
      }

      gaSkills[k + 1] = nId;
      gnSkills++;
    }

    const int32_t nPages = (gnSkills + BOOK_ROWS - 1) / BOOK_ROWS;
    if (gnPage >= nPages) {
      gnPage = nPages > 0 ? nPages - 1 : 0;
    }
}

// The panels that share the left of the screen give way to the book, and the book to them.
static void CloseOtherLeftPanels() {
    static const eD2UIvars aeLeft[] = { eD2UIvars::UI_STATSCREEN, eD2UIvars::UI_QUESTSCREEN, eD2UIvars::UI_PARTYSCREEN, eD2UIvars::UI_WAYPOINT, eD2UIvars::UI_MERCINV, eD2UIvars::UI_QUESTLOG };
    for (int32_t i = 0; i < (int32_t)(sizeof(aeLeft) / sizeof(aeLeft[0])); i++) {
      if (ui::GetUIFlag(aeLeft[i])) {
        ui::SetUIFlag(aeLeft[i], eD2UIvarsSetType::UI_RESET, 0);
      }
    }
}

void Close(int32_t bSetBorder) {
    if (!gbOpen) {
      return;
    }

    gbOpen = 0;
    _Message::MESSAGE_UnregisterEventHandlerBatch(D2gfx::D2GFX::GetHwnd(), gaHandlers, 3);
    if (bSetBorder) {
      // like the character screen: the world goes back, or stays to the side of the panel of the right that is still open
      Path::TypeOfUiOverlayOverWorld((ui::GetUIFlag(eD2UIvars::UI_INVENTORY) || ui::GetUIFlag(eD2UIvars::UI_SKILLTREE)) ? 1 : 0);
    }
}

void Toggle() {
    if (gbOpen) {
      Close(1);
      return;
    }

    CloseOtherLeftPanels();
    gbOpen = 1;
    _Message::MESSAGE_RegisterEventHandlerBatch(D2gfx::D2GFX::GetHwnd(), gaHandlers, 3);
    ::D2Client::UI::Layout::BindHandlers(gaHandlers, 3, ::D2Client::UI::Layout::REGION_LEFT);
    // like the character screen: the world moves to the right, to the middle of what the panel leaves (both panels: it is covered)
    Path::TypeOfUiOverlayOverWorld((ui::GetUIFlag(eD2UIvars::UI_INVENTORY) || ui::GetUIFlag(eD2UIvars::UI_SKILLTREE)) ? 3 : 2);
}

// How far the skill is to its next level.
int32_t GetExperiencePercent(D2UnitStrc * pUnit, D2SkillStrc * pSkill) {
    if (!pSkill || !pSkill->pRecord || pSkill->pRecord->nKind != 1 || pSkill->bItemSkill || pSkill->nOwnerGUID != -1 || pSkill->nLevel <= 0) {
      return -1;
    }

    const D2SkillsTxt* pTxt = pSkill->pRecord;
    const int32_t nMax = pTxt->maxlvl > 0 ? (int32_t)pTxt->maxlvl : D2Common::SkillExperience::GetMaxLevel();
    if (pSkill->nLevel >= nMax) {
      return 100;
    }

    const int32_t nFrom = (int32_t)D2Common::SkillExperience::GetExperienceForLevel(pTxt->nXpCurve, pSkill->nLevel);
    const int32_t nTo = (int32_t)D2Common::SkillExperience::GetExperienceForLevel(pTxt->nXpCurve, pSkill->nLevel + 1);
    if (nTo <= nFrom) {
      return 100;
    }

    int32_t nPercent = (int32_t)((int64_t)(pSkill->nExperience - nFrom) * 100 / (nTo - nFrom));
    return nPercent < 0 ? 0 : (nPercent > 100 ? 100 : nPercent);
}

static uint8_t Color(int32_t nR, int32_t nG, int32_t nB) {
    return D2Win::Src::D2WinPalette::D2GFX_GetColorFromCurrentPallete(nR, nG, nB);
}

static void Text(const uint16_t * wszText, int32_t nX, int32_t nY, int32_t nColor) {
    D2Win::Src::D2WinFont::DRAW_text((uint16_t*)wszText, PX(nX), PY(nY), nColor, 0);
}

static void AsciiText(const char * sz, int32_t nX, int32_t nY, int32_t nColor) {
    uint16_t wszText[64];
    int32_t n = 0;
    for (; sz[n] && n < 63; n++) {
      wszText[n] = (uint8_t)sz[n];
    }

    wszText[n] = 0;
    Text(wszText, nX, nY, nColor);
}

// The wide text wrapped to nWidth pixels, its first nMaxLines lines from nY, nLineH apart. The last line that is cut off ends in "...".
static void WrappedText(const uint16_t * wszText, int32_t nX, int32_t nY, int32_t nLineH, int32_t nWidth, int32_t nMaxLines, int32_t nColor) {
    if (!wszText || !wszText[0]) {
      return;
    }

    int32_t nLineCount = 0;
    D2TextLineStrc* pLine = D2Win::Src::D2WinFont::D2WINFONT_WordWrapString((uint16_t*)wszText, &nLineCount, nWidth);
    int32_t nLine = 0;
    while (pLine) {
      D2TextLineStrc* pNext = pLine->pNext;
      if (nLine < nMaxLines) {
        if (nLine == nMaxLines - 1 && pNext) {
          int32_t nLen = 0;
          while (pLine->wszLine[nLen]) {
            nLen++;
          }

          while (nLen > 0 && D2Win::Src::D2WinFont::DRAW_text0(pLine->wszLine) > nWidth - 12) {
            pLine->wszLine[--nLen] = 0;
          }

          if (nLen > 2) {
            pLine->wszLine[nLen] = '.';
            pLine->wszLine[nLen + 1] = '.';
            pLine->wszLine[nLen + 2] = 0;
          }
        }

        Text(pLine->wszLine, nX, nY + nLine * nLineH, nColor);
      }

      nLine++;
      D2_FREE_AT(pLine->wszLine, ".\\UI\\SkillBookUi.cpp", 1);
      D2_FREE_AT(pLine, ".\\UI\\SkillBookUi.cpp", 2);
      pLine = pNext;
    }
}

// The pointer in the layout of the panel.
static int32_t MouseX() {
    return ::D2Client::UI::Layout::UiMouseX() - Inv::gnPanelOffsetX;
}

static int32_t MouseY() {
    return ::D2Client::UI::Layout::UiMouseY() + Inv::gnPanelOffsetY;
}

void Draw() {
    Collect();
    const int32_t nEdge = Color(0x80, 0x60, 0x20);
    D2gfx::D2GFX::D2GFX_DrawSolidRectAlpha(PX(0), PY(0), PX(BOOK_WIDTH), PY(BOOK_HEIGHT), 0, 0xd8);
    D2gfx::D2GFX::D2GFX_DrawLine(PX(0), PY(0), PX(BOOK_WIDTH), PY(0), nEdge, 0xff);
    D2gfx::D2GFX::D2GFX_DrawLine(PX(0), PY(BOOK_HEIGHT), PX(BOOK_WIDTH), PY(BOOK_HEIGHT), nEdge, 0xff);
    D2gfx::D2GFX::D2GFX_DrawLine(PX(0), PY(0), PX(0), PY(BOOK_HEIGHT), nEdge, 0xff);
    D2gfx::D2GFX::D2GFX_DrawLine(PX(BOOK_WIDTH - 1), PY(0), PX(BOOK_WIDTH - 1), PY(BOOK_HEIGHT), nEdge, 0xff);

    D2Win::Src::D2WinFont::SetAndReturnLastFont(1);
    AsciiText("Skill Book", 0x1c, 0x28, COLOR_GOLD);
    D2Win::Src::D2WinFont::SetAndReturnLastFont(8);
    AsciiText("X", BOOK_CLOSE_X, BOOK_CLOSE_Y + 8, COLOR_GRAY);

    D2UnitStrc* pUnit = UNIT::Player::GetPlayerUnit_UI();
    if (!pUnit || !gnSkills) {
      WrappedText((const uint16_t*)L"No skills learned. Read a skill book to learn one.", 0x1c, 0x60, 0x10, BOOK_TEXT_R - 0x1c, 3, COLOR_GRAY);
    }

    const uint8_t nBarEmpty = Color(0x20, 0x20, 0x20);
    const uint8_t nBarFull = Color(0xc0, 0xa0, 0x30);
    int32_t nHoverSkill = -1;
    int32_t nHoverX = 0;
    int32_t nHoverY = 0;
    int32_t nHoverLevel = 0;
    const int32_t nMouseX = MouseX();
    const int32_t nMouseY = MouseY();
    for (int32_t nRow = 0; nRow < BOOK_ROWS; nRow++) {
      const int32_t nIndex = gnPage * BOOK_ROWS + nRow;
      if (nIndex >= gnSkills) {
        break;
      }

      D2SkillStrc* pSkill = D2Common::Skills::GetSkillByIdAndOwner(pUnit, (eD2Skills)gaSkills[nIndex], -1);
      D2SkillsTxt* pTxt = pSkill ? pSkill->pRecord : nullptr;
      D2SkillDescTxt* pDesc = pTxt && pTxt->skilldesc >= 0 && pTxt->skilldesc < D2Common::ITEMS::Items::sgptDataTable->nTxtSkillDescSize ? &D2Common::ITEMS::Items::sgptDataTable->pTxtSkillDesc[pTxt->skilldesc] : nullptr;
      if (!pSkill || !pDesc) {
        continue;
      }

      const int32_t nTop = BOOK_FIRST_Y + nRow * BOOK_ROW_H;
      const int32_t nIconBottom = nTop + 0x30;
      SpellSel::SPELLSEL_DrawSkillIconPlain(gaSkills[nIndex], PX(BOOK_ICON_X), PY(nIconBottom));
      if (nMouseX >= BOOK_ICON_X && nMouseX <= BOOK_ICON_X + 0x30 && nMouseY >= nTop && nMouseY <= nIconBottom) {
        nHoverSkill = gaSkills[nIndex];
        nHoverX = PX(BOOK_ICON_X);
        nHoverY = PY(nIconBottom);
        nHoverLevel = pSkill->nLevel;
      }

      char szLevel[16];
      snprintf(szLevel, sizeof(szLevel), "Lv %d", pSkill->nLevel);
      const int32_t nLevelW = 0x28;
      WrappedText(D2Lang::StrTable::strtable::GetLocaleString(pDesc->strName), BOOK_TEXT_X, nTop + 0xc, 0x10, BOOK_TEXT_R - BOOK_TEXT_X - nLevelW, 1, COLOR_GOLD);
      AsciiText(szLevel, BOOK_TEXT_R - nLevelW + 4, nTop + 0xc, COLOR_WHITE);
      WrappedText(D2Lang::StrTable::strtable::GetLocaleString(pDesc->strShort), BOOK_TEXT_X, nTop + 0x1e, 0xe, BOOK_TEXT_R - BOOK_TEXT_X, 2, COLOR_GRAY);

      // the experience bar
      const int32_t nPercent = GetExperiencePercent(pUnit, pSkill);
      const int32_t nBarY = nTop + 0x38;
      const int32_t nBarW = BOOK_TEXT_R - BOOK_TEXT_X;
      D2gfx::D2GFX::D2GFX_DrawSolidRectEx(PX(BOOK_TEXT_X), PY(nBarY), PX(BOOK_TEXT_X + nBarW), PY(nBarY + 6), nBarEmpty, DRAW_SOLID);
      if (nPercent > 0) {
        D2gfx::D2GFX::D2GFX_DrawSolidRectEx(PX(BOOK_TEXT_X), PY(nBarY), PX(BOOK_TEXT_X + nPercent * nBarW / 100), PY(nBarY + 6), nBarFull, DRAW_SOLID);
      }
    }

    // paging
    const int32_t nPages = (gnSkills + BOOK_ROWS - 1) / BOOK_ROWS;
    if (nPages > 1) {
      char szPage[32];
      snprintf(szPage, sizeof(szPage), "%d / %d", gnPage + 1, nPages);
      AsciiText("<", 0x60, BOOK_PAGE_Y, gnPage > 0 ? COLOR_WHITE : COLOR_GRAY);
      AsciiText(szPage, 0x90, BOOK_PAGE_Y, COLOR_WHITE);
      AsciiText(">", 0xd8, BOOK_PAGE_Y, gnPage + 1 < nPages ? COLOR_WHITE : COLOR_GRAY);
    }

    if (nHoverSkill >= 0) {
      short nSkillId = (short)nHoverSkill;
      SpellSel::SPELLSEL_DrawSkillTooltip(&nSkillId, 0, nHoverLevel, 0, nHoverX, nHoverY);
    }

    // another panel of the left has opened over the book
    if (ui::GetUIFlag(eD2UIvars::UI_STATSCREEN) || ui::GetUIFlag(eD2UIvars::UI_QUESTSCREEN) || ui::GetUIFlag(eD2UIvars::UI_PARTYSCREEN) || ui::GetUIFlag(eD2UIvars::UI_WAYPOINT)) {
      Close(0);
    }
}

static void Consume(D2UIMouseMsgStrc * pMsg) {
    pMsg->bHandled = 1;
    pMsg->dwResult = 0;
    Storm::SMsgBreakHandlerChain(pMsg);
}

static void OnMouseDown(D2UIMouseMsgStrc * pMsg) {
    const int32_t nX = MouseX();
    const int32_t nY = MouseY();
    if (nX < 0 || nX > BOOK_WIDTH || nY < 0 || nY > BOOK_HEIGHT) {
      return;
    }

    if (nX >= BOOK_CLOSE_X - 4 && nX <= BOOK_CLOSE_X + 0x10 && nY >= BOOK_CLOSE_Y - 4 && nY <= BOOK_CLOSE_Y + 0x14) {
      Close(1);
      Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
      Consume(pMsg);
      return;
    }

    const int32_t nPages = (gnSkills + BOOK_ROWS - 1) / BOOK_ROWS;
    if (nY >= BOOK_PAGE_Y - 0x10 && nY <= BOOK_PAGE_Y + 6) {
      if (nX >= 0x58 && nX <= 0x74 && gnPage > 0) {
        gnPage--;
        Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
      } else if (nX >= 0xd0 && nX <= 0xf0 && gnPage + 1 < nPages) {
        gnPage++;
        Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
      }
    }

    Consume(pMsg);
}

static void OnMouseUp(D2UIMouseMsgStrc * pMsg) {
    const int32_t nX = MouseX();
    const int32_t nY = MouseY();
    if (nX >= 0 && nX <= BOOK_WIDTH && nY >= 0 && nY <= BOOK_HEIGHT) {
      Consume(pMsg);
    }
}

static void OnEscape(D2UIMouseMsgStrc * pMsg) {
    Close(1);
    Consume(pMsg);
}

} // namespace D2Client::UI::SkillBookUi
