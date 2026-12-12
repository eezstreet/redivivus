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
struct D2ObjectInitFnArg;
struct D2ObjectOperateFnArg;
struct D2QuestArgStrc;
struct D2QuestDataA1Q5Strc;
struct D2QuestDataStrc;
struct D2QuestGUIDStrc;
struct D2UnitStrc;
struct SGAMEDATA;
enum class eD2Quests : uint32_t;

namespace D2Game::Quests::QUESTS::A1Q5 {

#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Game)
BOOL __fastcall OBJOP_A1Q5_ReadTowerTome(struct D2ObjectOperateFnArg * pOperation);
void __stdcall Q05_SpawnCountessDeathEffect(struct D2QuestDataStrc * pQuestData, struct D2QuestDataA1Q5Strc * pA1Q5Data);
void __fastcall Q05_TriggerCountessDeathEffect(struct D2QuestDataStrc * pQuestData, struct D2UnitStrc * pUnit);
void __fastcall Q05_Callback08_MonsterKilled(struct D2QuestDataStrc * pQuestData, struct D2QuestArgStrc * pQuestArgs);
void __fastcall Q05_InitData(struct D2QuestDataStrc * pQuestData);
void __fastcall Objects_InitFn04_TowerTome(struct D2ObjectInitFnArg * pInitArg);
#endif // D2_MODULE_D2Game

} // namespace D2Game::Quests::QUESTS::A1Q5
