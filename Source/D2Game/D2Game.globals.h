// Data of module D2Game that no single translation unit holds. Declarations another
// module references come first; the rest compile only inside D2Game.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Game)
#error "D2Game header included by a module that may not use D2Game (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Game) && !defined(D2_LOADS_D2Game)
#error "internal D2Game header included from another module; include D2Game's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2MonsterEquipEntryStrc;
struct D2ObjectOperateFnArg;
struct D2PlayerModeFnPairStrc;
struct D2ShrinesTableEntryStrc;
struct D2ShrinesTxt;
struct D2UnitStrc;
struct SGAMEDATA;
typedef void (__fastcall *PFN_PlayerModeMoveFn)(::SGAMEDATA * pGame, D2UnitStrc * pUnit, DWORD nModeIndex, int32_t nX, int32_t nY);
typedef void (__fastcall *PFN_PlayerModeStartFn)(::SGAMEDATA * pGame, D2UnitStrc * pUnit, DWORD nModeIndex, D2UnitStrc * pTargetUnit);
typedef void (__fastcall *fpD2ShrineTableHandler)(D2ObjectOperateFnArg * pArguments, D2ShrinesTxt * pTxtShrines);
typedef void (__fastcall *fpTimerFunction)(::SGAMEDATA * pGame, D2UnitStrc * pUnit);
typedef void (__fastcall *fpTimerFunctionEx)(::SGAMEDATA * pGame, D2UnitStrc * pUnit, int nArg1, int nArg2);

// Full type definitions (used by value in globals)
#ifndef D2_DEFINED_D2TimerTypeMethodsExStrc
#define D2_DEFINED_D2TimerTypeMethodsExStrc
struct D2TimerTypeMethodsExStrc {
    /* 0x00 */ fpTimerFunctionEx fpFunctionExByType[15];
};
#endif // D2_DEFINED_D2TimerTypeMethodsExStrc

#ifndef D2_DEFINED_D2TimerTypeMethodsStrc
#define D2_DEFINED_D2TimerTypeMethodsStrc
struct D2TimerTypeMethodsStrc {
    /* 0x00 */ fpTimerFunction fpFunctionByType[15];
};
#endif // D2_DEFINED_D2TimerTypeMethodsStrc

#ifndef D2_DEFINED_D2ShrinesTableEntryStrc
#define D2_DEFINED_D2ShrinesTableEntryStrc
D2_PACKED_BEGIN struct __attribute__((packed)) D2ShrinesTableEntryStrc {
    /* 0x00 */ void (__fastcall *fpShrineHandler)(D2ObjectOperateFnArg *, D2ShrinesTxt *);
    /* 0x04 */ eD2UnitStat eStat;
    /* 0x08 */ eD2States nState;
}; D2_PACKED_END
#endif // D2_DEFINED_D2ShrinesTableEntryStrc


#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Game)
namespace D2Game {
// [item][monster class id - 540]: four items for each of the three ancients. MONSTER_EquipFromClassTable 005b1c7a uses LEA ESI,[ESI*8+0x6e1bb0] (the inner index scaled by 8, biased 540 entries back) and steps add esi,0x18, one row per item.
extern D2MonsterEquipEntryStrc gaMonsterEquipTable[4][3];
extern uint8_t gbQuestReconnectMode;
} // namespace D2Game
namespace D2Game::GAME::Clients {
extern int gQServerClientTablesInitialized;
} // namespace D2Game::GAME::Clients
namespace D2Game::GAME::Event::Dispatch {
extern D2TimerTypeMethodsStrc pTimerMethods;
} // namespace D2Game::GAME::Event::Dispatch
namespace D2Game::GAME::Event::Dispatch::Monster {
extern D2TimerTypeMethodsExStrc pTimerMethods;
} // namespace D2Game::GAME::Event::Dispatch::Monster
namespace D2Game::GAME::Event::Dispatch::Object {
extern D2TimerTypeMethodsStrc pTimerMethods;
} // namespace D2Game::GAME::Event::Dispatch::Object
namespace D2Game::GAME::Event::Dispatch::Player {
extern D2TimerTypeMethodsExStrc pTimerMethods;
} // namespace D2Game::GAME::Event::Dispatch::Player
namespace D2Game::Objects::ObjectsMode {
extern D2ShrinesTableEntryStrc OBJECTSHRINEFUNCTION[24];
} // namespace D2Game::Objects::ObjectsMode
namespace D2Game::PLAYER::PlayerModes {
extern D2PlayerModeFnPairStrc gaPlayerModeMoveFuncs[20];
} // namespace D2Game::PLAYER::PlayerModes
namespace D2Game::PLAYER::PlayerSave {
extern BOOL gbSaveFileWritingEnabled;
} // namespace D2Game::PLAYER::PlayerSave
namespace D2Game::Quests::QUESTS {
extern BOOL DEBUGPRINT;
} // namespace D2Game::Quests::QUESTS
namespace D2Game::Quests::QUESTS::A1Q1 {
} // namespace D2Game::Quests::QUESTS::A1Q1
namespace D2Game::Quests::QUESTS::A1Q2 {
} // namespace D2Game::Quests::QUESTS::A1Q2
namespace D2Game::Quests::QUESTS::A1Q3 {
} // namespace D2Game::Quests::QUESTS::A1Q3
namespace D2Game::Quests::QUESTS::A1Q4 {
} // namespace D2Game::Quests::QUESTS::A1Q4
namespace D2Game::Quests::QUESTS::A1Q5 {
} // namespace D2Game::Quests::QUESTS::A1Q5
namespace D2Game::Quests::QUESTS::A1Q6 {
} // namespace D2Game::Quests::QUESTS::A1Q6
namespace D2Game::SKILLS::SkillNec {
extern uint8_t gaSkeletonComponentsByMasteryLvl[11][9];
} // namespace D2Game::SKILLS::SkillNec
namespace D2Game::UNIT::SUNITNPC {
extern uint32_t gptItemCodeArmor;
} // namespace D2Game::UNIT::SUNITNPC
namespace D2Game::UNIT::sunitproxy {
extern uint32_t gptItemCodeSwordType;
} // namespace D2Game::UNIT::sunitproxy
#endif // D2_MODULE_D2Game
