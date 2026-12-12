/**
 * Auto-generated global data definitions
 * Binary: Game.exe
 */

#include "Source/globals/globals.h"
#include "Source/D2Game/D2Game.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Game/Monster/Ai/AI.h"
#include "Source/D2Game/Monster/MonsterMode.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Game/Event/Dispatch/Monster.h"
#include "Source/D2Game/Items/ItemMode.h"
#include "Source/D2Game/Monster/Monsters.h"
#include "Source/D2Game/Objects/ObjectsMode.h"
#include "Source/D2Game/Player/PlayerModes.h"
#include "Source/D2Game/Player/PlayerTrade.h"


// =============================================================================
// Initialized scalars
// =============================================================================


namespace D2Common::Drlg::Maze {

} // namespace D2Common::Drlg::Maze

namespace Fog::BitBuffer {

} // namespace Fog::BitBuffer

namespace Storm::Source::SLog {

} // namespace Storm::Source::SLog

namespace Storm::_3rdparty::zlib::deflate {

} // namespace Storm::_3rdparty::zlib::deflate

namespace D2Launch::CharSel {

} // namespace D2Launch::CharSel

namespace D2Common::DATATBLS::LvlTbls {

} // namespace D2Common::DATATBLS::LvlTbls

namespace D2Client::ClientModeInGame {

} // namespace D2Client::ClientModeInGame

namespace D2Client::UI::Draw {

} // namespace D2Client::UI::Draw

namespace D2Client::UI::Inv {

} // namespace D2Client::UI::Inv

namespace D2Client::Warden::NWardenClient {

} // namespace D2Client::Warden::NWardenClient

namespace D2Client::Warden {

} // namespace D2Client::Warden

namespace D2Client::UI {

} // namespace D2Client::UI

namespace D2Client::UI::Button::ButtonImplementation {

} // namespace D2Client::UI::Button::ButtonImplementation

namespace D2Client::UI::Button::ButtonWrapper {

} // namespace D2Client::UI::Button::ButtonWrapper

namespace D2Client::UI::Editbox::EditBoxImplementation {

} // namespace D2Client::UI::Editbox::EditBoxImplementation

namespace D2Client::UI::Editbox::EditBoxWrapper {

} // namespace D2Client::UI::Editbox::EditBoxWrapper

namespace D2Client::UI::Spinner::SpinnerImplementation {

} // namespace D2Client::UI::Spinner::SpinnerImplementation

namespace D2Client::UI::Spinner::SpinnerWrapper {

} // namespace D2Client::UI::Spinner::SpinnerWrapper

namespace D2Client::UI::ListBox::ListBoxWrapper {

} // namespace D2Client::UI::ListBox::ListBoxWrapper

namespace D2Client::UI::ListBox::ListBoxImplementation {

} // namespace D2Client::UI::ListBox::ListBoxImplementation

namespace D2gfx::D2GFX {

} // namespace D2gfx::D2GFX

namespace D2Sound::Sound {

} // namespace D2Sound::Sound

namespace Bnclient::BnSend {

} // namespace Bnclient::BnSend

namespace Bnclient::_net_sid {

} // namespace Bnclient::_net_sid

namespace D2Lang::StrTable::strtable {

} // namespace D2Lang::StrTable::strtable

namespace D2Game::GAME::Event::Dispatch {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

D2TimerTypeMethodsStrc pTimerMethods = {
    /* .fpFunctionByType = */ {
        nullptr,
        nullptr,
        nullptr,
        &D2Game::ITEMS::ItemMode::ITEMMODE_ReplenishItem,
        &D2Game::ITEMS::ItemMode::ITEMMODE_NullSub,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        &D2Game::ITEMS::ItemMode::ITEMMODE_RemoveExpiredStatLists,
        nullptr,
        nullptr
    }
}; D2_GLOBAL_GUARD(pTimerMethods, "D2Game::GAME::Event::Dispatch::pTimerMethods");

} // namespace D2Game::GAME::Event::Dispatch

namespace D2Game::PLAYER::PlayerModes {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

D2PlayerModeFnPairStrc gaPlayerModeMoveFuncs[20] = {
    {
        /* .pfnMoveToLocation = */ nullptr,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_Death
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_SetIdleMode,
        /* .pfnStartMode = */ nullptr
    },
    {
        /* .pfnMoveToLocation = */ (PFN_PlayerModeMoveFn)&D2Game::PLAYER::PlayerModes::PLRMODES_SetMoveTargetPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_SetTargetAndStartPath
    },
    {
        /* .pfnMoveToLocation = */ (PFN_PlayerModeMoveFn)&D2Game::PLAYER::PlayerModes::PLRMODES_SetMoveTargetPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_SetTargetAndStartPath
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_ChangeAnimModeAndResetSkill,
        /* .pfnStartMode = */ nullptr
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_SetIdleMode,
        /* .pfnStartMode = */ nullptr
    },
    {
        /* .pfnMoveToLocation = */ (PFN_PlayerModeMoveFn)&D2Game::PLAYER::PlayerModes::PLRMODES_SetMoveTargetPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_SetTargetAndStartPath
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartModeWithTarget,
        /* .pfnStartMode = */ nullptr
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_HandlePlayerDeath,
        /* .pfnStartMode = */ nullptr
    },
    {
        /* .pfnMoveToLocation = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_StartCastAtEntity
    },
    {
        /* .pfnMoveToLocation = */ (PFN_PlayerModeMoveFn)&D2Game::PLAYER::PlayerModes::PLRMODES_SetMoveTargetPosition,
        /* .pfnStartMode = */ &D2Game::PLAYER::PlayerModes::PLRMODES_SetTargetAndStartPath
    }
}; D2_GLOBAL_GUARD(gaPlayerModeMoveFuncs, "D2Game::PLAYER::PlayerModes::gaPlayerModeMoveFuncs");

} // namespace D2Game::PLAYER::PlayerModes

namespace D2Game::GAME::Event::Dispatch::Player {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

D2TimerTypeMethodsExStrc pTimerMethods = {
    /* .fpFunctionExByType = */ {
        (fpTimerFunctionEx)&D2Game::PLAYER::PlayerModes::PLRMODES_ProcessPlayerMode,
        (fpTimerFunctionEx)&D2Game::PLAYER::PlayerModes::PLRMODES_OnModeComplete,
        nullptr,
        (fpTimerFunctionEx)&D2Game::PLAYER::PlayerModes::PLRMODES_PeriodicStatRegen,
        nullptr,
        (fpTimerFunctionEx)&D2Game::SKILLS::SkillsServer::SKILLS_DispatchStateActiveFunc,
        (fpTimerFunctionEx)&D2Game::PLAYER::PlayerModes::HoverTextEvent,
        nullptr,
        (fpTimerFunctionEx)&D2Game::SKILLS::SkillsServer::SKILLS_PeriodicSkillsCallback,
        (fpTimerFunctionEx)&D2Game::SKILLS::SkillsServer::SKILLS_PeriodicStatsCallback,
        nullptr,
        (fpTimerFunctionEx)&D2Game::PLAYER::PlayerModes::PLRMODES_BroadcastAllyAndPartyInfo,
        (fpTimerFunctionEx)&D2Game::PLAYER::PlayerModes::PLRMODES_RemoveExpiredStatLists,
        (fpTimerFunctionEx)&D2Game::PLAYER::PlayerTrade::PLRTRADE_ProcessTradeStateTick,
        nullptr
    }
}; D2_GLOBAL_GUARD(pTimerMethods, "D2Game::GAME::Event::Dispatch::Player::pTimerMethods");

} // namespace D2Game::GAME::Event::Dispatch::Player

namespace D2Game::Objects::ObjectsMode {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

D2ShrinesTableEntryStrc OBJECTSHRINEFUNCTION[24] = {
    {
        /* .fpShrineHandler = */ nullptr,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_RefillFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_HealthBoostFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_ManaBoostFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_HealthExchangeFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_ManaExchangeFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_StatBoostFunction,
        /* .eStat = */ eD2UnitStat::UNITSTAT_skill_armor_percent,
        /* .nState = */ eD2States::STATE_shrine_armor
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_CombatBoostFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_shrine_combat
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_StatBoostFunction,
        /* .eStat = */ eD2UnitStat::UNITSTAT_fireresist,
        /* .nState = */ eD2States::STATE_shrine_resist_fire
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_StatBoostFunction,
        /* .eStat = */ eD2UnitStat::UNITSTAT_coldresist,
        /* .nState = */ eD2States::STATE_shrine_resist_cold
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_StatBoostFunction,
        /* .eStat = */ eD2UnitStat::UNITSTAT_lightresist,
        /* .nState = */ eD2States::STATE_shrine_resist_lightning
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_StatBoostFunction,
        /* .eStat = */ eD2UnitStat::UNITSTAT_poisonresist,
        /* .nState = */ eD2States::STATE_shrine_resist_poison
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_SkillBoostFunction,
        /* .eStat = */ eD2UnitStat::UNITSTAT_maxstamina,
        /* .nState = */ eD2States::STATE_shrine_skill
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_StatBoostFunction,
        /* .eStat = */ eD2UnitStat::UNITSTAT_manarecoverybonus,
        /* .nState = */ eD2States::STATE_shrine_mana_regen
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_StaminaBoostFunction,
        /* .eStat = */ eD2UnitStat::UNITSTAT_skill_staminapercent,
        /* .nState = */ eD2States::STATE_shrine_stamina
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_StatBoostFunction,
        /* .eStat = */ eD2UnitStat::UNITSTAT_item_addexperience,
        /* .nState = */ eD2States::STATE_shrine_experience
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_ShrineOfEnirhsFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_PortalShrineFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_GemShrineFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_StormShrineFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_WarpingShrineFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_ExplodingShrineFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ &D2Game::Objects::ObjectsMode::Shrines_PoisonShrineFunction,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    },
    {
        /* .fpShrineHandler = */ nullptr,
        /* .eStat = */ (eD2UnitStat)-1,
        /* .nState = */ eD2States::STATE_none
    }
}; D2_GLOBAL_GUARD(OBJECTSHRINEFUNCTION, "D2Game::Objects::ObjectsMode::OBJECTSHRINEFUNCTION");

} // namespace D2Game::Objects::ObjectsMode

namespace D2Game::GAME::Event::Dispatch::Object {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

D2TimerTypeMethodsStrc pTimerMethods = {
    /* .fpFunctionByType = */ {
        &D2Game::Objects::ObjectsMode::OBJMODE_UpdateTrapObject,
        &D2Game::Objects::ObjectsMode::OBJMODE_OpenObject,
        &D2Game::Objects::ObjectsMode::OBJMODE_UpdateFillProgress,
        &D2Game::Objects::ObjectsMode::OBJMODE_UpdateProximityStateMachine,
        &D2Game::Objects::ObjectsMode::OBJMODE_DispatchChestType,
        &D2Game::Objects::ObjectsMode::OBJMODE_DeactivateShrine,
        &D2Game::Objects::ObjectsMode::OBJMODE_UpdateHoverTextExpiry,
        &D2Game::Objects::ObjectsMode::QUEST_DispatchObjectActivation,
        &D2Game::Objects::ObjectsMode::OBJMODE_UpdateDayNightState,
        &D2Game::Objects::ObjectsMode::KillUnit,
        &D2Game::Objects::ObjectsMode::OBJMODE_RollChestLoot,
        &D2Game::Objects::ObjectsMode::OBJMODE_CreateRedPortal,
        nullptr,
        nullptr,
        nullptr
    }
}; D2_GLOBAL_GUARD(pTimerMethods, "D2Game::GAME::Event::Dispatch::Object::pTimerMethods");

} // namespace D2Game::GAME::Event::Dispatch::Object

namespace D2Game::GAME::Event::Dispatch::Monster {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

D2TimerTypeMethodsExStrc pTimerMethods = {
    /* .fpFunctionExByType = */ {
        (fpTimerFunctionEx)&D2Game::Monster::MonsterMode::MONMODE_EventModeUpdate,
        (fpTimerFunctionEx)&D2Game::Monster::MonsterMode::MONMODE_EventEndAnimation,
        (fpTimerFunctionEx)&D2Game::Monster::AI::MONSTERAI_ExecuteAiFunction,
        (fpTimerFunctionEx)&D2Game::Monster::MonsterMode::RegenAndPsnDecreaser,
        nullptr,
        (fpTimerFunctionEx)&D2Game::SKILLS::SkillsServer::SKILLS_DispatchStateActiveFunc,
        (fpTimerFunctionEx)&D2Game::GAME::Event::Dispatch::Monster::MONMODE_UpdateHoverTextExpiry,
        (fpTimerFunctionEx)&D2Game::Monsters::MONSTER_DispatchUModEvent,
        (fpTimerFunctionEx)&D2Game::SKILLS::SkillsServer::SKILLS_PeriodicSkillsCallback,
        (fpTimerFunctionEx)&D2Game::SKILLS::SkillsServer::SKILLS_PeriodicStatsCallback,
        (fpTimerFunctionEx)&D2Game::GAME::Event::Dispatch::Monster::AI_ClearSwitchAiTargetParamsCallback,
        nullptr,
        (fpTimerFunctionEx)&D2Game::GAME::Event::Dispatch::Monster::RemoveStatListFromUnit,
        nullptr,
        nullptr
    }
}; D2_GLOBAL_GUARD(pTimerMethods, "D2Game::GAME::Event::Dispatch::Monster::pTimerMethods");


} // namespace D2Game::GAME::Event::Dispatch::Monster

namespace D2Game {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

D2MonsterEquipEntryStrc gaMonsterEquipTable[4][3] = {
    {
        {
            /* .szItemCode = */ { 'b', 's', 'd', ' ' },
            /* .dwBodyLocAndFlag = */ 0x104
        },
        {
            /* .szItemCode = */ { 't', 'a', 'x', ' ' },
            /* .dwBodyLocAndFlag = */ 0x104
        },
        {
            /* .szItemCode = */ { 'v', 'o', 'u', ' ' },
            /* .dwBodyLocAndFlag = */ 0x104
        }
    },
    {
        {
            /* .szItemCode = */ { 't', 'o', 'w', ' ' },
            /* .dwBodyLocAndFlag = */ 0x105
        },
        {
            /* .szItemCode = */ { 't', 'a', 'x', ' ' },
            /* .dwBodyLocAndFlag = */ 0x105
        },
        {
            /* .szItemCode = */ { 'r', 'i', 'n', ' ' },
            /* .dwBodyLocAndFlag = */ 0x106
        }
    },
    {
        {
            /* .szItemCode = */ { 'f', 'l', 'd', ' ' },
            /* .dwBodyLocAndFlag = */ 0x103
        },
        {
            /* .szItemCode = */ { 'h', 'g', 'l', ' ' },
            /* .dwBodyLocAndFlag = */ 0x10a
        },
        {
            /* .szItemCode = */ { 'f', 'l', 'd', ' ' },
            /* .dwBodyLocAndFlag = */ 0x103
        }
    },
    {
        {
            /* .szItemCode = */ { 'h', 'b', 't', ' ' },
            /* .dwBodyLocAndFlag = */ 0x109
        },
        {
            /* .szItemCode = */ { 'h', 'b', 't', ' ' },
            /* .dwBodyLocAndFlag = */ 0x109
        },
        {
            /* .szItemCode = */ { 'c', 'r', 'n', ' ' },
            /* .dwBodyLocAndFlag = */ 0x101
        }
    }
}; D2_GLOBAL_GUARD(gaMonsterEquipTable, "D2Game::gaMonsterEquipTable");

// =============================================================================
// Initialized scalars
// =============================================================================

uint8_t gbQuestReconnectMode = 0x1; D2_GLOBAL_GUARD(gbQuestReconnectMode, "D2Game::gbQuestReconnectMode");

} // namespace D2Game

namespace D2CMP::SRC::CelCmp {

} // namespace D2CMP::SRC::CelCmp

namespace D2Common::Chat::Ignorelist::ChatIgnoreList {

} // namespace D2Common::Chat::Ignorelist::ChatIgnoreList

namespace D2Common::Chat::Ignorelist::IgnoreList {

} // namespace D2Common::Chat::Ignorelist::IgnoreList

namespace D2Common::Drlg::OutSiege {

} // namespace D2Common::Drlg::OutSiege

namespace D2Common::Drlg::Outdoors {

} // namespace D2Common::Drlg::Outdoors

namespace D2Common::Drlg::OutJung {

} // namespace D2Common::Drlg::OutJung

namespace D2Common::Drlg {

} // namespace D2Common::Drlg

namespace Define_the_symbol__ATL_MIXED {

} // namespace Define_the_symbol__ATL_MIXED

namespace Storm::Source {

} // namespace Storm::Source

namespace Fog::_3rdparty::crashy {

} // namespace Fog::_3rdparty::crashy

namespace Fog::Source::SSComp {

} // namespace Fog::Source::SSComp

namespace Storm::Source::SFile {

} // namespace Storm::Source::SFile

namespace Class::FILEREC {

} // namespace Class::FILEREC

namespace Class::EVENTREC {

} // namespace Class::EVENTREC

namespace Class::REQUEST {

} // namespace Class::REQUEST

namespace Class::AUDIOSTREAM {

} // namespace Class::AUDIOSTREAM

namespace Storm::Source::SErr {

} // namespace Storm::Source::SErr

namespace Class::HANDLER {

} // namespace Class::HANDLER

namespace D2Launch::MainMenus {

} // namespace D2Launch::MainMenus

namespace D2Client::GAME::Game {

} // namespace D2Client::GAME::Game

namespace D2Client {

} // namespace D2Client

namespace D2Client::GAME::Record {

} // namespace D2Client::GAME::Record

namespace D2Client::_Message {

} // namespace D2Client::_Message

namespace D2Client::Engine {

} // namespace D2Client::Engine

namespace D2Client::UI::ui {

} // namespace D2Client::UI::ui

namespace D2Client::GAME::SCmd {

} // namespace D2Client::GAME::SCmd

namespace D2Client::Draw::LightMap {

} // namespace D2Client::Draw::LightMap

namespace D2Client::GAME::Rendering {

} // namespace D2Client::GAME::Rendering

namespace D2Client::UI::Panel {

} // namespace D2Client::UI::Panel

namespace D2Client::UI::Party {

} // namespace D2Client::UI::Party

namespace D2Client::UI::QuestLog {

} // namespace D2Client::UI::QuestLog

namespace D2Client::UI::npcmenu {

} // namespace D2Client::UI::npcmenu

namespace D2Client::Sound {

} // namespace D2Client::Sound

namespace D2Client::UI::UseItem {

} // namespace D2Client::UI::UseItem

namespace D2Client::UNIT::UnitSnd {

} // namespace D2Client::UNIT::UnitSnd

namespace D2Client::UI::SkillDesc {

} // namespace D2Client::UI::SkillDesc

namespace D2Lang::Unicode::UNISYS {

} // namespace D2Lang::Unicode::UNISYS

namespace D2Net::SRC::Client {

} // namespace D2Net::SRC::Client

namespace D2Game::PLAYER::PlayerSave {

// =============================================================================
// Initialized scalars
// =============================================================================

BOOL gbSaveFileWritingEnabled = 0x1; D2_GLOBAL_GUARD(gbSaveFileWritingEnabled, "D2Game::PLAYER::PlayerSave::gbSaveFileWritingEnabled");

} // namespace D2Game::PLAYER::PlayerSave







namespace D2Game::Quests::QUESTS::A1Q1 {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

} // namespace D2Game::Quests::QUESTS::A1Q1

namespace D2Game::Quests::QUESTS::A1Q2 {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

} // namespace D2Game::Quests::QUESTS::A1Q2

namespace D2Game::Quests::QUESTS::A1Q3 {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

} // namespace D2Game::Quests::QUESTS::A1Q3

namespace D2Game::Quests::QUESTS::A1Q4 {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

} // namespace D2Game::Quests::QUESTS::A1Q4

namespace D2Game::Quests::QUESTS::A1Q5 {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================


} // namespace D2Game::Quests::QUESTS::A1Q5

namespace D2Game::Quests::QUESTS::A1Q6 {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

} // namespace D2Game::Quests::QUESTS::A1Q6










namespace D2Game::Monster::Create {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================


} // namespace D2Game::Monster::Create













namespace D2Game::SKILLS::SkillNec {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

uint8_t gaSkeletonComponentsByMasteryLvl[11][9] = {
    {},
    {},
    {
        0x0,
        0x1,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x1
    },
    {
        0x0,
        0x1,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x1,
        0x1
    },
    {
        0x1,
        0x1,
        0x0,
        0x0,
        0x0,
        0x0,
        0x1,
        0x1,
        0x2
    },
    {
        0x1,
        0x1,
        0x0,
        0x0,
        0x0,
        0x0,
        0x1,
        0x1,
        0x2
    },
    {
        0x1,
        0x1,
        0x1,
        0x0,
        0x0,
        0x1,
        0x1,
        0x1,
        0x3
    },
    {
        0x2,
        0x2,
        0x1,
        0x0,
        0x0,
        0x1,
        0x1,
        0x1,
        0x3
    },
    {
        0x2,
        0x2,
        0x1,
        0x0,
        0x0,
        0x1,
        0x1,
        0x2,
        0x4
    },
    {
        0x2,
        0x3,
        0x1,
        0x0,
        0x0,
        0x1,
        0x2,
        0x2,
        0x4
    },
    {
        0x2,
        0x3,
        0x1,
        0x0,
        0x0,
        0x1,
        0x2,
        0x2,
        0x4
    }
}; D2_GLOBAL_GUARD(gaSkeletonComponentsByMasteryLvl, "D2Game::SKILLS::SkillNec::gaSkeletonComponentsByMasteryLvl");

} // namespace D2Game::SKILLS::SkillNec

namespace D2CMP::SRC::CelCmp::CELLIST {

} // namespace D2CMP::SRC::CelCmp::CELLIST

namespace D2CMP {

} // namespace D2CMP

namespace D2CMP::Draw {

} // namespace D2CMP::Draw

namespace D2Common::Chat::Ignorelist::MappingEntryNode {

} // namespace D2Common::Chat::Ignorelist::MappingEntryNode

namespace D2Common::Chat::Ignorelist::StringEntryNode {

} // namespace D2Common::Chat::Ignorelist::StringEntryNode

namespace D2Common {

} // namespace D2Common

namespace D2Common::Chat::Ignorelist {

} // namespace D2Common::Chat::Ignorelist

namespace D2Common::DUNGEON::Dungeon {

} // namespace D2Common::DUNGEON::Dungeon

namespace D2Common::Environment {

} // namespace D2Common::Environment

namespace D2Common::Units {

} // namespace D2Common::Units

namespace D2Common::Monsters::MONSTERS {

} // namespace D2Common::Monsters::MONSTERS

namespace D2Common::Merc {

} // namespace D2Common::Merc

namespace D2Common::DATATBLS::OverlayTbls {

} // namespace D2Common::DATATBLS::OverlayTbls

namespace D2Common::Drlg::DrlgGrid {

} // namespace D2Common::Drlg::DrlgGrid

namespace Fog::Src {

} // namespace Fog::Src

namespace D2Gdi::Renderer::Windowed {

} // namespace D2Gdi::Renderer::Windowed

namespace D2Launch::Launcher {

} // namespace D2Launch::Launcher

namespace D2Multi::OOGUtilities {

} // namespace D2Multi::OOGUtilities

namespace D2Client::Lng {

} // namespace D2Client::Lng

namespace D2Client::UI::Dialog {

} // namespace D2Client::UI::Dialog

namespace D2Client::UI::SpellSel {

} // namespace D2Client::UI::SpellSel

namespace D2Client::UNIT::CUnit {

} // namespace D2Client::UNIT::CUnit

namespace D2Client::Cursor {

} // namespace D2Client::Cursor

namespace D2Client::Engine::Gfx {

} // namespace D2Client::Engine::Gfx

namespace D2Client::UNIT::Monster {

} // namespace D2Client::UNIT::Monster

namespace D2Client::UI::Trade {

} // namespace D2Client::UI::Trade

namespace D2Client::UNIT::Object {

} // namespace D2Client::UNIT::Object

namespace D2Client::GAME::Sound {

} // namespace D2Client::GAME::Sound

namespace D2gfx {

} // namespace D2gfx

namespace D2Win::D2GFX {

} // namespace D2Win::D2GFX

namespace D2Win::Src::D2WinMain {

} // namespace D2Win::Src::D2WinMain

namespace D2Win::Src::D2WinButton {

} // namespace D2Win::Src::D2WinButton

namespace D2Win::Src::D2WinArchive {

} // namespace D2Win::Src::D2WinArchive

namespace D2Win::Src::D2WinTextBox {

} // namespace D2Win::Src::D2WinTextBox

namespace D2Sound {

} // namespace D2Sound

namespace D2Sound::Src::D2SoundFast {

} // namespace D2Sound::Src::D2SoundFast

namespace Bnclient::Bnet {

} // namespace Bnclient::Bnet

namespace Bnclient::BnDownload {

} // namespace Bnclient::BnDownload

namespace Bnclient {

} // namespace Bnclient

namespace D2Net::Game::Server {

} // namespace D2Net::Game::Server

namespace D2Game::UNIT::SUNITNPC {

// =============================================================================
// Initialized scalars
// =============================================================================

uint32_t gptItemCodeArmor = 0; D2_GLOBAL_GUARD(gptItemCodeArmor, "D2Game::UNIT::SUNITNPC::gptItemCodeArmor");

} // namespace D2Game::UNIT::SUNITNPC

namespace D2Game::UNIT::sunitproxy {

// =============================================================================
// Initialized scalars
// =============================================================================

uint32_t gptItemCodeSwordType = 0; D2_GLOBAL_GUARD(gptItemCodeSwordType, "D2Game::UNIT::sunitproxy::gptItemCodeSwordType");

} // namespace D2Game::UNIT::sunitproxy

namespace D2Game::GAME::Clients {

// =============================================================================
// Initialized scalars
// =============================================================================

int gQServerClientTablesInitialized = 0; D2_GLOBAL_GUARD(gQServerClientTablesInitialized, "D2Game::GAME::Clients::gQServerClientTablesInitialized");

} // namespace D2Game::GAME::Clients

namespace D2Game::Quests::QUESTS {

// =============================================================================
// Initialized scalars
// =============================================================================

BOOL DEBUGPRINT = 0; D2_GLOBAL_GUARD(DEBUGPRINT, "D2Game::Quests::QUESTS::DEBUGPRINT");

} // namespace D2Game::Quests::QUESTS

namespace D2Common::DATATBLS::MonsterTbls {

} // namespace D2Common::DATATBLS::MonsterTbls

namespace D2Common::Logging {

} // namespace D2Common::Logging

namespace D2Common::DATATBLS::TokTbls {

} // namespace D2Common::DATATBLS::TokTbls

namespace Fog::Debug {

} // namespace Fog::Debug
