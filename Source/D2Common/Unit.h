#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Common)
#error "D2Common header included by a module that may not use D2Common (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Common) && !defined(D2_LOADS_D2Common)
#error "internal D2Common header included from another module; include D2Common's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/D2CoordStrc.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2UnitDataItemStrc.h"

// Forward declarations
struct D2AiGeneralStrc;
struct D2BitBufferStrc;
struct D2CUnitEventStrc;
struct D2ClientStrc;
struct D2LightMapStrc;
struct D2MissileStreamStrc;
struct D2MonStatsTxt;
struct D2MonsterPathParamStrc;
struct D2PartyDataStrc;
struct D2PoolManagerStrc;
struct D2RoomStrc;
struct D2SUnitEventStrc;
struct D2ShrinesTxt;
struct D2SoundListNodeStrc;
struct D2TradeRecordStrc;
struct D2UnitDataPlayerArenaStrc;
struct D2UnitDataPlayerInteractedNPCStrc;
struct D2UnitDataPlayerPetsStrc;
struct D2UnitFindArgStrc;
struct D2UnitPlayerListStrc;
struct D2UnitQuestDataListStrc;
struct D2UnitStrc;
struct D2WaypointStrc;
struct SGAMEDATA;
enum class eD2ItemFlag : int;
enum class eD2ItemQuality : uint32_t;
enum class eD2LevelId : uint32_t;
enum class eD2Skills : uint32_t;
enum class eD2UnitStat : uint32_t;
enum class eD2UnitType : uint32_t;
enum class eSkillEType : uint32_t;
enum class eInventoryPage : uint8_t;
#ifndef RECON_FPTD_UNITFINDTEST
#define RECON_FPTD_UNITFINDTEST
typedef int (__fastcall *UNITFINDTEST)(struct D2UnitStrc * pUnit, struct D2UnitFindArgStrc * pUnitFindArg);
#endif

struct D2UnitFindsStrc;

// Data types
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#ifndef D2_DEFINED_D2MonsterPathParamOrNameUnion
#define D2_DEFINED_D2MonsterPathParamOrNameUnion
union D2MonsterPathParamOrNameUnion {
    operator uint32_t() const { return *reinterpret_cast<const uint32_t*>(this); }

    /* 0x00 */ uint16_t * wszMonsterName; // client/common: super-unique name buffer (SetSuperUniqueName), freed by D2Client FreeMonster
    /* 0x00 */ struct D2MonsterPathParamStrc * pPathParam; // server: AllocAiParam block
};

#endif // D2_DEFINED_D2MonsterPathParamOrNameUnion
#ifndef D2_DEFINED_D2MonsterAiGeneralOrClientFlagsUnion
#define D2_DEFINED_D2MonsterAiGeneralOrClientFlagsUnion
union D2MonsterAiGeneralOrClientFlagsUnion {
    /* 0x00 */ struct D2AiGeneralStrc * pAiGeneral; // server: AI general state
    /* 0x00 */ uint16_t wClientFlags; // client: monster flag word (bit 0 set while interacting, name-modifier mask bits)
};

#endif // D2_DEFINED_D2MonsterAiGeneralOrClientFlagsUnion
D2_PACKED_BEGIN struct __attribute__((packed)) D2UnitDataMonsterStrc {
    /* 0x00 */ struct D2MonStatsTxt * pMonStatsTxt; // Pointer to MonStats.txt record
    /* 0x04 */ uint8_t Components[16]; // HD,TR,LG,RA,LA,RH,LH,S1..S8,+1pad. Indices 0-15
    /* 0x14 */ uint16_t nNameSeed; // Seed for random unique name generation
    /* 0x16 */ uint16_t eMonsterType; // Flags: 0x02=SUPERUNIQUE,0x08=UNIQUE,0x10=MINION,0x20=POSSESSED,0x40=GHOSTLY,0x80=MULTISHOT,0x100=MSG
    /* 0x18 */ int nDurielUnk; // Unknown field 0x18, possibly related to anim mode
    /* 0x1C */ uint8_t MonUModList[9]; // Monster unique modifier list, 9 entries
    /* 0x25 */ uint8_t pad0x25; // Padding before nBossNo
    /* 0x26 */ int16_t nBossNo; // SuperUnique boss index
    /* 0x28 */ D2MonsterAiGeneralOrClientFlagsUnion pAiGeneralOrClientFlags; // Server: struct D2AiGeneralStrc*. Client: uint16_t flag word.
    /* 0x2C */ D2MonsterPathParamOrNameUnion pPathParamOrName; // Server: struct D2MonsterPathParamStrc* (0x24, MonsterMode.cpp). Client/common: wide super-unique name buffer.
    /* 0x30 */ struct D2MonsterAiStrc * pMonsterAi; // Monster AI data
    /* 0x34 */ int nAiRelated1; // AI related field 1, ptr-like in some contexts
    /* 0x38 */ int nAiRelated2; // AI related field 2, ptr-like in some contexts
    /* 0x3C */ int32_t nOwnerGUID; // GUID of owning unit (e.g. summoner)
    /* 0x40 */ int32_t nNecroPetGUID; // GUID of necro pet (iron golem etc)
    /* 0x44 */ int unk0x44;
    /* 0x48 */ int unk0x48;
    /* 0x4C */ int unk0x4C;
    /* 0x50 */ uint8_t * pVision; // Vision/sight related pointer; CreateMonster stores the spawn room's struct D2RoomCoordListStrc* here (MONSTER_SetSpawnCoordList, 00552d70)
    /* 0x54 */ int nAiState; // Current AI state
    /* 0x58 */ eD2LevelId eLevelId; // Level where this monster was spawned
    /* 0x5C */ uint16_t nSummonerFlags; // Summoner-related flags, set/cleared in SetUnsetSummonerFlags
    /* 0x5E */ uint8_t unk0x5E;
    /* 0x5F */ uint8_t unk0x5F;
}; D2_PACKED_END

#include "Source/D2Common/D2Common.h"
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
D2_PACKED_BEGIN struct __attribute__((packed)) D2UnitDataPlayerSkillUnknown {
    /* 0x00 */ BOOL bUnknown;
    /* 0x04 */ eSkillEType eSkill;
    /* 0x08 */ eD2UnitType nUnitType;
    /* 0x0C */ uint32_t nUid;
}; D2_PACKED_END

#endif // D2_MODULE_D2Common
#pragma pack(push, 1)
struct D2UnitDataPlayerStrc {
    /* 0x000 */ char szCharName[16]; // Inline character name, max 15 chars + null
    /* 0x010 */ struct D2BitBufferStrc * pQuestRecord[3]; // struct D2BitBufferStrc* per difficulty
    /* 0x01C */ struct D2WaypointStrc * pWaypoint[3]; // struct D2WaypointStrc* per difficulty
    /* 0x028 */ uint32_t unk0x28;
    /* 0x02C */ int32_t nPortalFlags; // Portal flags from GetPortalFlagFromLevelId
    /* 0x030 */ void * pMonsterAi;
    /* 0x034 */ struct D2UnitDataPlayerArenaStrc * pArena; // struct D2UnitDataPlayerArenaStrc*
    /* 0x038 */ struct D2UnitPlayerListStrc * pPlayerList; // Linked list of player relationships (hostile, mute, squelch, party)
    /* 0x03C */ uint32_t nOwnerGUID;
    /* 0x040 */ uint32_t nNecroPet;
    /* 0x044 */ struct D2UnitDataPlayerPetsStrc * pPets; // struct D2UnitDataPlayerPetsStrc*
    /* 0x048 */ uint32_t dwUniqueId; // Unique player id
    /* 0x04C */ int32_t bCutscenePending; // Cutscene-pending flag: set to 1 before S2C 0x61 (and on Q27 game entry), cleared by C2S 0x48 via PLAYER_ClearCutsceneFlag; 0 in AllocPlayerData
    /* 0x050 */ int dwTradeState; // Trade state/action flags
    /* 0x054 */ uint32_t nAiState;
    /* 0x058 */ uint32_t nAcceptTradeTick; // Trade-accept timestamp/tick
    /* 0x05C */ struct D2TradeRecordStrc * pTradeCopyInventory; // Trade snapshot copy
    /* 0x060 */ struct D2UnitDataPlayerInteractedNPCStrc * pInteractedNPCs[3]; // struct D2UnitDataPlayerInteractedNPCStrc* per difficulty
    /* 0x06C */ int nInteractedNPCsRelated;
    /* 0x070 */ eD2Skills eRightSkillId; // Current right skill id
    /* 0x074 */ eD2Skills eLeftSkillId; // Current left skill id
    /* 0x078 */ int nRightSkillOwnerGUID; // Owner GUID for right skill
    /* 0x07C */ int nLeftSkillOwnerGUID; // Owner GUID for left skill
    /* 0x080 */ eD2Skills eSwitchRightSkillId; // Switch/right skill id
    /* 0x084 */ eD2Skills eSwitchLeftSkillId; // Switch/left skill id
    /* 0x088 */ int nSwitchRightSkillOwnerGUID; // Owner GUID for switch/right skill
    /* 0x08C */ int nSwitchLeftSkillOwnerGUID; // Owner GUID for switch/left skill
    /* 0x090 */ int nWeaponGUID; // Equipped weapon GUID
    /* 0x094 */ eD2Skills eUnknownSkill; // Secondary/aux skill slot
    /* 0x098 */ struct D2PartyDataStrc * pPartyData; // struct D2PartyDataStrc*
    /* 0x09C */ struct D2ClientStrc * pClient; // struct D2ClientStrc*
    /* 0x0A0 */ uint8_t nPosHistoryIndex; // ring index into aPosHistory (0..19); PLRMODES_ModeCallback_WalkRunBlock increments it as a byte. Was nHostileDelay (that field lives in D2UnitPlayerListStrc)
    /* 0x0A1 */ uint8_t pad_0xA1[3];
    /* 0x0A4 */ uint32_t dwPosHistoryTick; // tick of the last aPosHistory write; WalkRunBlock samples every 0x19 ticks
    /* 0x0A8 */ D2CoordStrc aPosHistory[20]; // last 20 sampled positions (ring indexed by nPosHistoryIndex); hireling/pet AI follows them, SUNIT_RelocateUnit resets them
    /* 0x148 */ int nRevealingMapRelated; // Map-reveal state; zeroed by PLAYER_CancelMapReveal
    /* 0x14C */ int nRevealingMapRelated2; // Map-reveal state 2; zeroed by PLAYER_CancelMapReveal
    /* 0x150 */ uint32_t bHasPendingInteract;
    /* 0x154 */ uint32_t eQueuedSkillId;
    /* 0x158 */ uint32_t eTargetUnitType;
    /* 0x15C */ uint32_t nTargetUnitGUID;
    /* 0x160 */ uint32_t dwHostileDelayTick;
    /* 0x164 */ uint32_t unk0x164;
    /* 0x168 */ uint32_t nGameFrame; // Game frame counter
    /* 0x16C */ struct D2QuestStoreStrc * pQuestStore; // Redivivus: the registry quests' progress (Source/D2Common/Quests), saved in the "QST2" section
};
#pragma pack(pop)

#include "Source/D2Common/D2Common.h"
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
struct D2UnitDataWarpStrc {
};

#endif // D2_MODULE_D2Common
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
union D2UnitEvent {
    operator uint32_t() const { return *reinterpret_cast<const uint32_t*>(this); }

    /* 0x00 */ struct D2CUnitEventStrc * pClientEvent;
    /* 0x00 */ struct D2SUnitEventStrc * pServerEvent;
};

#endif // D2_MODULE_D2Common
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
namespace D2Common::Unit {

// Function declarations
void __stdcall ROOM_LinkUnitToUpdateList(struct D2UnitStrc * pUnit);
void __stdcall ROOM_ClearUnitUpdateList(struct D2RoomStrc * pRoom);
// DRLGROOM_IsUnitInRoom - Checks whether a unit exists in a given room's unit list by iterating the pRoomFirstUnit chain. Returns 1 if found, 0 otherwise.
BOOL __stdcall DRLGROOM_IsUnitInRoom(struct D2RoomStrc * pRoom, struct D2UnitStrc * pUnit);
// DRLGROOM_AddUnitToRoomList - Core function that prepends a unit to a room's unit linked list. Checks collision flags, links via pRoomFirstUnit, increments allied count for players/allied monsters.
BOOL __stdcall DRLGROOM_AddUnitToRoomList(struct D2UnitStrc * pUnit, struct D2RoomStrc * pRoom, eD2UnitType nUnitType);
// DRLGROOM_AddUnitToRoom - Adds a unit to a room's unit list. Wrapper for DRLGROOM_AddUnitToRoomList with bUpdate=1. Called by DropItem, AllocDynamicPath, AllocObjectData.
void __stdcall DRLGROOM_AddUnitToRoom(struct D2UnitStrc * pUnit, struct D2RoomStrc * pRoom);
// Unlinks pUnit from its current room's unit linked-list and clears its room reference. Walks the room's unit list via pRoomNext, patches the predecessor's link when found, then calls DRLGROOM_DecreaseAlliedCount if the unit is a player or an allied monster. Also removes the unit from the room update list and clears UNITFLAG_ISLINKREFRESHMSG. Halts with an internal error if pUnit is null or if it has a pRoomNext but no room pointer.
void __stdcall RemoveUnitFromRoom(struct D2UnitStrc * pUnit);
// DRLGROOM_ClearUnitRoomLink - Clears a unit's association with its current room. For dynamic path units, clears path position. For static path units (objects/items), removes from room and nullifies room pointer.
void __stdcall DRLGROOM_ClearUnitRoomLink(struct D2UnitStrc * pUnit);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
// Sorts the room's unit linked list (pRoom->pUnitList via pRoomNext) in ascending order of target Y coordinate using an in-place bubble sort. Used to establish rendering/update draw order for units in a room tile.
void __stdcall SortUnitListByTargetY(struct D2RoomStrc * pRoom);
// DRLGROOM_RemoveUnitFromUpdateList - Removes a unit from the room's update-tracking linked list (pUnitNext_0 chain). Unlinks the unit from the singly-linked list maintained via GetUnitUpdateListFromRoom.
void __stdcall DRLGROOM_RemoveUnitFromUpdateList(struct D2UnitStrc * pUnit);
#endif // D2_MODULE_D2Common
// 1 internal function (defined in .cpp)

} // namespace D2Common::Unit