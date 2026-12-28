// The cheat menu (/cheats). See CheatMenu.h.
#include "Source/D2Client/UI/CheatMenu.h"
#include "Source/D2Client/Engine/Cursor.h"
#include "Source/D2Client/Game/Env.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Game/D2Game.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Headers/d2_platform.h"

#if D2_OS_WIN && D2_TARGET_CLIENT && defined(D2_RENDERER_GL3)
#include "imgui.h"
#endif

static BOOL gbCheatMenuOpen = FALSE; D2_STATIC_GUARD(gbCheatMenuOpen, "gbCheatMenuOpen");
static BOOL gbCheatMenuHooked = FALSE; D2_STATIC_GUARD(gbCheatMenuHooked, "gbCheatMenuHooked");

namespace D2Client::UI::CheatMenu {

#if D2_OS_WIN && D2_TARGET_CLIENT && defined(D2_RENDERER_GL3)

// One row of a list the windows pick from: a base item, a unique item, a set item or a level.
struct D2CheatEntryStrc {
    char szName[64];
    char szInfo[64];
    int32_t nId;        // the row of its txt file (items, uniqueitems, setitems, levels)
    int32_t nBaseClass; // the class of the base item (unique and set items)
    int32_t nCategory;  // base items: 0 weapon, 1 armor, 2 other; levels: the act, 0 to 4
};

#define D2CHEAT_MAX_BASE_ITEMS 1400
#define D2CHEAT_MAX_UNIQUES 700
#define D2CHEAT_MAX_SETS 400
#define D2CHEAT_MAX_LEVELS 300

static D2CheatEntryStrc gaCheatBaseItems[D2CHEAT_MAX_BASE_ITEMS];
static int32_t gnCheatBaseItems = 0;
static D2CheatEntryStrc gaCheatUniques[D2CHEAT_MAX_UNIQUES];
static int32_t gnCheatUniques = 0;
static D2CheatEntryStrc gaCheatSets[D2CHEAT_MAX_SETS];
static int32_t gnCheatSets = 0;
static D2CheatEntryStrc gaCheatLevels[D2CHEAT_MAX_LEVELS];
static int32_t gnCheatLevels = 0;
static BOOL gbCheatListsBuilt = FALSE;

// The windows the menu opens, asked for by the menu and opened after it.
enum { D2CHEAT_POPUP_NONE = 0, D2CHEAT_POPUP_SETLEVEL = 1, D2CHEAT_POPUP_TELEPORT = 2, D2CHEAT_POPUP_DROPITEM = 3 };
static int32_t gnCheatPopupRequest = D2CHEAT_POPUP_NONE;

static int32_t gnCheatSetLevelValue = 1;
static int32_t gnCheatTeleportSelected = -1;
static char gszCheatFilter[64] = "";
static int32_t gnCheatDropTab = 0;
static int32_t gnCheatDropSelected = -1;
static int32_t gnCheatDropItemLevel = 85;

// The periods of the day in the order of the menu, with the period number of the game's time of day (0 day, 1 dusk, 2 night, 3 dawn).
static const char* const gaszCheatPeriodName[4] = { "Dawn", "Day", "Dusk", "Night" };
static const int32_t gaCheatPeriodOrder[4] = { 3, 0, 1, 2 };

// The weather in the order of the menu, with the value of WEATHER_SetCheatWeather.
static const char* const gaszCheatWeatherName[4] = { "Level default", "Clear", "Rain", "Snow" };

static const char* const gaszCheatActName[5] = { "Act I", "Act II", "Act III", "Act IV", "Act V" };

// The tabs of the Drop Item window. Unique and set items are picked by name; the others are a base item of the quality. Misc is every
// base item that is no weapon or armor, at normal quality.
enum { D2CHEAT_TAB_UNIQUE = 0, D2CHEAT_TAB_SET, D2CHEAT_TAB_RARE, D2CHEAT_TAB_MAGIC, D2CHEAT_TAB_NORMAL, D2CHEAT_TAB_SUPERIOR, D2CHEAT_TAB_LOW, D2CHEAT_TAB_MISC, D2CHEAT_TAB_COUNT };
static const char* const gaszCheatTabName[D2CHEAT_TAB_COUNT] = { "Unique", "Set", "Rare", "Magic", "Normal", "Superior", "Low Quality", "Misc" };

// The qualities of the tabs, as eD2ItemQuality.
static const int32_t gaCheatTabQuality[D2CHEAT_TAB_COUNT] = {
    (int32_t)eD2ItemQuality::QUALITY_UNIQUE, (int32_t)eD2ItemQuality::QUALITY_SET, (int32_t)eD2ItemQuality::QUALITY_RARE, (int32_t)eD2ItemQuality::QUALITY_MAGIC,
    (int32_t)eD2ItemQuality::QUALITY_NORMAL, (int32_t)eD2ItemQuality::QUALITY_SUPERIOR, (int32_t)eD2ItemQuality::QUALITY_LOW, (int32_t)eD2ItemQuality::QUALITY_NORMAL
};

// The colors the game shows the qualities in.
static const ImVec4 gaCheatTabColor[D2CHEAT_TAB_COUNT] = {
    ImVec4(0.78f, 0.68f, 0.45f, 1.0f), ImVec4(0.30f, 0.90f, 0.30f, 1.0f), ImVec4(1.00f, 1.00f, 0.40f, 1.0f), ImVec4(0.45f, 0.45f, 1.00f, 1.0f),
    ImVec4(1.00f, 1.00f, 1.00f, 1.0f), ImVec4(0.80f, 0.80f, 0.80f, 1.0f), ImVec4(0.60f, 0.60f, 0.60f, 1.0f), ImVec4(1.00f, 1.00f, 1.00f, 1.0f)
};

// A game string as plain text: the characters of ASCII, anything else a question mark.
static void CHEATMENU_WideToAscii(const uint16_t* pwszText, char* szOut, int32_t nOutSize) {
    int32_t n = 0;
    if (pwszText) {
        for (; pwszText[n] && n < nOutSize - 1; n++) {
            szOut[n] = pwszText[n] >= 0x20 && pwszText[n] < 0x7f ? (char)pwszText[n] : '?';
        }
    }

    szOut[n] = 0;
}

static char CHEATMENU_Lower(char c) {
    return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
}

// Whether szText holds szFilter, in any case. An empty filter holds in every text.
static BOOL CHEATMENU_Matches(const char* szText, const char* szFilter) {
    if (!szFilter[0]) {
        return TRUE;
    }

    for (; *szText; szText++) {
        int32_t i = 0;
        while (szFilter[i] && szText[i] && CHEATMENU_Lower(szText[i]) == CHEATMENU_Lower(szFilter[i])) {
            i++;
        }
        if (!szFilter[i]) {
            return TRUE;
        }
    }

    return FALSE;
}

// The name of a unique or set item's base item, from its code.
static void CHEATMENU_GetBaseItem(uint32_t dwItemCode, int32_t* pnClassId, char* szName, int32_t nNameSize) {
    int32_t nClassId = -1;
    D2ItemsTxt* pItemsTxt = D2Common::DATATBLS::ItemTbls::ConvertItemCodeToClassIdAndGetItemsTxtLine(dwItemCode, &nClassId);
    *pnClassId = pItemsTxt ? nClassId : -1;
    szName[0] = 0;
    if (pItemsTxt) {
        CHEATMENU_WideToAscii(D2Lang::StrTable::strtable::GetLocaleString(pItemsTxt->wNameStr), szName, nNameSize);
    }
}

// Reads the lists from the game's tables, the first time a window needs them.
static void CHEATMENU_BuildLists() {
    if (gbCheatListsBuilt) {
        return;
    }

    gbCheatListsBuilt = TRUE;
    D2ItemsTableStrc* pItemsTable = D2Common::DATATBLS::ItemTbls::TXT_Items_GetSize();
    for (int32_t i = 0; pItemsTable && i < pItemsTable->nSize && gnCheatBaseItems < D2CHEAT_MAX_BASE_ITEMS; i++) {
        D2ItemsTxt* pItemsTxt = D2Common::DATATBLS::ItemTbls::TXT_Items_GetLine(i);
        if (!pItemsTxt || !pItemsTxt->dwCode) {
            continue;
        }

        D2CheatEntryStrc* pEntry = &gaCheatBaseItems[gnCheatBaseItems];
        CHEATMENU_WideToAscii(D2Lang::StrTable::strtable::GetLocaleString(pItemsTxt->wNameStr), pEntry->szName, sizeof(pEntry->szName));
        if (!pEntry->szName[0]) {
            continue;
        }

        pEntry->nId = i;
        pEntry->nBaseClass = i;
        if (pItemsTxt >= pItemsTable->pWeapons && pItemsTxt < pItemsTable->pWeapons + pItemsTable->nWeaponsSize) {
            pEntry->nCategory = 0;
        } else if (pItemsTxt >= pItemsTable->pArmor && pItemsTxt < pItemsTable->pArmor + pItemsTable->nArmorSize) {
            pEntry->nCategory = 1;
        } else {
            pEntry->nCategory = 2;
        }

        snprintf(pEntry->szInfo, sizeof(pEntry->szInfo), "level %d", (int)pItemsTxt->nLevel);
        gnCheatBaseItems++;
    }

    D2DataTableTxtStrc* pTables = D2Common::ITEMS::Items::sgptDataTable;
    for (int32_t i = 0; i < pTables->nTxtUniqueItemsSize && gnCheatUniques < D2CHEAT_MAX_UNIQUES; i++) {
        D2UniqueItemsTxt* pUniqueTxt = &pTables->pTxtUniqueItems[i];
        if (!(pUniqueTxt->aFlagBytes[0] & 1) || !pUniqueTxt->dwItemCode) {
            continue;
        }

        D2CheatEntryStrc* pEntry = &gaCheatUniques[gnCheatUniques];
        CHEATMENU_WideToAscii(D2Lang::StrTable::strtable::GetLocaleString(pUniqueTxt->wNameStr), pEntry->szName, sizeof(pEntry->szName));
        char szBase[40];
        CHEATMENU_GetBaseItem(pUniqueTxt->dwItemCode, &pEntry->nBaseClass, szBase, sizeof(szBase));
        if (!pEntry->szName[0] || pEntry->nBaseClass < 0) {
            continue;
        }

        pEntry->nId = i;
        pEntry->nCategory = 0;
        snprintf(pEntry->szInfo, sizeof(pEntry->szInfo), "%s, level %d", szBase, (int)pUniqueTxt->lvl);
        gnCheatUniques++;
    }

    for (int32_t i = 0; i < pTables->nTxtSetItemsSize && gnCheatSets < D2CHEAT_MAX_SETS; i++) {
        D2SetItemsTxt* pSetItemTxt = &pTables->pTxtSetItems[i];
        if (!pSetItemTxt->dwItemCode) {
            continue;
        }

        D2CheatEntryStrc* pEntry = &gaCheatSets[gnCheatSets];
        CHEATMENU_WideToAscii(D2Lang::StrTable::strtable::GetLocaleString(pSetItemTxt->stringId), pEntry->szName, sizeof(pEntry->szName));
        char szBase[40];
        CHEATMENU_GetBaseItem(pSetItemTxt->dwItemCode, &pEntry->nBaseClass, szBase, sizeof(szBase));
        if (!pEntry->szName[0] || pEntry->nBaseClass < 0) {
            continue;
        }

        pEntry->nId = i;
        pEntry->nCategory = 0;
        snprintf(pEntry->szInfo, sizeof(pEntry->szInfo), "%s, level %d", szBase, (int)pSetItemTxt->lvl);
        gnCheatSets++;
    }

    for (int32_t i = 1; i < pTables->nTxtLevelsSize && gnCheatLevels < D2CHEAT_MAX_LEVELS; i++) {
        D2LevelsTxt* pLevelsTxt = D2Common::DATATBLS::LvlTbls::TXT_Levels_GetLine((eD2LevelId)i);
        if (!pLevelsTxt) {
            continue;
        }

        D2CheatEntryStrc* pEntry = &gaCheatLevels[gnCheatLevels];
        CHEATMENU_WideToAscii(pLevelsTxt->wszLevelName, pEntry->szName, sizeof(pEntry->szName));
        if (!pEntry->szName[0]) {
            strncpy(pEntry->szName, pLevelsTxt->LevelName, sizeof(pEntry->szName) - 1);
            pEntry->szName[sizeof(pEntry->szName) - 1] = 0;
        }
        if (!pEntry->szName[0]) {
            continue;
        }

        pEntry->nId = i;
        pEntry->nBaseClass = -1;
        pEntry->nCategory = (int32_t)D2Common::Drlg::GetActNoFromLevelNumber((eD2LevelId)i);
        if (pEntry->nCategory < 0 || pEntry->nCategory > 4) {
            continue;
        }

        snprintf(pEntry->szInfo, sizeof(pEntry->szInfo), "%d", i);
        gnCheatLevels++;
    }
}

// A single-player game with the player in the world; the cheats change the whole game.
static BOOL CHEATMENU_IsAvailable() {
    const eD2GSGameType eType = GAME::Game::CLIENT_GetD2GSGameType();
    return (eType == eD2GSGameType::GAMETYPE_SINGLEPLAYER || eType == eD2GSGameType::GAMETYPE_SINGLEPLAYER_UNCAPPED) && UNIT::Player::GetPlayerUnit_Net() != nullptr;
}

static int32_t CHEATMENU_GetPlayerLevel() {
    D2UnitStrc* pPlayer = UNIT::Player::GetPlayerUnit_Net();
    return pPlayer ? (int32_t)D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pPlayer, eD2UnitStat::UNITSTAT_level, 0) : 1;
}

static void CHEATMENU_DrawCharacterMenu() {
    if (!ImGui::BeginMenu("Character")) {
        return;
    }

    if (ImGui::MenuItem("Respec Character")) {
        D2Game::PLAYER::Player::COMMAND_respec();
    }

    if (ImGui::MenuItem("Set Level...")) {
        gnCheatPopupRequest = D2CHEAT_POPUP_SETLEVEL;
    }

    if (ImGui::MenuItem("Teleport to Level...")) {
        gnCheatPopupRequest = D2CHEAT_POPUP_TELEPORT;
    }

    if (ImGui::BeginMenu("Run Speed Bonus")) {
        int32_t nPercent = D2Game::PLAYER::Player::COMMAND_getRunSpeedBonus();
        ImGui::SetNextItemWidth(220.0f * ImGui::GetIO().FontGlobalScale);
        if (ImGui::SliderInt("##speed", &nPercent, 0, 300, nPercent ? "+%d%%" : "off")) {
            D2Game::PLAYER::Player::COMMAND_setRunSpeedBonus(nPercent);
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Unlimited: ")) {
        // The checkboxes keep the menu open, so several can be set at once.
        ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);
        if (ImGui::MenuItem("Life", nullptr, D2Game::PLAYER::Player::PLAYER_HasUnlimitedLife() != 0)) {
            D2Game::PLAYER::Player::COMMAND_toggleUnlimitedLife();
        }
        if (ImGui::MenuItem("Mana", nullptr, D2Game::PLAYER::Player::PLAYER_HasUnlimitedMana() != 0)) {
            D2Game::PLAYER::Player::COMMAND_toggleUnlimitedMana();
        }
        if (ImGui::MenuItem("Stamina", nullptr, D2Game::PLAYER::Player::PLAYER_HasUnlimitedStamina() != 0)) {
            D2Game::PLAYER::Player::COMMAND_toggleUnlimitedStamina();
        }
        ImGui::PopItemFlag();
        ImGui::EndMenu();
    }

    ImGui::EndMenu();
}

static void CHEATMENU_DrawItemsMenu() {
    if (!ImGui::BeginMenu("Items")) {
        return;
    }

    if (ImGui::MenuItem("Drop Item...")) {
        gnCheatPopupRequest = D2CHEAT_POPUP_DROPITEM;
    }

    ImGui::EndMenu();
}

static void CHEATMENU_DrawEmptyMenu(const char* szName) {
    if (ImGui::BeginMenu(szName)) {
        ImGui::MenuItem("(nothing yet)", nullptr, false, false);
        ImGui::EndMenu();
    }
}

static void CHEATMENU_DrawEnvironmentMenu() {
    if (!ImGui::BeginMenu("Environment")) {
        return;
    }

    if (ImGui::BeginMenu("Set Time of Day: ")) {
        const int32_t nCurrent = D2Common::Environment::DRLGENV_GetPeriodOfDayFromAct(GAME::Game::sgpDrlgAct, nullptr);
        for (int32_t i = 0; i < 4; ++i) {
            if (ImGui::MenuItem(gaszCheatPeriodName[i], nullptr, nCurrent == gaCheatPeriodOrder[i])) {
                D2Game::PLAYER::Player::COMMAND_setTimeOfDay(gaCheatPeriodOrder[i]);
            }
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Set Weather: ")) {
        const int32_t nCurrent = D2Client::Draw::Weather::WEATHER_GetCheatWeather();
        for (int32_t i = 0; i < 4; ++i) {
            if (ImGui::MenuItem(gaszCheatWeatherName[i], nullptr, nCurrent == i)) {
                D2Client::Draw::Weather::WEATHER_SetCheatWeather(i);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::EndMenu();
}

// The size of a window in screen pixels: the sizes are for the smallest text, and grow with it.
static ImVec2 CHEATMENU_Scaled(float fWidth, float fHeight) {
    const float fScale = ImGui::GetIO().FontGlobalScale;
    return ImVec2(fWidth * fScale, fHeight * fScale);
}

// Set Level: asks for a level, then respecs the character and sets it.
static void CHEATMENU_DrawSetLevelWindow() {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("Set Level", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        return;
    }

    ImGui::TextUnformatted("The character is respecced, and gets the life, mana, stamina,\nstat points and skill points of this level.");
    ImGui::SetNextItemWidth(160.0f * ImGui::GetIO().FontGlobalScale);
    ImGui::InputInt("Level", &gnCheatSetLevelValue);
    if (gnCheatSetLevelValue < 1) {
        gnCheatSetLevelValue = 1;
    }
    if (gnCheatSetLevelValue > 99) {
        gnCheatSetLevelValue = 99;
    }

    if (ImGui::Button("Set Level")) {
        D2Game::PLAYER::Player::COMMAND_setLevel(gnCheatSetLevelValue);
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

// Teleport to Level: the levels by act, with a search.
static void CHEATMENU_DrawTeleportWindow() {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(CHEATMENU_Scaled(420.0f, 480.0f), ImGuiCond_Appearing);
    if (!ImGui::BeginPopupModal("Teleport to Level", nullptr, ImGuiWindowFlags_NoResize)) {
        return;
    }

    CHEATMENU_BuildLists();
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##filter", "Search", gszCheatFilter, sizeof(gszCheatFilter));
    const float fFooter = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
    if (ImGui::BeginChild("##levels", ImVec2(0.0f, -fFooter), ImGuiChildFlags_Borders)) {
        for (int32_t nAct = 0; nAct < 5; ++nAct) {
            BOOL bAny = FALSE;
            for (int32_t i = 0; i < gnCheatLevels && !bAny; ++i) {
                bAny = gaCheatLevels[i].nCategory == nAct && CHEATMENU_Matches(gaCheatLevels[i].szName, gszCheatFilter);
            }
            if (!bAny) {
                continue;
            }

            if (gszCheatFilter[0]) {
                ImGui::SetNextItemOpen(true, ImGuiCond_Always);
            }
            if (!ImGui::CollapsingHeader(gaszCheatActName[nAct], gszCheatFilter[0] ? 0 : ImGuiTreeNodeFlags_DefaultOpen)) {
                continue;
            }

            for (int32_t i = 0; i < gnCheatLevels; ++i) {
                if (gaCheatLevels[i].nCategory != nAct || !CHEATMENU_Matches(gaCheatLevels[i].szName, gszCheatFilter)) {
                    continue;
                }

                ImGui::PushID(i);
                if (ImGui::Selectable(gaCheatLevels[i].szName, gnCheatTeleportSelected == gaCheatLevels[i].nId, ImGuiSelectableFlags_AllowDoubleClick)) {
                    gnCheatTeleportSelected = gaCheatLevels[i].nId;
                    if (ImGui::IsMouseDoubleClicked(0)) {
                        D2Game::PLAYER::Player::COMMAND_teleportToLevel(gnCheatTeleportSelected);
                        ImGui::CloseCurrentPopup();
                    }
                }
                ImGui::PopID();
            }
        }
    }
    ImGui::EndChild();

    ImGui::BeginDisabled(gnCheatTeleportSelected < 0);
    if (ImGui::Button("Teleport")) {
        D2Game::PLAYER::Player::COMMAND_teleportToLevel(gnCheatTeleportSelected);
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

// Drops the item selected in a tab of the Drop Item window at the player's feet.
static void CHEATMENU_DropSelected(const D2CheatEntryStrc* pEntry) {
    const int32_t nQuality = gaCheatTabQuality[gnCheatDropTab];
    const BOOL bNamed = gnCheatDropTab == D2CHEAT_TAB_UNIQUE || gnCheatDropTab == D2CHEAT_TAB_SET;
    D2Game::PLAYER::Player::COMMAND_dropItem(pEntry->nBaseClass, nQuality, bNamed ? pEntry->nId : -1, gnCheatDropItemLevel);
}

// Whether a base item is in the list of a tab: weapons and armor for the qualities of those, anything but those for Misc, and everything
// for the magic and rare qualities, which jewelry and charms have too.
static BOOL CHEATMENU_TabHasBaseItem(int32_t nTab, const D2CheatEntryStrc* pEntry) {
    if (nTab == D2CHEAT_TAB_MISC) {
        return pEntry->nCategory == 2;
    }
    if (nTab == D2CHEAT_TAB_RARE || nTab == D2CHEAT_TAB_MAGIC) {
        return TRUE;
    }

    return pEntry->nCategory != 2;
}

// Drop Item: a list of the items of a quality, picked by name and colored as the game shows the quality. Double-click, or Drop, drops the
// item. The window stays open to drop more.
static void CHEATMENU_DrawDropItemWindow() {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(CHEATMENU_Scaled(640.0f, 520.0f), ImGuiCond_Appearing);
    if (!ImGui::BeginPopupModal("Drop Item", nullptr, ImGuiWindowFlags_NoResize)) {
        return;
    }

    CHEATMENU_BuildLists();
    if (ImGui::BeginTabBar("##quality")) {
        for (int32_t nTab = 0; nTab < D2CHEAT_TAB_COUNT; ++nTab) {
            if (ImGui::BeginTabItem(gaszCheatTabName[nTab])) {
                if (gnCheatDropTab != nTab) {
                    gnCheatDropTab = nTab;
                    gnCheatDropSelected = -1;
                }
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }

    const BOOL bNamed = gnCheatDropTab == D2CHEAT_TAB_UNIQUE || gnCheatDropTab == D2CHEAT_TAB_SET;
    const D2CheatEntryStrc* aEntries = gnCheatDropTab == D2CHEAT_TAB_UNIQUE ? gaCheatUniques : (gnCheatDropTab == D2CHEAT_TAB_SET ? gaCheatSets : gaCheatBaseItems);
    const int32_t nEntries = gnCheatDropTab == D2CHEAT_TAB_UNIQUE ? gnCheatUniques : (gnCheatDropTab == D2CHEAT_TAB_SET ? gnCheatSets : gnCheatBaseItems);

    ImGui::SetNextItemWidth(CHEATMENU_Scaled(260.0f, 0.0f).x);
    ImGui::InputTextWithHint("##filter", "Search", gszCheatFilter, sizeof(gszCheatFilter));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(CHEATMENU_Scaled(120.0f, 0.0f).x);
    ImGui::InputInt("Item level", &gnCheatDropItemLevel);
    if (gnCheatDropItemLevel < 1) {
        gnCheatDropItemLevel = 1;
    }
    if (gnCheatDropItemLevel > 99) {
        gnCheatDropItemLevel = 99;
    }

    const float fFooter = ImGui::GetFrameHeightWithSpacing() * 2.0f + ImGui::GetStyle().ItemSpacing.y;
    if (ImGui::BeginChild("##items", ImVec2(0.0f, -fFooter), ImGuiChildFlags_Borders)) {
        ImGui::PushStyleColor(ImGuiCol_Text, gaCheatTabColor[gnCheatDropTab]);
        for (int32_t i = 0; i < nEntries; ++i) {
            const D2CheatEntryStrc* pEntry = &aEntries[i];
            if ((!bNamed && !CHEATMENU_TabHasBaseItem(gnCheatDropTab, pEntry)) || !CHEATMENU_Matches(pEntry->szName, gszCheatFilter)) {
                continue;
            }

            ImGui::PushID(i);
            if (ImGui::Selectable(pEntry->szName, gnCheatDropSelected == i, ImGuiSelectableFlags_AllowDoubleClick)) {
                gnCheatDropSelected = i;
                if (ImGui::IsMouseDoubleClicked(0)) {
                    CHEATMENU_DropSelected(pEntry);
                }
            }
            ImGui::SameLine(CHEATMENU_Scaled(300.0f, 0.0f).x);
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
            ImGui::TextUnformatted(pEntry->szInfo);
            ImGui::PopStyleColor();
            ImGui::PopID();
        }
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();

    const D2CheatEntryStrc* pSelected = gnCheatDropSelected >= 0 && gnCheatDropSelected < nEntries ? &aEntries[gnCheatDropSelected] : nullptr;
    ImGui::TextUnformatted(pSelected ? pSelected->szName : "Pick an item");
    ImGui::BeginDisabled(!pSelected);
    if (ImGui::Button("Drop")) {
        CHEATMENU_DropSelected(pSelected);
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Close")) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

// Opens the window the menu asked for, and draws the ones that are open. They are drawn outside the menu bar, so that the menu's popups
// do not hold them.
static void CHEATMENU_DrawWindows() {
    if (gnCheatPopupRequest == D2CHEAT_POPUP_SETLEVEL) {
        gnCheatSetLevelValue = CHEATMENU_GetPlayerLevel();
        ImGui::OpenPopup("Set Level");
    } else if (gnCheatPopupRequest == D2CHEAT_POPUP_TELEPORT) {
        gszCheatFilter[0] = 0;
        gnCheatTeleportSelected = -1;
        ImGui::OpenPopup("Teleport to Level");
    } else if (gnCheatPopupRequest == D2CHEAT_POPUP_DROPITEM) {
        gszCheatFilter[0] = 0;
        gnCheatDropSelected = -1;
        ImGui::OpenPopup("Drop Item");
    }

    gnCheatPopupRequest = D2CHEAT_POPUP_NONE;
    CHEATMENU_DrawSetLevelWindow();
    CHEATMENU_DrawTeleportWindow();
    CHEATMENU_DrawDropItemWindow();
}

// The overlay draw hook: called by the renderer between the start and the end of its ImGui frame.
static void __stdcall CHEATMENU_Draw() {
    if (!gbCheatMenuOpen) {
        return;
    }

    if (!CHEATMENU_IsAvailable()) {
        gbCheatMenuOpen = FALSE;  // left the game, or into a multiplayer one
        D2gfx::D2GFX::D2GFX_SetOverlayCursorHook(nullptr);
        return;
    }

    if (ImGui::BeginMainMenuBar()) {
        CHEATMENU_DrawCharacterMenu();
        CHEATMENU_DrawItemsMenu();
        CHEATMENU_DrawEmptyMenu("Monsters");
        CHEATMENU_DrawEnvironmentMenu();
        ImGui::EndMainMenuBar();
    }

    CHEATMENU_DrawWindows();
}

BOOL __stdcall CHEATMENU_Toggle() {
    if (!gbCheatMenuHooked) {
        gbCheatMenuHooked = TRUE;
        D2gfx::D2GFX::D2GFX_SetOverlayDrawHook(&CHEATMENU_Draw);
    }

    gbCheatMenuOpen = !gbCheatMenuOpen;
    // While the menu is up the cursor is drawn over it, by the renderer, after the menu.
    D2gfx::D2GFX::D2GFX_SetOverlayCursorHook(gbCheatMenuOpen ? &Cursor::DrawCursor : nullptr);
    return gbCheatMenuOpen;
}

#else

BOOL __stdcall CHEATMENU_Toggle() {
    return FALSE;
}

#endif

}  // namespace D2Client::UI::CheatMenu
