#pragma once
// Quest system types: what a quest is, a player's progress, and the host the engine talks to.
// Game-independent (no D2 headers), so the core can be unit tested on its own. C style, fixed sizes, like the rest of D2.
//
// A quest is a small state machine declared with the QUESTDEF_* builder (QuestDef.h). The ids that are saved and sent
// on the wire are hashes of keys ("a1.den_of_evil", "hunting"), never table positions, so adding, removing or
// reordering quests never changes what an existing save means.

#include <stdint.h>

#define D2QUEST_MAX_QUESTS 128        // quests in the registry
#define D2QUEST_MAX_STATES 12         // states per quest
#define D2QUEST_MAX_TRANSITIONS 6     // transitions per state
#define D2QUEST_MAX_OBJECTIVES 6      // objectives per state
#define D2QUEST_MAX_ACTIONS 4         // actions per transition
#define D2QUEST_MAX_REQUIREMENTS 6    // start requirements per quest
#define D2QUEST_MAX_DIALOG 8          // lines of NPC dialog per state
#define D2QUEST_MAX_ICONS 2           // NPCs that show the quest mark per state
#define D2QUEST_MAX_RECORDS 96        // records in a player's log, per difficulty
#define D2QUEST_MAX_PARTY 8           // players one event can credit
#define D2QUEST_UNKNOWN_BYTES 32      // saved fields of a record that this build does not understand, kept verbatim
#define D2QUEST_TOP_UNKNOWN_BYTES 256 // the same, for whole top-level items
#define D2QUEST_DIFFICULTIES 3
#define D2QUEST_ANY (-1)              // an event filter value that matches anything

enum eD2QuestEvent {
    QEVENT_NONE = 0,
    QEVENT_KILL,          // nA = monster class, nB = super-unique id or -1
    QEVENT_ENTER_LEVEL,   // nA = level id, nB = previous level id
    QEVENT_ITEM_PICKUP,   // nA = item code (four characters packed into an int)
    QEVENT_ITEM_DROP,     // nA = item code
    QEVENT_NPC_TALK,      // nA = npc class
    QEVENT_GOSSIP,        // nA = npc class, nB = gossip id
    QEVENT_OBJECT_USE,    // nA = object class
    QEVENT_SKILL_LEARNED, // nA = skill id
    QEVENT_LEVEL_UP,      // nA = new level
    QEVENT_TIMER,         // nA = timer id
    QEVENT_JOIN,          // the player joined the game
    QEVENT_CUSTOM,        // raised by hand-written game code; nA = a code the quest and the raiser agree on
};

enum eD2QuestCredit {
    QCREDIT_PERSONAL = 0, // only the player who did it
    QCREDIT_PARTY = 1,    // everyone in the actor's party who is in the game
};

enum eD2QuestOutcome {
    QOUTCOME_NONE = 0,
    QOUTCOME_SUCCESS = 1,
    QOUTCOME_FAILED = 2,
    QOUTCOME_SKIPPED = 3,
};

enum eD2QuestStatus {
    QSTATUS_NOT_STARTED = 0,
    QSTATUS_ACTIVE = 1,
    QSTATUS_FINISHED = 2,
};

enum eD2QuestChange {
    QCHANGE_STARTED = 0,
    QCHANGE_ADVANCED,
    QCHANGE_OBJECTIVE,    // a counter moved
    QCHANGE_FINISHED,
    QCHANGE_QUIET,        // a counter moved that the player is not to be told about; the log is still updated
};

struct D2QuestEventStrc {
    int32_t nType;
    int32_t nA;
    int32_t nB;
    int32_t nC;
};

struct D2QuestPlayerInfoStrc {
    int32_t nClass;
    int32_t nLevel;
    int32_t nDifficulty;
};

struct D2QuestChangeStrc {
    int32_t eKind;       // eD2QuestChange
    uint32_t dwQuest;
    uint32_t dwFrom;
    uint32_t dwTo;
    int32_t nOutcome;
};

// ---- A player's progress ---------------------------------------------------------------------

struct D2QuestRecordStrc {
    uint32_t dwId;
    uint32_t dwState;
    uint8_t nOutcome;
    uint8_t bAcknowledged;                 // not saved: 0 from a state change until the client has seen it
    uint8_t nNumCounters;
    uint8_t nNumUnknown;
    uint32_t dwFlags;
    uint32_t dwStarted;                    // game time, as the host gives it
    uint32_t dwFinished;
    int32_t aCounters[D2QUEST_MAX_OBJECTIVES];
    uint8_t aUnknown[D2QUEST_UNKNOWN_BYTES];
};

// A quest gate of a txt file (Npc.txt, Vendors.txt), resolved when the table is loaded: the quest and what the player has to have done.
// dwQuestId 0 = no gate, always open. QGATE_INVALID is a gate that did not read; the startup check reports it.
#define QGATE_FINISHED 0
#define QGATE_STARTED 1
#define QGATE_ACTIVE 2
#define QGATE_INVALID 3
struct D2QuestGateStrc {
    uint32_t dwQuestId;
    int32_t nMode;
};

struct D2QuestRecordLogStrc {
    int32_t nNumRecords;
    D2QuestRecordStrc aRecords[D2QUEST_MAX_RECORDS];
};

struct D2QuestStoreStrc {
    D2QuestRecordLogStrc aLogs[D2QUEST_DIFFICULTIES];
    int32_t nNumTopUnknown;
    uint8_t aTopUnknown[D2QUEST_TOP_UNKNOWN_BYTES];
};

// ---- Definitions -----------------------------------------------------------------------------

struct D2QuestCtxStrc;
struct D2QuestHostStrc;

typedef int32_t (*fpQuestPredicate)(const D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);
typedef void (*fpQuestAction)(D2QuestCtxStrc* pCtx, int32_t nArg, const char* szArg);

struct D2QuestPredStrc {
    fpQuestPredicate fpFunc;               // null: no predicate
    int32_t nArg;
    const char* szArg;
};

struct D2QuestActionStrc {
    fpQuestAction fpFunc;
    int32_t nArg;
    const char* szArg;
};

struct D2QuestObjectiveStrc {
    const char* szKey;                     // unique within the state
    const char* szTextKey;                 // text for the log; the log adds the "3/8"
    int32_t nEvent;
    int32_t nA;                            // event filter, D2QUEST_ANY matches everything
    int32_t nTarget;                       // counter value that completes it
    int32_t bSide;                         // a side objective does not hold up OnObjectivesDone
    int32_t bValue;                        // not a count-up: the counter holds the last event's nB plus one (0 = never seen), and nTarget is how low it may be shown
    D2QuestPredStrc sFilter;               // optional extra test on the event
};

struct D2QuestTransitionStrc {
    int32_t nEvent;
    int32_t nA;
    int32_t nB;
    D2QuestPredStrc sGuard;                // optional: must be true as well
    D2QuestActionStrc aActions[D2QUEST_MAX_ACTIONS];
    int32_t nNumActions;
    const char* szTo;                      // target state key
    uint32_t dwTo;
};

// One line an NPC has for the player while a quest is in a state: spoken when the NPC is talked to (QDLG_SAY), or a
// choice in the NPC's menu (QDLG_OPTION). nString is the line's string index; choosing an option raises QEVENT_GOSSIP
// with that index.
#define QDLG_SAY 0
#define QDLG_OPTION 2
struct D2QuestDialogStrc {
    int32_t nNpc;                          // monster class of the NPC
    int32_t nString;
    int32_t nKind;                         // QDLG_
};

struct D2QuestStateStrc {
    const char* szKey;
    uint32_t dwId;
    const char* szStatusKey;               // the one-line status at the bottom of the log
    const char* szTextKey;                 // the long text
    int32_t bFinished;
    int32_t nOutcome;
    D2QuestObjectiveStrc aObjectives[D2QUEST_MAX_OBJECTIVES];
    int32_t nNumObjectives;
    D2QuestTransitionStrc aTransitions[D2QUEST_MAX_TRANSITIONS];
    int32_t nNumTransitions;
    const char* szDoneTo;                  // OnObjectivesDone target, null for none
    uint32_t dwDoneTo;
    D2QuestActionStrc aDoneActions[D2QUEST_MAX_ACTIONS];
    int32_t nNumDoneActions;
    D2QuestActionStrc aOnEnter[D2QUEST_MAX_ACTIONS];
    int32_t nNumOnEnter;
    D2QuestDialogStrc aDialog[D2QUEST_MAX_DIALOG];
    int32_t nNumDialog;
    int32_t aIconNpc[D2QUEST_MAX_ICONS];   // NPCs that show the exclamation mark in this state
    int32_t nNumIcons;
    int32_t nLegacyBits;                   // vanilla quest bits (1 << eD2QuestState) the game keeps in step with this state, for what still reads them
};

struct D2QuestDefStrc {
    const char* szKey;
    uint32_t dwId;
    int32_t nAct;                          // 0..4
    const char* szTitleKey;
    int32_t nCredit;                       // eD2QuestCredit
    D2QuestPredStrc aRequirements[D2QUEST_MAX_REQUIREMENTS];
    int32_t nNumRequirements;
    D2QuestStateStrc aStates[D2QUEST_MAX_STATES];  // aStates[0] is the "not started" state
    int32_t nNumStates;
    int32_t nDifficultyMask;               // bit per difficulty the quest exists in
    int32_t bHidden;                       // kept and saved like any quest, but not listed in the log
    int32_t nLegacyQuest;                  // the vanilla quest this one replaces, plus one (0 for none); the log then skips the vanilla entry
};

// ---- The host: what the game provides --------------------------------------------------------

struct D2QuestHostStrc {
    void* pUser;
    void (*fpInfo)(void* pUser, uint32_t dwPlayer, D2QuestPlayerInfoStrc* pInfo);
    int32_t (*fpKnowsSkill)(void* pUser, uint32_t dwPlayer, int32_t nSkill);
    D2QuestStoreStrc* (*fpStore)(void* pUser, uint32_t dwPlayer);
    // Fills aOut with the players that share credit with dwActor, the actor included; returns how many.
    int32_t (*fpPartyMembers)(void* pUser, uint32_t dwActor, uint32_t* aOut, int32_t nMax);
    uint32_t (*fpNow)(void* pUser);
    void (*fpOnChanged)(void* pUser, uint32_t dwPlayer, const D2QuestChangeStrc* pChange);
    void (*fpGiveExp)(void* pUser, uint32_t dwPlayer, int32_t nAmount);
    void (*fpGiveGold)(void* pUser, uint32_t dwPlayer, int32_t nAmount);
    void (*fpGiveItem)(void* pUser, uint32_t dwPlayer, int32_t nItemClass);
    void (*fpUnlockWaypoint)(void* pUser, uint32_t dwPlayer, int32_t nLevel);
    void (*fpMessage)(void* pUser, uint32_t dwPlayer, const char* szTextKey);
    void (*fpSound)(void* pUser, uint32_t dwPlayer, int32_t nSound);
    // nKind 0 = skill points, 1 = stat points
    void (*fpGivePoints)(void* pUser, uint32_t dwPlayer, int32_t nKind, int32_t nAmount);
    // Rewards that are not numbers; nKind is a QREWARD_ value, nArg what it needs.
    void (*fpReward)(void* pUser, uint32_t dwPlayer, int32_t nKind, int32_t nArg);
    // Items by item code (the four characters of items.txt packed into a dword, as the vanilla code writes them).
    int32_t (*fpHasItem)(void* pUser, uint32_t dwPlayer, int32_t nItemCode);
    void (*fpRemoveItem)(void* pUser, uint32_t dwPlayer, int32_t nItemCode);
    // How many of the item the player can hand over (stacks count by quantity), and taking exactly nCount of them. The
    // game decides which of the player's items count; fpTakeItems takes all nCount or nothing, and returns 1 if it did.
    int32_t (*fpCountItems)(void* pUser, uint32_t dwPlayer, int32_t nItemCode);
    int32_t (*fpTakeItems)(void* pUser, uint32_t dwPlayer, int32_t nItemCode, int32_t nCount);
};

#define QREWARD_HIRE_MERC 1   // nArg = the npc class that offers the mercenary
#define QREWARD_ACT_CLEARED 3 // the client may go on to the next act (the vanilla "client status")
#define QREWARD_RESPEC 2      // Akara's free respec
#define QREWARD_CLASS_TC 4    // drops a treasure class picked by the player's class; nArg = which set of classes (QuestHost.cpp)
#define QREWARD_CLASS_CRAFTED 5  // gives a crafted item of fixed prefix and base by the player's class (QuestHost.cpp)
#define QREWARD_DROP_GOLD 6      // drops nArg gold on the ground by the player, in piles

// Everything a predicate or an action may look at.
struct D2QuestCtxStrc {
    const D2QuestHostStrc* pHost;
    uint32_t dwPlayer;
    D2QuestPlayerInfoStrc sInfo;
    const D2QuestDefStrc* pDef;
    D2QuestRecordStrc* pRec;               // null while the quest has not started
    const D2QuestEventStrc* pEvent;        // null outside an event
};
