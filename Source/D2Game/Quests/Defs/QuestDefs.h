#pragma once
// The registry quests of the game. One function per act, called from QUESTDEFS_RegisterAll.
// Codes that hand-written vanilla code raises with QUESTHOST_OnCustom are listed here so quests can name them.

#include "Source/D2Headers/d2_platform.h"

#define QCUSTOM_DEN_CLEARED 1
#define QCUSTOM_DEN_REMAINING 2   // nB = monsters left in the Den
#define QCUSTOM_TOWER_TOME_READ 6 // the Tower Tome was read
#define QCUSTOM_TOOLS_IMBUED 5    // Charsi imbued an item as the reward
#define QCUSTOM_CAIRN_SOLVED 4    // the Cairn Stones were touched in the right order
#define QCUSTOM_CAIN_ACCEPTED 7   // Akara asked the player to find the Scroll of Inifuss
#define QCUSTOM_CAIN_DECIPHERED 8 // Akara deciphered the scroll
#define QCUSTOM_CAIN_REPORTED 9   // Akara took the report and gave the reward
#define QCUSTOM_WARRIV_GREETED 10 // Warriv said his first words to the player
#define QCUSTOM_RESPEC_USED 11    // Akara reset the player's stats and skills
#define QCUSTOM_CAIN_RESCUED 3    // Deckard Cain was freed from the gibbet in Tristram

namespace D2Game::Quests::Defs {

void QUESTDEFS_RegisterAll();
void QUESTDEFS_RegisterAct1();

} // namespace D2Game::Quests::Defs
