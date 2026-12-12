#include "Source/D2Game/Quests/Defs/QuestDefs.h"
#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Common/Quests/Core/QuestEngine.h"

using namespace D2Common::QuestDef;
using namespace D2Common::QuestEngine;

#include "Source/D2Game/Quests/Defs/QuestIds.h"

#define GOSSIP_ACCEPT_DEN 0x40
#define GOSSIP_CLAIM_DEN 0x4c
#define GOSSIP_ACCEPT_BLOOD_RAVEN 0x51   // the dialog lines of the vanilla quest
#define GOSSIP_CLAIM_BLOOD_RAVEN 0x5c
#define GOSSIP_ACCEPT_ANDARIEL 0xa6
#define GOSSIP_WARRIV_ACT2 0xb7
#define GOSSIP_ACCEPT_MALUS 0x92
#define GOSSIP_GIVE_MALUS 0xa3
#define ITEM_CODE_HDM 0x206d6468   // "hdm "
#define NPC_WARRIV NPC_WARRIV1
#define LEVEL_DEN_OF_EVIL LVL_DEN_OF_EVIL

namespace D2Game::Quests::Defs {

// Text keys are the decimal ids of the vanilla string.tbl entries the old quest log used for this quest.
// Den of Evil: talk to Akara, enter the Den, clear it, report back. The Den clearing itself is still judged by the
// vanilla code in A1Q1.cpp, which raises QCUSTOM_DEN_CLEARED. The skill point reward is not ported yet.
static void QUESTS_DenOfEvil() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.den_of_evil", 0, "3714");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Legacy(&q, 1);  // QUEST_DenOfEvil
    QUESTDEF_State(&q, "start");
    QUESTDEF_Say(&q, NPC_AKARA, 0x40, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_AKARA, GOSSIP_ACCEPT_DEN);
    QUESTDEF_To(&q, "hunting");
    // Doing the deed before taking the quest counts: the player can still claim the reward.
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LEVEL_DEN_OF_EVIL, D2QUEST_ANY);
    QUESTDEF_To(&q, "clearing");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_DEN_CLEARED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "hunting");
    QUESTDEF_Say(&q, NPC_AKARA, 0x41, QDLG_OPTION);
    QUESTDEF_Objective(&q, "enter", "3735", QEVENT_ENTER_LEVEL, LEVEL_DEN_OF_EVIL, 1);
    QUESTDEF_OnObjectivesDone(&q, "clearing");
    QUESTDEF_State(&q, "clearing");
    QUESTDEF_Say(&q, NPC_AKARA, 0x47, QDLG_OPTION);
    QUESTDEF_Objective(&q, "clear", "3736", QEVENT_CUSTOM, QCUSTOM_DEN_CLEARED, 1);
    // "Monsters remaining:" with the number (3739 "One monster left." for the last one), shown once 5 or fewer are left like the original.
    QUESTDEF_ObjectiveValue(&q, "left", "3738", QEVENT_CUSTOM, QCUSTOM_DEN_REMAINING, 5);
    QUESTDEF_Side(&q);
    QUESTDEF_OnObjectivesDone(&q, "report");
    QUESTDEF_State(&q, "report");
    QUESTDEF_Say(&q, NPC_AKARA, 0x4c, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_LegacyBits(&q, 1 << 1);  // reward awaits
    QUESTDEF_Status(&q, "3740", "3740");
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_AKARA, GOSSIP_CLAIM_DEN);
    QUESTDEF_Do(&q, QUESTACT_GiveSkillPoints, 1, "");
    QUESTDEF_Do(&q, QUESTACT_Reward, 0, "2");  // QREWARD_RESPEC
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// Warriv's act introduction: a quest the player never sees, kept so other quests can ask whether the player has been
// welcomed to the act.
static void QUESTS_WarrivIntro() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.warriv_intro", 0, "");
    QUESTDEF_Hidden(&q);
    QUESTDEF_Legacy(&q, 0);  // QUEST_SpokeToWarriv: Warriv's greeting plays until this is set
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_WARRIV_GREETED, D2QUEST_ANY);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// The free respec Akara gives for the Den of Evil: a quest the player never sees. Clearing the Den leaves its reward waiting
// (the vanilla bits RewardAwaits and JustCompleted, set by the code that grants it); using it finishes the quest.
static void QUESTS_FreeRespec() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.free_respec", 0, "");
    QUESTDEF_Hidden(&q);
    QUESTDEF_Legacy(&q, 41);  // QUEST_Respec
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_RESPEC_USED, D2QUEST_ANY);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// Sisters' Burial Grounds: Kashya asks for Blood Raven, who waits in the Burial Grounds. The text ids are the vanilla log's
// (gaQuestDescData_SistersBurialGrounds).
static void QUESTS_SistersBurialGrounds() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.sisters_burial_grounds", 0, "3715");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Legacy(&q, 2);  // QUEST_SistersBurialGrounds
    QUESTDEF_Require(&q, QUESTREQ_QuestFinished, 0, "a1.den_of_evil");
    QUESTDEF_State(&q, "start");
    QUESTDEF_Say(&q, NPC_KASHYA, 0x51, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_KASHYA);
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_KASHYA, GOSSIP_ACCEPT_BLOOD_RAVEN);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_BURIAL_GROUNDS, D2QUEST_ANY);
    QUESTDEF_To(&q, "slaying");
    QUESTDEF_On(&q, QEVENT_KILL, MON_BLOODRAVEN, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "hunting");
    QUESTDEF_Say(&q, NPC_KASHYA, 0x52, QDLG_OPTION);
    QUESTDEF_Objective(&q, "enter", "3741", QEVENT_ENTER_LEVEL, LVL_BURIAL_GROUNDS, 1);
    QUESTDEF_OnObjectivesDone(&q, "slaying");
    QUESTDEF_On(&q, QEVENT_KILL, MON_BLOODRAVEN, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "slaying");
    QUESTDEF_Say(&q, NPC_KASHYA, 0x57, QDLG_OPTION);
    QUESTDEF_Status(&q, "3742", "3742");
    QUESTDEF_On(&q, QEVENT_KILL, MON_BLOODRAVEN, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "report");
    QUESTDEF_Say(&q, NPC_KASHYA, 0x5c, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_KASHYA);
    QUESTDEF_LegacyBits(&q, 1 << 1);  // reward awaits
    QUESTDEF_Status(&q, "3743", "3743");
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_KASHYA, GOSSIP_CLAIM_BLOOD_RAVEN);
    QUESTDEF_Do(&q, QUESTACT_Reward, NPC_KASHYA, "1");  // QREWARD_HIRE_MERC: Kashya's rogue
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Say(&q, NPC_KASHYA, 0x5c, QDLG_OPTION);
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// The Search for Cain: Akara sends the player for the Scroll of Inifuss, which leads to Tristram and to Cain's cage.
static void QUESTS_SearchForCain() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.search_for_cain", 0, "3717");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Legacy(&q, 4);  // QUEST_TheSearchForCain
    QUESTDEF_Require(&q, QUESTREQ_QuestFinished, 0, "a1.sisters_burial_grounds");
    QUESTDEF_State(&q, "start");
    QUESTDEF_Say(&q, NPC_AKARA, 0x61, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_ACCEPTED, D2QUEST_ANY);
    QUESTDEF_To(&q, "scroll");
    QUESTDEF_On(&q, QEVENT_ITEM_PICKUP, ITEM_SCROLL_OF_INIFUSS, D2QUEST_ANY);
    QUESTDEF_To(&q, "decipher");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIRN_SOLVED, D2QUEST_ANY);
    QUESTDEF_To(&q, "rescue");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "scroll");
    QUESTDEF_Say(&q, NPC_AKARA, 0x63, QDLG_OPTION);
    QUESTDEF_Status(&q, "3744", "3744");
    QUESTDEF_On(&q, QEVENT_ITEM_PICKUP, ITEM_SCROLL_OF_INIFUSS, D2QUEST_ANY);
    QUESTDEF_To(&q, "decipher");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIRN_SOLVED, D2QUEST_ANY);
    QUESTDEF_To(&q, "rescue");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "decipher");
    QUESTDEF_Say(&q, NPC_AKARA, 0x70, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_Status(&q, "3745", "3745");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_DECIPHERED, D2QUEST_ANY);
    QUESTDEF_To(&q, "stones");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIRN_SOLVED, D2QUEST_ANY);
    QUESTDEF_To(&q, "rescue");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "stones");
    QUESTDEF_Say(&q, NPC_AKARA, 0x75, QDLG_OPTION);
    QUESTDEF_Status(&q, "3746", "3746");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIRN_SOLVED, D2QUEST_ANY);
    QUESTDEF_To(&q, "rescue");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "rescue");
    QUESTDEF_Say(&q, NPC_AKARA, 0x75, QDLG_OPTION);
    QUESTDEF_LegacyBits(&q, 1 << 4);  // step 4: the stones are solved
    QUESTDEF_Status(&q, "3747", "3747");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "report");
    QUESTDEF_Say(&q, NPC_AKARA, 0x76, QDLG_SAY);
    QUESTDEF_Say(&q, NPC_CAIN5, 0x7b, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_Icon(&q, NPC_CAIN5);
    QUESTDEF_LegacyBits(&q, (1 << 1) | (1 << 13));  // reward awaits, just completed
    QUESTDEF_Status(&q, "3734", "3734");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_REPORTED, D2QUEST_ANY);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Say(&q, NPC_AKARA, 0x76, QDLG_OPTION);
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// Tools of the Trade: bring Charsi the Horadric Malus from the Barracks. Her reward, an imbued item, is claimed from the
// item screen; that is what finishes the quest.
static void QUESTS_ToolsOfTheTrade() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.tools_of_the_trade", 0, "3716");
    QUESTDEF_Credit(&q, QCREDIT_PERSONAL);
    QUESTDEF_Legacy(&q, 3);  // QUEST_ToolsOfTheTrade
    QUESTDEF_Require(&q, QUESTREQ_QuestFinished, 0, "a1.search_for_cain");
    QUESTDEF_State(&q, "start");
    QUESTDEF_Say(&q, NPC_CHARSI, 0x92, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_CHARSI);
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_CHARSI, GOSSIP_ACCEPT_MALUS);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_On(&q, QEVENT_ITEM_PICKUP, ITEM_HORADRIC_MALUS, D2QUEST_ANY);
    QUESTDEF_To(&q, "carrying");
    QUESTDEF_State(&q, "hunting");
    QUESTDEF_Say(&q, NPC_CHARSI, 0x96, QDLG_OPTION);
    QUESTDEF_Status(&q, "3755", "3755");
    QUESTDEF_On(&q, QEVENT_ITEM_PICKUP, ITEM_HORADRIC_MALUS, D2QUEST_ANY);
    QUESTDEF_To(&q, "carrying");
    QUESTDEF_State(&q, "carrying");
    QUESTDEF_Say(&q, NPC_CHARSI, 0xa3, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_CHARSI);
    QUESTDEF_Status(&q, "3756", "3756");
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_CHARSI, GOSSIP_GIVE_MALUS);
    QUESTDEF_If(&q, QUESTREQ_HasItem, ITEM_CODE_HDM, "");
    QUESTDEF_Do(&q, QUESTACT_RemoveItem, ITEM_CODE_HDM, "");
    QUESTDEF_To(&q, "imbue");
    QUESTDEF_On(&q, QEVENT_ITEM_DROP, ITEM_HORADRIC_MALUS, D2QUEST_ANY);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_State(&q, "imbue");
    QUESTDEF_LegacyBits(&q, 1 << 1);  // reward awaits: Charsi's imbue
    QUESTDEF_Status(&q, "3733", "3733");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_TOOLS_IMBUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// The Forgotten Tower: go down to the Countess. The quest is complete when she dies; there is nobody to report to.
static void QUESTS_ForgottenTower() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.forgotten_tower", 0, "3718");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Legacy(&q, 5);  // QUEST_ForgottenTower
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_TOWER_TOME_READ, D2QUEST_ANY);
    QUESTDEF_To(&q, "descend");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_FORGOTTEN_TOWER, D2QUEST_ANY);
    QUESTDEF_To(&q, "descend");
    QUESTDEF_State(&q, "descend");
    QUESTDEF_Status(&q, "3751", "3751");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_TOWER_CELLAR5, D2QUEST_ANY);
    QUESTDEF_To(&q, "countess");
    QUESTDEF_On(&q, QEVENT_KILL, D2QUEST_ANY, SUPERUNIQUE_COUNTESS);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "countess");
    QUESTDEF_Status(&q, "3752", "3752");
    QUESTDEF_On(&q, QEVENT_KILL, D2QUEST_ANY, SUPERUNIQUE_COUNTESS);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// Sisters to the Slaughter: Andariel, at the bottom of the Catacombs. Warriv takes the player east afterwards.
static void QUESTS_SistersToTheSlaughter() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.sisters_to_the_slaughter", 0, "3719");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Legacy(&q, 6);  // QUEST_SistersToTheSlaughter
    QUESTDEF_State(&q, "start");
    QUESTDEF_Say(&q, NPC_CAIN5, 0xa6, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_CAIN5);
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_CAIN5, GOSSIP_ACCEPT_ANDARIEL);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_CATACOMBS1, D2QUEST_ANY);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_CATACOMBS4, D2QUEST_ANY);
    QUESTDEF_To(&q, "lair");
    QUESTDEF_On(&q, QEVENT_KILL, MON_ANDARIEL, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_Reward, 0, "3");  // QREWARD_ACT_CLEARED
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "hunting");
    QUESTDEF_Say(&q, NPC_CAIN5, 0xa7, QDLG_OPTION);
    QUESTDEF_Status(&q, "3758", "3758");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_CATACOMBS4, D2QUEST_ANY);
    QUESTDEF_To(&q, "lair");
    QUESTDEF_On(&q, QEVENT_KILL, MON_ANDARIEL, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_Reward, 0, "3");
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "lair");
    QUESTDEF_Say(&q, NPC_CAIN5, 0xad, QDLG_OPTION);
    QUESTDEF_Status(&q, "3759", "3759");
    QUESTDEF_On(&q, QEVENT_KILL, MON_ANDARIEL, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_Reward, 0, "3");
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "report");
    QUESTDEF_Say(&q, NPC_CAIN5, 0xb8, QDLG_SAY);
    QUESTDEF_Say(&q, NPC_WARRIV, 0xb7, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_CAIN5);
    QUESTDEF_Icon(&q, NPC_WARRIV);
    QUESTDEF_LegacyBits(&q, (1 << 1) | (1 << 13));  // reward awaits, just completed
    QUESTDEF_Status(&q, "3760", "3760");
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_WARRIV1, GOSSIP_WARRIV_ACT2);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

void QUESTDEFS_RegisterAct1() {
    QUESTS_SistersBurialGrounds();
    QUESTS_SearchForCain();
    QUESTS_ToolsOfTheTrade();
    QUESTS_ForgottenTower();
    QUESTS_SistersToTheSlaughter();
    QUESTS_WarrivIntro();
    QUESTS_FreeRespec();
    QUESTS_DenOfEvil();
}

void QUESTDEFS_RegisterAll() {
    QUESTDEF_ClearRegistry();
    QUESTDEFS_RegisterAct1();
}

} // namespace D2Game::Quests::Defs
