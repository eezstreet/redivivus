#pragma once
// The game side of the registry quest system (Source/D2Common/Quests/Core): the host table the engine calls into,
// and the entry points the QUEST_On* wrappers use to feed game events to it.
// A player is named to the engine by the GUID of the player unit.

#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/Quests/Core/QuestTypes.h"

struct D2UnitStrc;
struct SGAMEDATA;
enum class eD2Quests : uint32_t;
enum class eD2QuestState : uint32_t;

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
// The player used an object. nB of the event is the player class the object belongs to (the corpses of What Remains), else -1.
void QUESTHOST_OnObjectUse(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nObjectClass);
// Where a player is in a registry quest. Returns the eD2QuestStatus; *pdwState is the current state id (0 if none).
int32_t QUESTHOST_GetState(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szQuestKey, uint32_t* pdwState);
void QUESTHOST_OnJoin(::SGAMEDATA* pGame, D2UnitStrc* pPlayer);
// For vanilla code that knows something the events do not (the Den of Evil being cleared).
// Whether the player meets what the quest asks before it can start (the quests it follows, class, level).
// The state of a quest whose NPC dialog and quest marks apply to the player now (QUESTENGINE_DialogState), or null.
const D2QuestStateStrc* QUESTHOST_DialogState(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szQuestKey);
int32_t QUESTHOST_CanStart(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const char* szQuestKey);

// The vanilla quest bits of a registry quest (see D2Common::QuestBits): what the quest's state declares plus what the
// code set itself. Setting or clearing one sends the player's client the quest record again.
int32_t QUESTHOST_HasBit(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, eD2Quests eQuest, eD2QuestState eState);
// Whether the quest gate of an Npc.txt column is open for the player.
int32_t QUESTHOST_GateOpen(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, const D2QuestGateStrc* pGate);
// Startup check of the quest gates of Npc.txt and Vendors.txt: a gate that does not read or names no quest stops the game with the list of them.
void QUESTHOST_ValidateTxtGates();
void QUESTHOST_GrantRespec(::SGAMEDATA* pGame, D2UnitStrc* pUnit);
void QUESTHOST_FinishRespec(::SGAMEDATA* pGame, D2UnitStrc* pUnit);
void QUESTHOST_SetBit(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, eD2Quests eQuest, eD2QuestState eState);
void QUESTHOST_UnsetBit(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, eD2Quests eQuest, eD2QuestState eState);

void QUESTHOST_OnCustom(::SGAMEDATA* pGame, D2UnitStrc* pPlayer, int32_t nCode, int32_t nValue);

} // namespace D2Game::Quests::Host
