#pragma once
// What NPCs say and show about the registry quests: the lines of every quest's current state, the quest mark over the NPC's
// head, and the greetings of the NPCs that open the game (Warriv, Akara).

#include "Source/D2Headers/d2_platform.h"

struct D2UnitStrc;
struct SGAMEDATA;
struct D2GSPacketSrv0x27_TextStrc;

namespace D2Game::Quests::Npc {

// Adds the NPC's lines to the dialog being built for the player.
void QUESTNPC_AddDialog(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pNpc, D2GSPacketSrv0x27_TextStrc* pText);

// Whether a registry quest has something to say to the player through this NPC (the mark over its head).
bool QUESTNPC_WantsInteract(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nNpcClass);

// The player chose a line of the NPC's dialog. The quests have already seen it; this shows the dialog again in the new state.
void QUESTNPC_OnGossip(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pNpc, int32_t nGossip);

} // namespace D2Game::Quests::Npc
