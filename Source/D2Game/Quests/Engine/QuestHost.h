#pragma once
// The game side of the registry quest system (Source/D2Common/Quests/Core): the host table the engine calls into,
// and the entry points the QUEST_On* wrappers use to feed game events to it.
// A player is named to the engine by the GUID of the player unit.

#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/Quests/Core/QuestTypes.h"

struct D2UnitStrc;
struct SGAMEDATA;

namespace D2Game::Quests::Host {

// Builds the host for a game. The returned table is valid while pGame is, and is overwritten by the next call.
const D2QuestHostStrc* QUESTHOST_Get(::SGAMEDATA* pGame);

// Tells the player's client every quest it has: it forgets its copy first. The client asks for this when it opens the log.
void QUESTHOST_SendFullSync(::SGAMEDATA* pGame, D2UnitStrc* pPlayer);

void QUESTHOST_OnMonsterKilled(::SGAMEDATA* pGame, D2UnitStrc* pKiller, D2UnitStrc* pMonster);
void QUESTHOST_OnEnterLevel(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nOldLevel, int32_t nNewLevel);
void QUESTHOST_OnItemPickup(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pItem);
void QUESTHOST_OnItemDrop(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pItem);
void QUESTHOST_OnNpcTalk(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, D2UnitStrc* pNpc);
void QUESTHOST_OnGossip(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nNpcClass, int32_t nGossip);
// Where a player is in a registry quest. Returns the eD2QuestStatus; *pdwState is the current state id (0 if none).
int32_t QUESTHOST_GetState(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szQuestKey, uint32_t* pdwState);
void QUESTHOST_OnJoin(::SGAMEDATA* pGame, D2UnitStrc* pPlayer);
// For vanilla code that knows something the events do not (the Den of Evil being cleared).
// Whether the player meets what the quest asks before it can start (the quests it follows, class, level).
int32_t QUESTHOST_CanStart(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szQuestKey);

void QUESTHOST_OnCustom(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nCode, int32_t nValue);

} // namespace D2Game::Quests::Host
