#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Game)
#error "D2Game header included by a module that may not use D2Game (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Game) && !defined(D2_LOADS_D2Game)
#error "internal D2Game header included from another module; include D2Game's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2BitBufferStrc;
struct D2ClientStrc;
struct D2GSPacketSrv0x27_TextStrc;
struct D2GSPacketSrv0x91;
struct D2InventoryStrc;
struct D2MapAIStrc;
struct D2ObjectInitFnArg;
struct D2ObjectOperateFnArg;
struct D2RoomStrc;
struct D2SeedStrc;
struct D2UnitDataPlayerInteractedNPCStrc;
struct D2UnitStrc;
struct SGAMEDATA;
enum class eD2ItemQuality : uint32_t;
enum class eD2LevelId : uint32_t;
enum class eD2QuestState : uint32_t;
enum class eD2Quests : uint32_t;
enum class eAct : uint8_t;
#ifndef RECON_FPTD_fpExecuteOnUnitFunction
#define RECON_FPTD_fpExecuteOnUnitFunction
typedef BOOL (__fastcall *fpExecuteOnUnitFunction)(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, void * pArg);
#endif

// Data types
// =============================================================================
// Global data (co-located with struct definitions)
// =============================================================================

namespace D2Game::Quests::QUESTS {


} // namespace D2Game::Quests::QUESTS

namespace D2Game::Quests::QUESTS {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Game)
// The one place the server asks a player's vanilla quest state (the bits the registry quests mirror). Every reader goes through here.
BOOL __fastcall QUEST_HasState(::SGAMEDATA * pGame, D2UnitStrc * pUnit, eD2Quests eQuest, eD2QuestState eState);
// Called server-side when any monster dies. Resolves the effective killer (falls back to the first client in SP if killer is null, or traces a minion back to its owner). Checks if the dead monster is a super-unique with a quest-relevant hcIdx or a special class ID (Diablo seal infectors 0xF2/0xF3, Baal 0x220, super-unique 0x187), then dispatches a QUEST_EVENT=8 (monster killed) to the resolved player unit via QUEST_DispatchToUnit.
void __fastcall QUEST_OnMonsterKilled(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, struct D2UnitStrc * pKiller);
void __fastcall QUEST_OnPlayerEnteredArea(::SGAMEDATA * pGame, int32_t ePreviousLevelId, int32_t eEnteredLevelId, struct D2UnitStrc * pUnit);
// NOTE: Register param types inferred (medium confidence): pClient (ECX): D2ClientStrc *, pUnitStrc (EDX): D2UnitStrc *
void __fastcall QUEST_OnNpcInteraction(struct D2ClientStrc * pClient, struct D2UnitStrc * pUnitStrc, struct D2UnitStrc * pUnit, struct D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text);
void __fastcall QUEST_OnItemPickedUp(::SGAMEDATA * pGame, struct D2UnitStrc * pPlayer, struct D2UnitStrc * pUnit);
void __fastcall QUEST_OnItemDropped(::SGAMEDATA * pGame, struct D2UnitStrc * pPlayer, struct D2UnitStrc * pUnit);
void __fastcall QUEST_RemoveQuestItemFromPlayer(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, uint32_t dwItemCode);
// Items a player can hand over: the total quantity of that item code, and taking exactly nCount of them (all or nothing).
int32_t __fastcall QUEST_CountItems(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, uint32_t dwItemCode);
BOOL __fastcall QUEST_TakeItems(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, uint32_t dwItemCode, int32_t nCount);
void __fastcall QUEST_OnNpcGossip(::SGAMEDATA * pGame, struct D2UnitStrc * pPlayer, uint32_t nNpcGUID, uint16_t nGossipIndex);
// Server-side handler that determines whether an NPC wants to initiate a quest interaction with a player unit. Validates that pUnit is a player and that the target NPC's MonStats.interact flag is set. Iterates the game's quest list for the player's current act; for each quest calls fpActiveFilter to check eligibility against the player's quest record. On first match, sends packet 0x8A (NpcWantsInteract) to the client and returns 1. Triggers fatal error if called with bad state (null quest-set, bad function pointer, null player data, null quest record).
// @sourcefile .\QUESTS\QUESTS.CPP
uint32_t __fastcall QUEST_NpcWantsInteract(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, struct D2UnitStrc * pNpcUnit);
void __fastcall Objects_InitFn15_Malus(struct D2ObjectInitFnArg * pInitArg);
void __fastcall Objects_InitFn07_CainGibbet(struct D2ObjectInitFnArg * pInitArg);
// Quest dispatcher keyed on a unit's monster/object class id. Given pGame and the triggering pUnit, looks up the unit's nClassId and routes to the matching act-quest timer/callback (e.g. Khalim's Will compelling orb 0x16f, Cain/Tower 0xbd by level, Countess 0x173, Hell's Forge 0x178, Anya/Nihlathak act-5 0x1cb-0x1cd, Ancients 0x1da-0x1dc). Walks pGame->pQuestControl->pQuestData list to find the relevant quest record before invoking its handler. No return; pure side-effecting quest progression.
void __fastcall QUESTS_DispatchObjectEvent(::SGAMEDATA * pGame, struct D2UnitStrc * pObject);
void __fastcall Objects_InitFn23_LamEsenTome(struct D2ObjectInitFnArg * pInitArg);
// NOTE: Register param types inferred (medium confidence): pGameStrc (ECX): SGAMEDATA *, pUnit (EDX): D2UnitStrc *
// Builds and sends packet 0x91 (NpcGossip) to the player's client for a given act, listing which intro NPCs the player has already spoken with. Selects the act-specific NPC list (Acts I/II/III/V), calls INTRONPC_FillInPacketWithIntroNpcIds to populate the packet, and sends it only if at least one NPC entry needs to be communicated.
// @sourcefile .\QUESTS\QUESTS.CPP
// @returns void: EAX at the epilogue is leftover from the last call, and all four call sites in IterateNpcIntroUnits (void) discard it. Found by KierTaylor on the Mac twin (Redivivus proposal #1215).
void __fastcall INTRONPC_FillInPacketWithIntroNpcIdsInAct(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, eAct nActNo);
// @sourcefile .\QUESTS\QUESTS.CPP
void __fastcall FindSpawnableLocation(struct D2RoomStrc * pRoom, POINT * pPoint, uint32_t nScanRadius, int32_t neCollisionFlags, struct D2RoomStrc * * pRoomsNear, int32_t nMaxTries, int32_t nSearchIterations);
void __fastcall QUEST_SendNpcGossipPacket(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, struct D2UnitStrc * pTarget);
BOOL __fastcall IsPortalFromDuriel(::SGAMEDATA * pGame, POINT * pPoint, eD2LevelId eLevelId, struct D2RoomStrc * * ppRoom);
void __fastcall QUEST_OnUniqueMonsterSpawned(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit);
uint32_t __fastcall QUEST_CheckSpecialLevelCondition(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, eD2LevelId eSourceLevelId, eD2LevelId eDestLevelId);
void __fastcall QUEST_DispatchPresetObjectLoad(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, struct D2MapAIStrc * pMapAI);
// Server-side quest initialization run when a player joins/enters the game. On first call (bPickedSet==0) it picks the quest set: for fresh games (nExperienceFrame==0) handles reconnect carry-over of completed quests (gbQuestReconnectMode), fires each quest's join-init handler (state-fn index 0xD), then runs the act-quest sequence filters (Den of Evil, Radament, Golden Bird, Fallen Angel, Siege/Haggorath) via fpSequenceFilter. On subsequent calls fires handler index 0xE. Always sends the client its quest UI state: 0x5E (quest availability per extended quest's bIsNotIntroduction), 0x28 (PlayerQuestInfo from the difficulty's quest record), 0x29 (quest-log prep), and 0x89 (unique events) if Den-of-Evil QuestDataBool is set. Halts via ERROR_UnrecoverableInternalError on bad handler pointers.
// @sourcefile .\QUESTS\QUESTS.CPP
void __fastcall QUEST_OnPlayerJoinGame(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, int32_t nExperienceFrame);
// Quest reward delivery: creates an item from a 4-char item code at the given level and quality, sets full durability, and attempts to place it directly into the player's inventory. If inventory is full and bMustDrop is set, finds a nearby spawnable floor tile and drops it there instead; otherwise deletes the item. Returns the created item unit, or null on failure.
// @sourcefile .\QUESTS\QUESTS.CPP
struct D2UnitStrc * __fastcall ITEM_RewardItemInInventory(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, int32_t szRewardCode, int32_t nRewardLevel, eD2ItemQuality eQuality, BOOL bMustDrop);
struct D2UnitStrc * __fastcall ITEM_RewardItemInInventoryEx(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, int32_t szRewardCode, int32_t nRewardLevel, eD2ItemQuality eQuality, BOOL bMustDrop, int32_t nForcePrefix, BOOL bOnGround);
// Returns a full 32-bit value: every return path writes all of EAX (MOV EAX,imm32 / XOR EAX,EAX / MOVZX EAX,<narrow>).
// A2Q7 server AI logic for the Jerhyn NPC, gating his movement to the palace and the Duriel reveal. Out-params *pdwParam1/*pdwParam2 tell the caller the desired idle/move outcome. Bails (idle: 1,0) unless the Arcane Sanctuary quest is in progress and Seven Tombs is appropriately staged. When conditions hold it walks Jerhyn toward the recorded target coords (WalkToCoords), and once close locates the Duriel-tomb portal object, finds free neighbouring-room coordinates and relocates Jerhyn there (SUNIT_RelocateUnit), updating the A2Q4 quest-specific data flag bytes that track his progress.
#endif // D2_MODULE_D2Game
// 12 internal functions (defined in .cpp)

} // namespace D2Game::Quests::QUESTS
