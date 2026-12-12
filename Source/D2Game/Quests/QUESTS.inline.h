#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Game)
#error "D2Game header included by a module that may not use D2Game (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Game) && !defined(D2_LOADS_D2Game)
#error "internal D2Game header included from another module; include D2Game's public header (see module-gates.tsv)"
#endif

#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/Units/Units.h"
#include "Source/D2Common/Unit.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Game/Player/PlayerTrade.h"
#include "Source/D2Game/Quests/Engine/QuestHost.h"

// One player's vanilla quest bits as the registry has them (D2Common::QuestBits): a quest bit is asked of the player's quest
// record, so this only names the game and the player.
struct D2QuestBitsStrc {
    ::SGAMEDATA * pGame;
    D2UnitStrc * pPlayer;
};

namespace D2Game::Quests::QUESTS {

inline D2QuestBitsStrc __fastcall GetQuestBitBuffer(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    D2QuestBitsStrc sBits = { pGame, pUnit };
    return sBits;
}

inline BOOL __fastcall QUESTBITS_Get(const D2QuestBitsStrc & sBits, eD2Quests eQuest, eD2QuestState eState) {
    return Host::QUESTHOST_HasBit(sBits.pGame, sBits.pPlayer, eQuest, eState);
}

inline void __fastcall QUESTBITS_Set(const D2QuestBitsStrc & sBits, eD2Quests eQuest, eD2QuestState eState) {
    Host::QUESTHOST_SetBit(sBits.pGame, sBits.pPlayer, eQuest, eState);
}

inline void __fastcall QUESTBITS_Unset(const D2QuestBitsStrc & sBits, eD2Quests eQuest, eD2QuestState eState) {
    Host::QUESTHOST_UnsetBit(sBits.pGame, sBits.pPlayer, eQuest, eState);
}

} // namespace D2Game::Quests::QUESTS
