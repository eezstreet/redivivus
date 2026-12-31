#include "Source/D2Client/UI/QuestLogList.h"
#include "Source/D2Client/UI/QuestView.h"
#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/UI/QuestLog.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/UI/Text.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/UI/ui.data.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Client/D2ClientRoot.h"
#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Win/D2Win.h"
#include "Source/Fog/Fog.h"
#include "Source/globals/globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/d2_pool.h"

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif

#include <stdio.h>
#include <stdlib.h>

namespace D2Client::UI::QuestList {

#define LIST_ROWS 5
#define LIST_ROW_H 16
#define LIST_X 0x16
#define LIST_W 0x110
#define ACTIVE_HEAD_Y 0x3c
#define FINISHED_HEAD_Y 0x9c
#define STATUS_TITLE_Y 0xf8
#define STATUS_TEXT_X 0x10
#define STATUS_TEXT_Y 0x10e
#define STATUS_LINE_H 0x14
#define STATUS_LINES 5
#define TRACK_X 0x112
#define TRACK_W 0x2c
#define TRACKER_W 0xf0
#define TRACKER_LINE_H 0x10
#define TRACKER_LINES 6
#define TRACKER_Y 0x50
#define TRACKER_GAP 6          // between two tracked quests
#define MAX_TRACKED 4          // the quests pinned at once
#define TRACKER_TITLE_FONT 1   // Exocet 8, the Exocet face nearest the body text's size

enum {
    COLOR_WHITE = 0,
    COLOR_GREEN = 2,
    COLOR_GOLD = 4,
    COLOR_GRAY = 5,
};

static uint32_t gdwSelected;          // quest id, 0 for none
static uint32_t gdwTracked[MAX_TRACKED];  // the pinned quests, 0 for an empty slot; filled from the first, in the order pinned
static int32_t gnScroll[2];           // first row shown in the Active and Finished lists

// The wide text of a string.tbl id kept as decimal text in a quest definition; blank if it has none.
static const uint16_t* TextOf(const char* szKey) {
    static uint16_t wszEmpty[1] = { 0 };
    if (!szKey || !szKey[0]) {
        return wszEmpty;
    }
    uint16_t* pText = D2Lang::StrTable::strtable::GetLocaleString((uint16_t)atoi(szKey));
    return pText ? pText : wszEmpty;
}

static void WideFromAscii(uint16_t* wszOut, const char* sz, int32_t nMax) {
    int32_t n = 0;
    for (; sz[n] && n < nMax - 1; n++) {
        wszOut[n] = (uint8_t)sz[n];
    }
    wszOut[n] = 0;
}

// What the lists show: the registry's quests, and the vanilla quests that are not ported yet, read from the vanilla log
// (QuestLog.cpp). Rebuilt before each draw and click.
#define LEGACY_KEY 0x80000000u
#define MAX_ENTRIES (D2QUEST_MAX_RECORDS + 48)

struct D2ListEntryStrc {
    uint32_t dwKey;                  // the registry quest's id, or LEGACY_KEY | the vanilla quest id
    const D2QuestRecordStrc* pRec;   // null for a vanilla quest
    int32_t bFinished;
    uint16_t wTitleId;               // vanilla quests only
    uint16_t wszText[300];           // vanilla quests only: the vanilla log's text for the current step
};

static D2ListEntryStrc gaEntries[MAX_ENTRIES];
static int32_t gnEntries;

static int32_t IsFinished(const D2QuestRecordStrc* pRec) {
    return pRec->nOutcome != QOUTCOME_NONE;
}

static void Rebuild() {
    gnEntries = 0;
    const D2QuestRecordLogStrc* pLog = QuestView::QUESTVIEW_GetLog();
    for (int32_t i = 0; i < pLog->nNumRecords && gnEntries < MAX_ENTRIES; i++) {
        const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindById(pLog->aRecords[i].dwId);
        if (pDef && !pDef->bHidden) {
            D2ListEntryStrc* pEntry = &gaEntries[gnEntries++];
            pEntry->dwKey = pLog->aRecords[i].dwId;
            pEntry->pRec = &pLog->aRecords[i];
            pEntry->bFinished = IsFinished(pEntry->pRec);
        }
    }
}

static const D2ListEntryStrc* FindEntry(uint32_t dwKey) {
    for (int32_t i = 0; dwKey && i < gnEntries; i++) {
        if (gaEntries[i].dwKey == dwKey) {
            return &gaEntries[i];
        }
    }
    return nullptr;
}

// The nIndex-th entry of the active (bFinished 0) or finished (1) list.
static const D2ListEntryStrc* GetEntry(int32_t bFinished, int32_t nIndex) {
    int32_t nSeen = 0;
    for (int32_t i = 0; i < gnEntries; i++) {
        if (gaEntries[i].bFinished == bFinished && nSeen++ == nIndex) {
            return &gaEntries[i];
        }
    }
    return nullptr;
}

static int32_t CountEntries(int32_t bFinished) {
    int32_t nCount = 0;
    for (int32_t i = 0; i < gnEntries; i++) {
        nCount += gaEntries[i].bFinished == bFinished;
    }
    return nCount;
}

static const uint16_t* TitleOf(const D2ListEntryStrc* pEntry) {
    if (pEntry->pRec) {
        return TextOf(D2Common::QuestDef::QUESTDEF_FindById(pEntry->dwKey)->szTitleKey);
    }
    return D2Lang::StrTable::strtable::GetLocaleString(pEntry->wTitleId);
}

static int32_t IsTracked(uint32_t dwQuest) {
    for (int32_t i = 0; dwQuest && i < MAX_TRACKED; i++) {
        if (gdwTracked[i] == dwQuest) {
            return 1;
        }
    }
    return 0;
}

static int32_t CountTracked() {
    int32_t nCount = 0;
    while (nCount < MAX_TRACKED && gdwTracked[nCount]) {
        nCount++;
    }
    return nCount;
}

static void Untrack(uint32_t dwQuest) {
    int32_t nTo = 0;
    for (int32_t i = 0; i < MAX_TRACKED; i++) {
        if (gdwTracked[i] && gdwTracked[i] != dwQuest) {
            gdwTracked[nTo++] = gdwTracked[i];
        }
    }
    while (nTo < MAX_TRACKED) {
        gdwTracked[nTo++] = 0;
    }
}

// Pins a quest; when all the places are taken the one pinned longest ago makes room.
static void Track(uint32_t dwQuest) {
    if (!dwQuest || IsTracked(dwQuest)) {
        return;
    }
    if (CountTracked() == MAX_TRACKED) {
        Untrack(gdwTracked[0]);
    }
    gdwTracked[CountTracked()] = dwQuest;
}

void QUESTLIST_Reset() {
    gdwSelected = 0;
    memset(gdwTracked, 0, sizeof(gdwTracked));
    gnScroll[0] = 0;
    gnScroll[1] = 0;
    gnEntries = 0;
}

void QUESTLIST_OnChanged(int32_t nKind, uint32_t dwQuest) {
    Rebuild();
    // A quest that has just started is pinned.
    if (nKind == QCHANGE_STARTED && FindEntry(dwQuest) && !FindEntry(dwQuest)->bFinished) {
        Track(dwQuest);
    }
    // The tracked quests stay put, even while a resync has emptied the list for a moment; one is dropped once it is finished.
    for (int32_t i = 0; i < MAX_TRACKED; i++) {
        const D2ListEntryStrc* pTracked = FindEntry(gdwTracked[i]);
        if (pTracked && pTracked->bFinished) {
            Untrack(gdwTracked[i]);
            i--;
        }
    }
    if (!CountTracked() && GetEntry(0, 0)) {  // after a join: pin the first quest in progress
        Track(GetEntry(0, 0)->dwKey);
    }
    if (!FindEntry(gdwSelected)) {
        gdwSelected = 0;
    }
    for (int32_t i = 0; i < 2; i++) {
        const int32_t nMax = CountEntries(i) - LIST_ROWS;
        if (gnScroll[i] > nMax) {
            gnScroll[i] = nMax > 0 ? nMax : 0;
        }
    }
}

static void DrawAt(const uint16_t* wszText, int32_t nX, int32_t nY, int32_t nColor) {
    D2Win::Src::D2WinFont::DRAW_text((uint16_t*)wszText, nX, nY, nColor, 0);
}

// Word wraps wszText from line nLine on, nWidth wide. Returns the next free line.
// nRightX non-zero aligns each line to end there (nX is then ignored).
static int32_t DrawWrapped(const uint16_t* wszText, int32_t nX, int32_t nY, int32_t nLineH, int32_t nWidth, int32_t nLine, int32_t nMaxLines, int32_t nColor, int32_t nRightX) {
    if (!wszText[0]) {
        return nLine;
    }
    int32_t nLineCount;
    D2TextLineStrc* pLine = D2Win::Src::D2WinFont::D2WINFONT_WordWrapString((uint16_t*)wszText, &nLineCount, nWidth);
    while (pLine) {
        if (nLine < nMaxLines) {
            const int32_t nLeft = nRightX ? nRightX - D2Win::Src::D2WinFont::DRAW_text0(pLine->wszLine) : nX;
            DrawAt(pLine->wszLine, nLeft, nY + nLine * nLineH, nColor);
        }
        nLine++;
        D2TextLineStrc* pNext = pLine->pNext;
        D2_FREE_AT(pLine->wszLine, ".\\UI\\QuestLogList.cpp", 1);
        D2_FREE_AT(pLine, ".\\UI\\QuestLogList.cpp", 2);
        pLine = pNext;
    }
    return nLine;
}

// The line an objective shows: its text, then "3/8", or the number left. False if it is not to be shown now.
static int32_t BuildObjectiveLine(const D2QuestObjectiveStrc* pObj, int32_t nHave, uint16_t* wszOut, int32_t* pbDone) {
    if (!pObj->szTextKey || !pObj->szTextKey[0]) {
        return 0;  // no line of its own: the status text already says it
    }
    char szTail[24] = "";
    *pbDone = 0;
    if (pObj->bValue) {
        const int32_t nLeft = nHave - 1;  // the counter keeps the value plus one, 0 meaning never reported
        if (nHave <= 0 || nLeft < 1 || nLeft > pObj->nTarget) {
            return 0;
        }
        if (nLeft == 1) {  // the next string is "One monster left."
            char szNext[12];
            snprintf(szNext, sizeof(szNext), "%d", atoi(pObj->szTextKey) + 1);
            const uint16_t* wszOne = TextOf(szNext);
            int32_t n = 0;
            for (; wszOne[n] && n < 158; n++) {
                wszOut[n] = wszOne[n];
            }
            wszOut[n] = 0;
            return 1;
        }
        snprintf(szTail, sizeof(szTail), " %d", nLeft);
    } else {
        *pbDone = nHave >= pObj->nTarget;
        if (*pbDone) {
            snprintf(szTail, sizeof(szTail), " - done");
        } else if (pObj->nTarget > 1) {
            snprintf(szTail, sizeof(szTail), " %d/%d", nHave, pObj->nTarget);
        }
    }
    const uint16_t* wszText = TextOf(pObj->szTextKey);
    int32_t n = 0;
    for (; wszText[n] && n < 120; n++) {
        wszOut[n] = wszText[n];
    }
    for (int32_t k = 0; szTail[k] && n < 159; k++) {
        wszOut[n++] = (uint8_t)szTail[k];
    }
    wszOut[n] = 0;
    return 1;
}

// Status line, then the visible objectives, as a block of wrapped text.
static int32_t DrawQuestBody(const D2QuestRecordStrc* pRec, const D2QuestStateStrc* pState, int32_t nX, int32_t nY, int32_t nLineH, int32_t nWidth, int32_t nMaxLines, int32_t nRightX) {
    int32_t nLine = DrawWrapped(TextOf(pState->szStatusKey), nX, nY, nLineH, nWidth, 0, nMaxLines, COLOR_WHITE, nRightX);
    for (int32_t i = 0; i < pState->nNumObjectives && !IsFinished(pRec); i++) {
        const D2QuestObjectiveStrc* pObj = &pState->aObjectives[i];
        uint16_t wszLine[160];
        int32_t bDone;
        if (BuildObjectiveLine(pObj, i < pRec->nNumCounters ? pRec->aCounters[i] : 0, wszLine, &bDone)) {
            nLine = DrawWrapped(wszLine, nX, nY, nLineH, nWidth, nLine, nMaxLines, bDone ? COLOR_GRAY : (pObj->bSide ? COLOR_GREEN : COLOR_WHITE), nRightX);
        }
    }
    return nLine;
}

static void DrawList(int32_t nPanelX, int32_t nPanelY, int32_t bFinished, int32_t nHeadY, const char* szHead) {
    uint16_t wszBuf[64];
    const int32_t nTotal = CountEntries(bFinished);
    char szCount[48];
    snprintf(szCount, sizeof(szCount), "%s (%d)", szHead, nTotal);
    WideFromAscii(wszBuf, szCount, 64);
    DrawAt(wszBuf, nPanelX + LIST_X, nHeadY - nPanelY, COLOR_WHITE);

    for (int32_t nRow = 0; nRow < LIST_ROWS; nRow++) {
        const D2ListEntryStrc* pEntry = GetEntry(bFinished, gnScroll[bFinished] + nRow);
        if (!pEntry) {
            break;
        }
        const int32_t nColor = pEntry->dwKey == gdwSelected ? COLOR_GOLD : (bFinished ? COLOR_GRAY : COLOR_WHITE);
        DrawAt(TitleOf(pEntry), nPanelX + LIST_X + 6, nHeadY + (nRow + 1) * LIST_ROW_H - nPanelY, nColor);
    }

    if (nTotal > LIST_ROWS) {
        uint16_t wszUp[2] = { '^', 0 };
        uint16_t wszDown[2] = { 'v', 0 };
        DrawAt(wszUp, nPanelX + LIST_X + LIST_W, nHeadY + LIST_ROW_H - nPanelY, gnScroll[bFinished] > 0 ? COLOR_WHITE : COLOR_GRAY);
        DrawAt(wszDown, nPanelX + LIST_X + LIST_W, nHeadY + LIST_ROWS * LIST_ROW_H - nPanelY, gnScroll[bFinished] + LIST_ROWS < nTotal ? COLOR_WHITE : COLOR_GRAY);
    }
}

// The text under a quest's title: for a registry quest its state's status and objectives, for a vanilla quest the text
// the vanilla log shows. False if there is nothing to show.
static int32_t DrawEntryBody(const D2ListEntryStrc* pEntry, int32_t nX, int32_t nY, int32_t nLineH, int32_t nWidth, int32_t nMaxLines, int32_t nRightX) {
    if (!pEntry->pRec) {
        return DrawWrapped(pEntry->wszText, nX, nY, nLineH, nWidth, 0, nMaxLines, COLOR_WHITE, nRightX);
    }
    const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindById(pEntry->dwKey);
    const D2QuestStateStrc* pState = pDef ? D2Common::QuestDef::QUESTDEF_FindState(pDef, pEntry->pRec->dwState) : nullptr;
    if (!pState) {
        return 0;
    }
    return DrawQuestBody(pEntry->pRec, pState, nX, nY, nLineH, nWidth, nMaxLines, nRightX);
}

static void DrawStatus(int32_t nPanelX, int32_t nPanelY) {
    const D2ListEntryStrc* pEntry = FindEntry(gdwSelected);
    if (!pEntry) {
        return;
    }

    const uint16_t* wszTitle = TitleOf(pEntry);
    DrawAt(wszTitle, nPanelX + 0xa0 - D2Win::Src::D2WinFont::DRAW_text0((uint16_t*)wszTitle) / 2, STATUS_TITLE_Y - nPanelY, COLOR_GOLD);
    if (!pEntry->bFinished) {
        uint16_t wszTrack[16];
        WideFromAscii(wszTrack, IsTracked(gdwSelected) ? "Untrack" : "Track", 16);
        DrawAt(wszTrack, nPanelX + TRACK_X, STATUS_TITLE_Y - nPanelY, COLOR_GRAY);
    }
    DrawEntryBody(pEntry, nPanelX + STATUS_TEXT_X, STATUS_TEXT_Y - nPanelY, STATUS_LINE_H, 0x10e, STATUS_LINES, 0);
}

void QUESTLIST_Draw(int32_t nPanelX, int32_t nPanelY) {
    Rebuild();
    D2Win::Src::D2WinFont::SetAndReturnLastFont(8);
    DrawList(nPanelX, nPanelY, 0, ACTIVE_HEAD_Y, "Active");
    DrawList(nPanelX, nPanelY, 1, FINISHED_HEAD_Y, "Finished");
    DrawStatus(nPanelX, nPanelY);
}

void QUESTLIST_DrawTracker() {
    // The right-hand panels cover the corner the note sits in.
    if (!gdwTracked[0] || ui::GetUIFlag(eD2UIvars::UI_INVENTORY) || ui::GetUIFlag(eD2UIvars::UI_SKILLTREE) || ui::GetUIFlag(eD2UIvars::UI_NPCSHOP) || ui::GetUIFlag(eD2UIvars::UI_ESCMENU)) {
        return;
    }
    Rebuild();

    // Right aligned, pinned to the right edge of the screen, one quest under the other. A quest's name is in Exocet, the rest in the body font.
    const int32_t nRight = ::D2Client::UI::Layout::WorldW() - 0x10;  // the screen's edge, whatever the resolution
    int32_t nY = TRACKER_Y;
    for (int32_t i = 0; i < MAX_TRACKED && gdwTracked[i]; i++) {
        const D2ListEntryStrc* pEntry = FindEntry(gdwTracked[i]);
        if (!pEntry || pEntry->bFinished) {
            continue;
        }
        const uint16_t* wszTitle = TitleOf(pEntry);
        D2Win::Src::D2WinFont::SetAndReturnLastFont(TRACKER_TITLE_FONT);
        DrawAt(wszTitle, nRight - D2Win::Src::D2WinFont::DRAW_text0((uint16_t*)wszTitle), nY, COLOR_GOLD);
        D2Win::Src::D2WinFont::SetAndReturnLastFont(8);
        const int32_t nLines = DrawEntryBody(pEntry, 0, nY + TRACKER_LINE_H, TRACKER_LINE_H, TRACKER_W, TRACKER_LINES, nRight);
        nY += TRACKER_LINE_H * (1 + (nLines > 0 ? nLines : 1)) + TRACKER_GAP;
    }
}

int32_t QUESTLIST_OnMouseDown(int32_t nX, int32_t nY) {
    Rebuild();
    // The Track / Untrack button next to the title.
    if (gdwSelected && nX >= TRACK_X && nX <= TRACK_X + TRACK_W && nY >= STATUS_TITLE_Y - 12 && nY <= STATUS_TITLE_Y + 4) {
        const D2ListEntryStrc* pEntry = FindEntry(gdwSelected);
        if (pEntry && !pEntry->bFinished) {
            if (IsTracked(gdwSelected)) {
                Untrack(gdwSelected);
            } else {
                Track(gdwSelected);
            }
            Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
            return 1;
        }
    }

    for (int32_t bFinished = 0; bFinished < 2; bFinished++) {
        const int32_t nHeadY = bFinished ? FINISHED_HEAD_Y : ACTIVE_HEAD_Y;
        const int32_t nTotal = CountEntries(bFinished);
        if (nX < LIST_X || nX > LIST_X + LIST_W + 0x10 || nY <= nHeadY - 12 || nY > nHeadY + (LIST_ROWS + 1) * LIST_ROW_H) {
            continue;
        }
        if (nX >= LIST_X + LIST_W - 4 && nTotal > LIST_ROWS) {  // the arrows
            if (nY < nHeadY + 3 * LIST_ROW_H && gnScroll[bFinished] > 0) {
                gnScroll[bFinished]--;
            } else if (nY >= nHeadY + 3 * LIST_ROW_H && gnScroll[bFinished] + LIST_ROWS < nTotal) {
                gnScroll[bFinished]++;
            }
            return 1;
        }
        const int32_t nRow = (nY - nHeadY - 1) / LIST_ROW_H;  // row r is drawn with its baseline at head + (r+1)*height
        const D2ListEntryStrc* pEntry = nY > nHeadY ? GetEntry(bFinished, gnScroll[bFinished] + nRow) : nullptr;
        if (pEntry) {
            gdwSelected = pEntry->dwKey;
            Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_BUTTON_CLICK, nullptr, 0, 0, 0);
        }
        return 1;
    }
    return 0;
}

} // namespace D2Client::UI::QuestList
