#pragma once
// The registry quest log: two lists (Active, Finished) and the status of the selected quest at the bottom, drawn inside
// the quest book (QuestLog.cpp), plus the pinned "tracked quest" note on the HUD.
// Coordinates are the book's own (the same ones QuestLog.cpp uses).

#include "Source/D2Headers/d2_platform.h"

namespace D2Client::UI::QuestList {

void QUESTLIST_Draw(int32_t nPanelX, int32_t nPanelY);
// Returns non-zero if the click was used. nX, nY are panel coordinates.
int32_t QUESTLIST_OnMouseDown(int32_t nX, int32_t nY);
// The pinned note, drawn over the world at the top right.
void QUESTLIST_DrawTracker();
// A new game was loaded: forget the pinned and selected quest.
void QUESTLIST_Reset();
// A packet changed the log. nKind is an eD2QuestChange, dwQuest the quest, or nKind -1 for a plain record update.
void QUESTLIST_OnChanged(int32_t nKind, uint32_t dwQuest);

} // namespace D2Client::UI::QuestList
