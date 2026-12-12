#pragma once
// The client's copy of the registry quest log, filled by the quest sync packet (0x2D).

#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/Quests/Core/QuestTypes.h"

namespace D2Client::UI::QuestView {

// A new game: forget everything.
void QUESTVIEW_Reset();
void QUESTVIEW_Receive(const uint8_t* pPacket, int32_t nSize);
const D2QuestRecordLogStrc* QUESTVIEW_GetLog();
// Set when a quest started, advanced or finished, until the log has been looked at.
int32_t QUESTVIEW_HasNews();
void QUESTVIEW_ClearNews();

} // namespace D2Client::UI::QuestView
