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
struct D2ObjectOperateFnArg;
struct D2QuestArgStrc;
struct D2QuestDataStrc;
struct D2UnitStrc;
struct SGAMEDATA;

namespace D2Game::Quests::QUESTS::A1Q3 {

#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Game)
void __fastcall DeactivateToolsOfTrade(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit);
BOOL __fastcall OBJOP_A1Q3_UseMalus(struct D2ObjectOperateFnArg * pOperation);
void __fastcall Q03_InitData(struct D2QuestDataStrc * pQuestData);
#endif // D2_MODULE_D2Game

} // namespace D2Game::Quests::QUESTS::A1Q3
