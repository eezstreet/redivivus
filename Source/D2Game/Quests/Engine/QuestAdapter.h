#pragma once
// Lets the game's NPC dialog code, which asks a D2QuestDataStrc what an NPC should say and whether it should show the
// quest icon, talk to a registry quest. A quest ported to the registry has no logic of its own in D2Game: its
// D2QuestDataStrc is filled in by QUESTADAPTER_Init from a D2QuestAdapterStrc, and the registry does the rest.

#include "Source/D2Headers/d2_platform.h"

struct D2QuestDataStrc;
struct D2QuestArgStrc;
struct D2NPCMessageTableStrc;

#define D2QUESTADAPTER_MAX_STATES 8

struct D2QuestAdapterStateStrc {
    const char* szState;   // state key in the registry quest
    int32_t nLine;         // the gossip line the NPC speaks in that state, -1 for none
    int32_t bNpc2;         // the second NPC speaks the same line in this state
    int32_t bIcon;         // the NPC shows the exclamation mark over its head in this state
};

struct D2QuestAdapterStrc {
    const char* szQuest;                // registry quest key
    int32_t nQuestId;                   // eD2Quests value of the vanilla quest it replaces
    int32_t nInitNo;
    int32_t nNpc;                       // the NPC that gives and takes the quest
    int32_t nNpc2;                      // another NPC whose dialog lines can move the quest (-1 for none)
    D2NPCMessageTableStrc* pMessages;   // the gossip lines (globals/D2Game.cpp)
    int32_t nDoneLine;                  // the line after the quest is finished
    D2QuestAdapterStateStrc aStates[D2QUESTADAPTER_MAX_STATES];
};

namespace D2Game::Quests::Adapter {

// The adapter for the quest data being initialised, picked by the vanilla quest id it carries.
void QUESTADAPTER_Init(D2QuestDataStrc* pQuestData, const D2QuestAdapterStrc* pCfg);

// The NPC dialog by registry state, for a quest that needs to do something of its own before the NPC speaks.
void QUESTADAPTER_NpcActivate(D2QuestDataStrc* pQuestData, D2QuestArgStrc* pQuestArgs);

} // namespace D2Game::Quests::Adapter
