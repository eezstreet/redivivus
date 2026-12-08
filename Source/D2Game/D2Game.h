// Public interface of D2Game: what other modules of the tree use from it - the functions
// and globals they reference and the types they reach. Ours, not original: the original
// public headers are not in the evidence.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Game)
#error "D2Game header included by a module that may not use D2Game (original DLL import graph; see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/D2Common.h"

// Forward declarations
struct D2AiGeneralStrc;
struct D2AiParamStrc;
struct D2BitBufferStrc;
struct D2ControlStrc;
struct D2DamageStrc;
struct D2DynamicPathStrc;
struct D2EventEntryStrc;
struct D2GSPacketSrv0x27_TextStrc;
struct D2InactiveItemRecordStrc;
struct D2InactiveMonsterRecordStrc;
struct D2InactiveUnitRecordStrc;
struct D2InventoryStrc;
struct D2LinkNodeStrc;
struct D2LowQualityItemsTxt;
struct D2MapAIStrc;
struct D2MercForHire;
struct D2ModeChangeStrc;
struct D2MonsterAiCmdStrc;
struct D2MonsterAiSubStrc;
struct D2MonsterDataMinionList;
struct D2MonsterPathParamStrc;
struct D2MonsterRegionFieldSubStrc;
struct D2NPCMessageStrc;
struct D2NPCMessageTableStrc;
struct D2NodeUnkownStrc;
struct D2NpcPlayerInteractionStrc;
struct D2NpcProxyInventoryStrc;
struct D2NpcTradeItemStrc;
struct D2NpcTradeStateStrc;
struct D2ObjectModeArg;
struct D2ObjectsTxt;
struct D2ParsedTreasureClassEntriesStrc;
struct D2PathPosStrc;
struct D2PetDataStrc;
struct D2PetListStrc;
struct D2PetStrc;
struct D2QuestArgStrc;
struct D2QuestArgStrcUnion1;
struct D2QuestArgStrcUnion2;
struct D2QuestArgStrcUnion3;
struct D2QuestDataA1Q1Strc;
struct D2QuestDataA1Q2Strc;
struct D2QuestDataA1Q3Strc;
struct D2QuestDataA1Q4Strc;
struct D2QuestDataA1Q4SubStrc;
struct D2QuestDataA1Q5Strc;
struct D2QuestDataA1Q6Strc;
struct D2QuestDataA2Q0Strc;
struct D2QuestDataA2Q1Strc;
struct D2QuestDataA2Q2Strc;
struct D2QuestDataA2Q3Strc;
struct D2QuestDataA2Q4Strc;
struct D2QuestDataA2Q5Strc;
struct D2QuestDataA2Q6Strc;
struct D2QuestDataA2Q7Strc;
struct D2QuestDataA2Q8Strc;
struct D2QuestDataA3Q0Strc;
struct D2QuestDataA3Q1Strc;
struct D2QuestDataA3Q2Strc;
struct D2QuestDataA3Q3Strc;
struct D2QuestDataA3Q4Strc;
struct D2QuestDataA3Q5Strc;
struct D2QuestDataA3Q6Strc;
struct D2QuestDataA3Q7Strc;
struct D2QuestDataA4Q1Strc;
struct D2QuestDataA4Q2Strc;
struct D2QuestDataA4Q3Strc;
struct D2QuestDataA5Q1Strc;
struct D2QuestDataA5Q2Strc;
struct D2QuestDataA5Q3Strc;
struct D2QuestDataA5Q4Strc;
struct D2QuestDataA5Q5Strc;
struct D2QuestDataA5Q6Strc;
struct D2QuestDataCallbacksStrc;
struct D2QuestDataStrc;
struct D2QuestGUIDStrc;
union D2QuestSpecificDataUnion;
struct D2RareAffixTxt;
struct D2RoomCoordListStrc;
struct D2RoomStrc;
struct D2SUnitMsg23Strc;
struct D2SUnitMsg99Strc;
struct D2SUnitMsg9AStrc;
struct D2SUnitMsg9EStrc;
struct D2SUnitMsgA1Strc;
struct D2SUnitMsgA3Strc;
struct D2SUnitMsgA4Strc;
struct D2SUnitMsgA5Strc;
struct D2SUnitMsgABStrc;
union D2SUnitMsgArgsUnion;
struct D2SUnitProxyStrc_Line0x85;
struct D2SkillsTxt;
struct D2StatListExStrc;
struct D2TimerListStrc;
struct D2TimerStrc;
struct D2TradeItemUidPairStrc;
struct D2UnitStrc;
struct SGAMEDATA;
union uD2QuestArgStrcUnion;

#ifndef RECON_FPTD_Draw
#define RECON_FPTD_Draw
typedef BOOL (__fastcall *Draw)(struct D2ControlStrc * pControl);
#endif
#ifndef RECON_FPTD_fpBaalWaveFunction
#define RECON_FPTD_fpBaalWaveFunction
typedef BOOL (__fastcall *fpBaalWaveFunction)(::SGAMEDATA * pGame, struct D2UnitStrc * pAttacker, struct D2UnitStrc * pTarget, int nSkillLvl, uint32_t nCallbackArg);
#endif
#ifndef RECON_FPTD_fpExecuteOnUnitFunction
#define RECON_FPTD_fpExecuteOnUnitFunction
typedef BOOL (__fastcall *fpExecuteOnUnitFunction)(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, void * pArg);
#endif
#ifndef RECON_FPTD_fpUnitTest
#define RECON_FPTD_fpUnitTest
typedef int (__fastcall *fpUnitTest)(struct D2UnitStrc *, struct D2UnitStrc *);
#endif

// Data types
#include "Source/D2Game/Monster/Ai/AI.h"
#include "Source/D2Common/Drlg/Preset.h"
#include "Source/D2Game/Monster/Ai/AI.h"
#include "Source/D2Common/DataTbls/ArenaTbls.h"
#include "Source/D2Game/Monster/Ai/Baal.h"
#ifndef D2_DEFINED_D2BNetSystemInfoStrc
#define D2_DEFINED_D2BNetSystemInfoStrc
D2_PACKED_BEGIN struct __attribute__((packed)) D2BNetSystemInfoStrc {
    /* 0x000 */ uint32_t adwHeader[10]; // copied to FF01 pkt+0x01..+0x25
    /* 0x028 */ char szCompilationData[128]; // SStrCopy 0x80 -> pkt+0x29
    /* 0x0A8 */ uint32_t dw0xA8; // -> pkt+0xa9
    /* 0x0AC */ uint32_t dw0xAC; // -> pkt+0x10b; +0xb0 -> pkt+0xad
    /* 0x0B0 */ uint32_t dw0xB0; // -> pkt+0x10f
    /* 0x0B4 */ uint32_t dw0xB4; // -> pkt+0xb1
    /* 0x0B8 */ uint32_t dw0xB8;
    /* 0x0BC */ uint32_t dw0xBC;
    /* 0x0C0 */ uint32_t dw0xC0; // -> pkt+0xb9
    /* 0x0C4 */ uint32_t dw0xC4; // -> pkt+0xe5
    /* 0x0C8 */ uint32_t dw0xC8; // -> pkt+0xe9
    /* 0x0CC */ uint32_t dw0xCC; // -> pkt+0xed
    /* 0x0D0 */ uint32_t dw0xD0; // -> pkt+0xf1
    /* 0x0D4 */ uint16_t w0xD4; // -> pkt+0xf5
    /* 0x0D6 */ uint32_t adw0xD6[5]; // unaligned; -> pkt+0xf7..+0x107
    /* 0x0EA */ uint16_t w0xEA; // not read here
    /* 0x0EC */ uint32_t dw0xEC; // -> pkt+0xbd
    /* 0x0F0 */ int32_t aSomeInts[8]; // MOVSD.REP 8 -> pkt+0xc1
    /* 0x110 */ uint32_t dw0x110; // -> pkt+0xe1
}; D2_PACKED_END
#endif // D2_DEFINED_D2BNetSystemInfoStrc
#include "Source/D2Common/D2CharStatsTxt.h"
#include "Source/D2Game/Player/PlayerMsg.h"
#include "Source/D2Common/D2CoordStrc.h"
#include "Source/D2Game/D2CreateMonsterUnitStrc.h"
#include "Source/D2Game/D2DamageStrc.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Game/Game/Event.h"
#include "Source/D2Game/Game/Event.h"
#include "Source/D2Common/D2GambleTxt.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Game/Game/CCmd.h"
#include "Source/D2Game/Game/CCmd.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Player/PlayerMsg.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/SCmd.h"
#ifndef D2_DEFINED_D2GSPacketSrv0x5D
#define D2_DEFINED_D2GSPacketSrv0x5D
struct D2GSPacketSrv0x5D {
    /* 0x00 */ uint8_t nPacketId; // 0x5D
    /* 0x01 */ uint8_t nQuestId;
    /* 0x02 */ uint8_t nAlertFlags;
    /* 0x03 */ uint8_t nFilterStatus;
    /* 0x04 */ int16_t nExtra;
};
#endif // D2_DEFINED_D2GSPacketSrv0x5D
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/SCmd.h"
#ifndef D2_DEFINED_D2InactiveItemRecordStrc
#define D2_DEFINED_D2InactiveItemRecordStrc
D2_PACKED_BEGIN struct __attribute__((packed)) D2InactiveItemRecordStrc {
    /* 0x00 */ struct D2InactiveItemRecordStrc * pNext;
    /* 0x04 */ int nDespawnTimer;
    /* 0x08 */ int nPlayerGUID;
    /* 0x0C */ short nItemDataSize;
    /* 0x0E */ uint8_t itemData[1];
}; D2_PACKED_END
#endif // D2_DEFINED_D2InactiveItemRecordStrc
#ifndef D2_DEFINED_D2InactiveMonsterRecordStrc
#define D2_DEFINED_D2InactiveMonsterRecordStrc
struct D2InactiveMonsterRecordStrc {
    /* 0x00 */ int nPosX;
    /* 0x04 */ int nPosY;
    /* 0x08 */ int nClassId;
    /* 0x0C */ int nUnitGUID;
    /* 0x10 */ int eUnitFlags;
    /* 0x14 */ int eUnitFlagsEx;
    /* 0x18 */ uint32_t nTypeFlags;
    /* 0x1C */ int nOwnerId; // owner monster id, -1 if none
    /* 0x20 */ struct D2MonsterDataMinionList * pMinionList;
    /* 0x24 */ struct D2MapAIStrc * pMapAi;
    /* 0x28 */ int nAiCmdType;
    /* 0x2C */ int eLevelId;
    /* 0x30 */ uint16_t nNameSeed;
    /* 0x32 */ uint8_t nMonUMods[9];
    /* 0x3B */ uint8_t field_0x3b;
    /* 0x3C */ short nBossNo;
    /* 0x3E */ uint8_t field_0x3e;
    /* 0x3F */ uint8_t field_0x3f;
    /* 0x40 */ int nExperience;
    /* 0x44 */ int nMaxHp;
    /* 0x48 */ int nHitpoints;
    /* 0x4C */ int nAiArgument;
    /* 0x50 */ int nAiArgument2;
    /* 0x54 */ int nGameFrame;
    /* 0x58 */ struct D2InactiveMonsterRecordStrc * pNext;
};
#endif // D2_DEFINED_D2InactiveMonsterRecordStrc
#ifndef D2_DEFINED_D2InactiveUnitListStrc
#define D2_DEFINED_D2InactiveUnitListStrc
struct D2InactiveUnitListStrc {
    /* 0x00 */ int nX;
    /* 0x04 */ int nY;
    /* 0x08 */ struct D2InactiveItemRecordStrc * pInactiveItems;
    /* 0x0C */ struct D2InactiveMonsterRecordStrc * pInactiveMonsters;
    /* 0x10 */ struct D2InactiveUnitRecordStrc * pInactiveUnits;
    /* 0x14 */ struct D2InactiveUnitListStrc * pNext;
};
#endif // D2_DEFINED_D2InactiveUnitListStrc
#include "Source/D2Game/Items/Items/Drop.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Game/Game/Task.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Common/Drlg/Preset.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Common/D2MissileDamageDataStrc.h"
#include "Source/D2Game/Monster/Ai/AI.h"
#include "Source/D2Game/Monster/MonsterMode.h"
#include "Source/D2Game/Monster/Ai/AI.h"
#include "Source/D2Game/Monster/Ai/AI.h"
#include "Source/D2Game/Monster/Monsters.h"
#include "Source/D2Game/Monster/MonsterAI.h"
#include "Source/D2Game/Skills/SkillNec.h"
#include "Source/D2Game/Ai/AiGeneral.h"
#include "Source/D2Common/Unit.h"
#include "Source/D2Game/Monster/Monsters.h"
#include "Source/D2Game/Monster/MonsterRegion.h"
#include "Source/D2Game/Monster/D2MonsterRegionStrc.h"
#include "Source/D2Game/Game/Targets.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Game/Objects/ObjectsRgn.h"
#include "Source/D2Game/D2ObjectInitFnArg.h"
#include "Source/D2Game/D2ObjectOperateFnArg.h"
#include "Source/D2Game/D2ObjectOperateFnArg.h"
#include "Source/D2Game/Objects/ObjectsRgn.h"
#include "Source/D2Game/Objects/Objects.h"
#include "Source/D2Common/DataTbls/ObjectTbls.h"
#include "Source/D2Common/DataTbls/ObjectTbls.h"
#ifndef D2_DEFINED_D2Packet0x5aEventStructure
#define D2_DEFINED_D2Packet0x5aEventStructure
D2_PACKED_BEGIN struct __attribute__((packed)) D2Packet0x5aEventStructure {
    /* 0x00 */ uint8_t nPacketId;
    /* 0x01 */ uint8_t nMessageType;
    /* 0x02 */ uint8_t nColor;
    /* 0x03 */ uint32_t nArg;
    /* 0x07 */ uint8_t nArgTypes;
    /* 0x08 */ char szName1[16];
    /* 0x18 */ char szName2[16];
}; D2_PACKED_END
#endif // D2_DEFINED_D2Packet0x5aEventStructure
#include "Source/D2Game/Game/Clients.h"
#include "Source/D2Common/D2ParsedTreasureClassStrc.h"
#include "Source/D2Common/D2ParsedTreasureClassStrc.h"
#include "Source/D2Game/Player/Player.h"
#include "Source/D2Common/Drlg/Preset.h"
#include "Source/D2Common/D2PathTypeArg.h"
#include "Source/D2Game/Player/PlayerPets.h"
#include "Source/D2Game/D2UnitDataPlayerPetsStrc.h"
#include "Source/D2Game/Player/PlayerPets.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/D2QuestGUIDStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataA1Q4Strc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#ifndef D2_DEFINED_QUESTCALLBACKFN
#define D2_DEFINED_QUESTCALLBACKFN
typedef void (__fastcall *QUESTCALLBACKFN)(struct D2QuestDataStrc * pQuestData, struct D2QuestArgStrc * pQuestArgs);
#endif // D2_DEFINED_QUESTCALLBACKFN
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/D2QuestDataStrc.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Common/Items/ItemMods.h"
#include "Source/D2Game/Unit/SUnitDmg.h"
#include "Source/D2Game/Skills/SkillPal.h"
#include "Source/D2Game/D2StateExArgStrc.h"
#include "Source/D2Game/Unit/SUnitEvent.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Game/Game/Task.h"
#include "Source/D2Game/Game/Event.h"
#include "Source/D2Game/D2TimerListStrc.h"
#include "Source/D2Game/Player/PlayerTrade.h"
#include "Source/D2Game/Player/PlayerTrade.h"
#include "Source/D2Game/Player/PlayerTrade.h"
#include "Source/D2Game/Player/PlayerTrade.h"
#include "Source/D2Game/Player/PlayerTrade.h"
#include "Source/D2Common/Units/UnitFinds.h"
#include "Source/D2Game/Game/Targets.h"
#include "Source/D2Game/Unit/Party.h"
#include "Source/D2Game/Unit/PlayerList.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/D2UnknownCreateMonsterStrc.h"
#include "Source/D2Game/D2UnknownItemRelatedStruct.h"
#include "Source/D2Game/Player/PlayerMsg.h"

// Functions
namespace D2Game {
// Sets the global DontNoSafeGameBool flag. When true, suppresses game-save on exit; used to mark games that should not persist (e.g. aborted/error states).
void __fastcall PLAYERSAVE_EnableSaveFileWriting(BOOL bEnable);
struct D2UnitStrc * __stdcall QSERVER_FindUnitInFirstActiveGame(eD2UnitType eUnitType, DWORD dwUnitId);
} // namespace D2Game
namespace D2Game::GAME::Event {
// Public API for scheduling a delayed timer. Calculates absolute frame number (dwGameFrame + nDelay), calls SetEventInternal with NULL fpFunction (use type's default callback). Most heavily used timer entry point (265+ call sites). Used for skill durations, regen ticks, mode transitions, etc.
void __fastcall SetEvent(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, int eTimerType, int nDelay, int32_t nArg1, int32_t nArg2);
} // namespace D2Game::GAME::Event
namespace D2Game::GAME::Server {
void __stdcall ServerInit_nullsub();
void __stdcall ServerClose_nullsub();
int __stdcall FreeServer();
void __stdcall GAME_SetForcedGameSeed(uint32_t dwForcedSeed);
// PACKET RECEIVE ENTRY: Server processes incoming client packets.
// Called from game loop (SP) or QServer thread (MP).
// Dispatches to 3 modes:
// - System (>0x70): Admin, ping, disconnect
// - GameSetup (0x67-0x70): Join, create, character select
// - InGame (<0x67): Movement, skills, items, chat
// Single-player: Runs synchronously in CLIENT_GameLoopFrame
// Multiplayer: Async via QServer packet queue
// Connects client input → server validation → game state changes.
void NET_D2GS_SERVER_HandleAnyIncomingPacket();
void __fastcall Unlock(::SGAMEDATA * pGame);
void __stdcall SetupStartingAct(int nAct);
// Server shutdown routine: iterates the global 1024-slot game-token table and destroys every active game. For each game, saves every connected player (SaveGameAllGameTypes), sends save-file data for open-BNet/LAN hosts (0xB3 packets until CLIENT_HasSaveData is false), sends a disconnect byte, cleans up the client, then calls QSERVER_DestroyGameByToken. Also frees all task slots via TASK_FreeAllSlots before iterating.
void __stdcall QSERVER_ShutdownAllGames();
int32_t __stdcall GetUnitCountByServerId(uint16_t nServerId);
// Iterates the 1024-slot game-token array; skips both sentinels 0 and 0xffffffff; resolves each
// surviving token through the find-and-lock helper; runs the per-game server loop on each; and returns
// non-zero only if at least one game was ticked, behind a frame gate that advances by the 25 FPS frame
// period read from Frames_TimeBetweenFrames. QSERVER_DispatchAndCleanup is the only other array
// walker and takes an explicit cursor rather than scanning all slots. It samples timeGetTime itself,
// takes bLimitFrameSkip, and returns a QueryPerformanceCounter delta.
// @wasnamed QSERVER_TickAllGames
// @note The QSERVER_ prefix on this and its siblings is suspect: this function is at 0052fc20, inside
// the .\GAME\Game.cpp address span, not inside the .\Src\QServer\QServer.cpp span (006be3c0-006c08a0)
// established by the 1.14d __FILE__ anchors. Blizzard's own prefix here is Srv.
// Ticks all active games at 25 FPS (40ms target frame time). Calculates elapsed time since LastUpdateTick, skips frame if insufficient time passed. Iterates DATA_LastGameToken array (1024 slots), locks each game, calculates dwStatsTick based on frame delta (clamped 10-2048), calls ServerGameLoop, unlocks. Returns QueryPerformanceCounter delta if any game ticked, zero otherwise.
int32_t __stdcall SrvProcessAllGames(int32_t bLimitFrameSkip);
// Server main-loop dispatcher: iterates the global game-token table, locks each active game, flushes all client packets via FlushClientPackets, and destroys games that have been empty for &gt;300 seconds or whose frame counter falls in the 0x5dc–0x1d4c cleanup window. Throttled to run at most every 40 ms unless pTokenCursor or bForceDispatch overrides. Returns elapsed QPC ticks if any game was dispatched, else 0.
int32_t __stdcall QSERVER_DispatchAndCleanup(uint32_t * pTokenCursor, int32_t bForceDispatch);
int __stdcall QSERVER_InitializeServerState();
} // namespace D2Game::GAME::Server
namespace D2Game::Monster {
int32_t __fastcall PlayerMultiplyer(int32_t nPlayers);
} // namespace D2Game::Monster
namespace D2Game::Objects::ObjectsRgn {
void __fastcall Debug(::SGAMEDATA * pGame);
} // namespace D2Game::Objects::ObjectsRgn
namespace D2Game::PLAYER::Player {
void __fastcall COMMAND_playersX(DWORD count);
} // namespace D2Game::PLAYER::Player
namespace D2Game::Quests::QUESTS::A1Q2 {
void __fastcall fpExecuteOnUnitFunction(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, void * pArg);
} // namespace D2Game::Quests::QUESTS::A1Q2
namespace D2Game::Seed {
__attribute__((noinline)) inline int32_t __fastcall RollBetweenMinAndMax(struct D2SeedStrc * pSeed, int32_t nMin, uint32_t nMax);
inline int32_t __fastcall SEED_RollRange(struct D2SeedStrc * pSeed, int32_t nMin, int32_t nMax);
__attribute__((noinline)) inline int32_t __fastcall SEED_RollRangeInclusive(struct D2SeedStrc * pSeed, int32_t nMinValue, int32_t nMaxValue);
} // namespace D2Game::Seed
namespace D2Game::SKILLS::SkillEMonst {
BOOL __fastcall fpBaalWaveFunction(::SGAMEDATA * pGame, struct D2UnitStrc * pAttacker, struct D2UnitStrc * pUnit, int32_t nSkillLvl, uint32_t dwParam);
} // namespace D2Game::SKILLS::SkillEMonst

// Inline functions: the module compiled these into each caller
namespace D2Game::Seed {
#ifndef D2_DEFINED_INLINE_00472280
#define D2_DEFINED_INLINE_00472280
__attribute__((noinline)) inline int32_t __fastcall RollBetweenMinAndMax(D2SeedStrc * pSeed, int32_t nMin, uint32_t nMax) {
    return D2_SeedRollLimited(pSeed, nMax) + nMin;
}
#endif // D2_DEFINED_INLINE_00472280
#ifndef D2_DEFINED_INLINE_004bc500
#define D2_DEFINED_INLINE_004bc500
inline int32_t __fastcall SEED_RollRange(D2SeedStrc * pSeed, int32_t nMin, int32_t nMax) {
    uint32_t dSeedResult;
    if (nMax <= nMin) {
      return nMin;
    }

    uint32_t nRangeWidth = nMax - nMin;
    if (nRangeWidth & nRangeWidth - 1) {
      dSeedResult = D2_SeedRoll(pSeed);
      return (int)(dSeedResult % nRangeWidth) + nMin;
    }

    dSeedResult = D2_SeedRoll(pSeed);
    return (nRangeWidth - 1 & dSeedResult) + nMin;
}
#endif // D2_DEFINED_INLINE_004bc500
#ifndef D2_DEFINED_INLINE_004cc790
#define D2_DEFINED_INLINE_004cc790
__attribute__((noinline)) inline int32_t __fastcall SEED_RollRangeInclusive(D2SeedStrc * pSeed, int32_t nMinValue, int32_t nMaxValue) {
    if (nMinValue >= nMaxValue) {
      return nMinValue;
    }

    uint32_t nRandResult = D2Common::Seed::RANDOM_RandomNumberSelector(pSeed, nMaxValue - nMinValue + 1);
    return nRandResult + nMinValue;
}
#endif // D2_DEFINED_INLINE_004cc790
} // namespace D2Game::Seed
