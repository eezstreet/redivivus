// The cheat menu (/cheats). See CheatMenu.h.
#include "Source/D2Client/UI/CheatMenu.h"
#include "Source/D2Client/Engine/Cursor.h"
#include "Source/D2Client/Game/Env.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Game/D2Game.h"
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

// The periods of the day in the order of the menu, with the period number of the game's time of day (0 day, 1 dusk, 2 night, 3 dawn).
static const char* const gaszCheatPeriodName[4] = { "Dawn", "Day", "Dusk", "Night" };
static const int32_t gaCheatPeriodOrder[4] = { 3, 0, 1, 2 };

// The weather in the order of the menu, with the value of WEATHER_SetCheatWeather.
static const char* const gaszCheatWeatherName[4] = { "Level default", "Clear", "Rain", "Snow" };

// A single-player game with the player in the world; the cheats change the whole game.
static BOOL CHEATMENU_IsAvailable() {
    const eD2GSGameType eType = GAME::Game::CLIENT_GetD2GSGameType();
    return (eType == eD2GSGameType::GAMETYPE_SINGLEPLAYER || eType == eD2GSGameType::GAMETYPE_SINGLEPLAYER_UNCAPPED) && UNIT::Player::GetPlayerUnit_Net() != nullptr;
}

static void CHEATMENU_DrawCharacterMenu() {
    if (!ImGui::BeginMenu("Character")) {
        return;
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
        bool bStamina = D2Game::PLAYER::Player::PLAYER_HasUnlimitedStamina() != 0;
        if (ImGui::MenuItem("Stamina", nullptr, bStamina)) {
            D2Game::PLAYER::Player::COMMAND_toggleUnlimitedStamina();
        }
        ImGui::PopItemFlag();
        ImGui::EndMenu();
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
        CHEATMENU_DrawEmptyMenu("Items");
        CHEATMENU_DrawEmptyMenu("Monsters");
        CHEATMENU_DrawEnvironmentMenu();
        ImGui::EndMainMenuBar();
    }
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
