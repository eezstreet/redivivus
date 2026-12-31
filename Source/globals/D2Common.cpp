/**
 * Auto-generated global data definitions
 * Binary: Game.exe
 */

#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/Chat/Ignorelist/IgnoreList.h"
#include "Source/D2Common/Drlg/DrlgGrid.h"

namespace Storm::Source::SFile {
extern uint8_t RTTI_Type_Descriptor;
} // namespace Storm::Source::SFile
namespace Class::FILEREC {
extern uint8_t RTTI_Type_Descriptor;
} // namespace Class::FILEREC
namespace Class::EVENTREC {
extern uint8_t RTTI_Type_Descriptor;
} // namespace Class::EVENTREC
namespace Class::REQUEST {
extern uint8_t RTTI_Type_Descriptor;
} // namespace Class::REQUEST
namespace Class::AUDIOSTREAM {
extern uint8_t RTTI_Type_Descriptor;
} // namespace Class::AUDIOSTREAM
namespace Class::HANDLER {
extern uint8_t RTTI_Type_Descriptor;
} // namespace Class::HANDLER

// =============================================================================
// Named only by initializers in this file
// =============================================================================

namespace D2Common::Merc {
static uint8_t gaMonSeqMonsterTblData_Unknown; D2_STATIC_GUARD_BSS(gaMonSeqMonsterTblData_Unknown, "D2Common::Merc::gaMonSeqMonsterTblData_Unknown");
} // namespace D2Common::Merc
namespace D2Common::Merc {
static uint8_t gaMonSeqAnimData; D2_STATIC_GUARD_BSS(gaMonSeqAnimData, "D2Common::Merc::gaMonSeqAnimData");
} // namespace D2Common::Merc
namespace D2Common::Merc {
static uint32_t DWORD_007467b0 = 0x5070000; D2_STATIC_GUARD(DWORD_007467b0, "D2Common::Merc::DWORD_007467b0");
} // namespace D2Common::Merc

// =============================================================================
// Initialized scalars
// =============================================================================


namespace D2Common::Drlg::Maze {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================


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

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================


// =============================================================================
// Initialized scalars
// =============================================================================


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

} // namespace D2Game::GAME::Event::Dispatch

namespace D2Game::PLAYER::PlayerModes {

} // namespace D2Game::PLAYER::PlayerModes

namespace D2Game::GAME::Event::Dispatch::Player {

} // namespace D2Game::GAME::Event::Dispatch::Player

namespace D2Game::Objects::ObjectsMode {

} // namespace D2Game::Objects::ObjectsMode

namespace D2Game::GAME::Event::Dispatch::Object {

} // namespace D2Game::GAME::Event::Dispatch::Object

namespace D2Game::GAME::Event::Dispatch::Monster {

} // namespace D2Game::GAME::Event::Dispatch::Monster

namespace D2Game {

} // namespace D2Game

namespace D2CMP::SRC::CelCmp {

} // namespace D2CMP::SRC::CelCmp

namespace D2Common::Chat::Ignorelist::ChatIgnoreList {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

void * vftable[12] = {
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&_purecall,
    (void*)&D2Common::Chat::Ignorelist::ChatIgnoreList::ScalarDeletingDestructor
}; D2_GLOBAL_GUARD(vftable, "D2Common::Chat::Ignorelist::ChatIgnoreList::vftable");

} // namespace D2Common::Chat::Ignorelist::ChatIgnoreList

namespace D2Common::Chat::Ignorelist::IgnoreList {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

void * vftable[12] = {
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::AddByPattern,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::RemoveByPattern,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::CheckIgnored,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::AddByAccountName,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::RemoveByAccountName,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::CheckAccountNameIgnored,
    (void*)&D2Common::Chat::Ignorelist::AddAccountMapping,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::GetMappedValue,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::GetPersistentSetting,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::SavePersistentSetting,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::ClearAccountMappings,
    (void*)&D2Common::Chat::Ignorelist::IgnoreList::ScalarDeletingDestructor
}; D2_GLOBAL_GUARD(vftable, "D2Common::Chat::Ignorelist::IgnoreList::vftable");

} // namespace D2Common::Chat::Ignorelist::IgnoreList

namespace D2Common::Drlg::OutSiege {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

int gnAct5OuterWallGridOffsetByType[24] = {
    -0x1,
    0x0,
    0x0,
    -0x1,
    0x1,
    0x0,
    0x0,
    0x1,
    0x0,
    -0x1,
    0x1,
    0x0,
    0x0,
    0x1,
    -0x1,
    0x0,
    -0x1,
    0x0,
    0x0,
    -0x1,
    0x1,
    0x0,
    0x0,
    0x1
}; D2_GLOBAL_GUARD(gnAct5OuterWallGridOffsetByType, "D2Common::Drlg::OutSiege::gnAct5OuterWallGridOffsetByType");

int gaAct5SceneryPresetTable_0[15][7] = {
    { 0x6f, 0x3bb, 0x3bc, 0x0, 0x19, 0x1, 0x1 },
    { 0x70, 0x3bb, 0x3bc, 0x0, 0x19, 0x1, 0x1 },
    { 0x75, 0x3bb, 0x3bc, 0x1, 0x19, 0x1, 0x1 },
    { 0x70, 0x3b9, 0x3b9, -0x1, 0x19, 0x1, 0x1 },
    { 0x75, 0x3ba, 0x3ba, -0x1, 0x19, 0x1, 0x1 },
    { 0x6f, 0x3b0, 0x3b3, -0x1, 0xa, 0x1, 0x0 },
    { 0x6f, 0x3ae, 0x3b1, -0x1, 0x14, 0x4, 0x0 },
    { 0x6f, 0x3af, 0x3b2, -0x1, 0x14, 0x4, 0x0 },
    { 0x70, 0x3ad, 0x3ad, -0x1, 0xa, 0x1, 0x0 },
    { 0x70, 0x3ab, 0x3ab, -0x1, 0x8, 0x1, 0x0 },
    { 0x70, 0x3ac, 0x3ac, -0x1, 0xf, 0x5, 0x0 },
    { 0x75, 0x3b4, 0x3b4, -0x1, 0x9, 0x4, 0x0 },
    { 0x75, 0x3b5, 0x3b5, -0x1, 0x9, 0x4, 0x0 },
    { 0x75, 0x3b6, 0x3b6, -0x1, 0x9, 0x4, 0x0 },
    { 0x75, 0x3b7, 0x3b7, -0x1, 0x5, 0x3, 0x0 }
}; D2_GLOBAL_GUARD(gaAct5SceneryPresetTable_0, "D2Common::Drlg::OutSiege::gaAct5SceneryPresetTable_0");

// =============================================================================
// Initialized scalars
// =============================================================================


} // namespace D2Common::Drlg::OutSiege

namespace D2Common::Drlg::Outdoors {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

int aAct4OutdoorSceneryBaseByLevel[3] = { 0x33c, 0x340, 0x340 }; D2_GLOBAL_GUARD(aAct4OutdoorSceneryBaseByLevel, "D2Common::Drlg::Outdoors::aAct4OutdoorSceneryBaseByLevel");

int aAct4OutdoorPresetBaseByLevel[3] = { 0x32c, 0x331, 0x337 }; D2_GLOBAL_GUARD(aAct4OutdoorPresetBaseByLevel, "D2Common::Drlg::Outdoors::aAct4OutdoorPresetBaseByLevel");

} // namespace D2Common::Drlg::Outdoors

namespace D2Common::Drlg::OutJung {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

int gaOutJungPresetOffsetByLevel[3] = { 0x0, 0xa, 0x14 }; D2_GLOBAL_GUARD(gaOutJungPresetOffsetByLevel, "D2Common::Drlg::OutJung::gaOutJungPresetOffsetByLevel");

} // namespace D2Common::Drlg::OutJung

namespace D2Common::Drlg {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

uint8_t gaWallNeighborOrientTable[256] = {
    0x0,
    0x0,
    0x10,
    0x10,
    0x0,
    0x0,
    0x10,
    0x10,
    0xe,
    0xe,
    0x6,
    0x13,
    0xe,
    0xe,
    0x6,
    0x13,
    0xf,
    0xf,
    0x5,
    0x5,
    0xf,
    0xf,
    0x15,
    0x15,
    0x8,
    0x8,
    0xa,
    0x26,
    0x8,
    0x8,
    0x28,
    0x14,
    0x0,
    0x0,
    0x10,
    0x10,
    0x0,
    0x0,
    0x10,
    0x10,
    0xe,
    0xe,
    0x6,
    0x13,
    0xe,
    0xe,
    0x6,
    0x13,
    0xf,
    0xf,
    0x5,
    0x5,
    0xf,
    0xf,
    0x15,
    0x15,
    0x8,
    0x8,
    0xa,
    0x26,
    0x8,
    0x8,
    0x28,
    0x14,
    0xd,
    0xd,
    0x7,
    0x7,
    0xd,
    0xd,
    0xd,
    0x7,
    0x4,
    0x4,
    0xb,
    0x25,
    0x4,
    0x4,
    0xb,
    0x2b,
    0x3,
    0x3,
    0xc,
    0xc,
    0x3,
    0x3,
    0x27,
    0x27,
    0x9,
    0x9,
    0x2,
    0x2b,
    0x9,
    0x9,
    0x2c,
    0x1a,
    0xd,
    0xd,
    0x7,
    0x7,
    0xd,
    0xd,
    0xd,
    0x7,
    0x17,
    0x17,
    0x29,
    0x11,
    0x17,
    0x17,
    0x29,
    0x11,
    0x3,
    0x3,
    0xc,
    0xc,
    0x3,
    0x3,
    0x27,
    0x27,
    0x2a,
    0x2a,
    0x2e,
    0x2a,
    0x2a,
    0x2a,
    0x21,
    0x1f,
    0x0,
    0x0,
    0x10,
    0x10,
    0x0,
    0x0,
    0x10,
    0x10,
    0xe,
    0xe,
    0x6,
    0x13,
    0xe,
    0xe,
    0x6,
    0x13,
    0xf,
    0xf,
    0x5,
    0x5,
    0xf,
    0xf,
    0x15,
    0x15,
    0x8,
    0x8,
    0xa,
    0x26,
    0x8,
    0x8,
    0x23,
    0x14,
    0x0,
    0x0,
    0x10,
    0x10,
    0x0,
    0x0,
    0x10,
    0x10,
    0xe,
    0xe,
    0x6,
    0x13,
    0xe,
    0xe,
    0x6,
    0x13,
    0xf,
    0xf,
    0x5,
    0x5,
    0xf,
    0xf,
    0x15,
    0x15,
    0x8,
    0x8,
    0xa,
    0x26,
    0x8,
    0x8,
    0x28,
    0x14,
    0xd,
    0xd,
    0x7,
    0x7,
    0xd,
    0xd,
    0xd,
    0x7,
    0x4,
    0x4,
    0xb,
    0x25,
    0x4,
    0x4,
    0xb,
    0x25,
    0x12,
    0x12,
    0x23,
    0x23,
    0x12,
    0x12,
    0x16,
    0x16,
    0x24,
    0x24,
    0x2d,
    0x22,
    0x24,
    0x24,
    0x1c,
    0x1d,
    0xd,
    0xd,
    0x7,
    0x7,
    0xd,
    0xd,
    0xd,
    0x7,
    0x17,
    0x17,
    0x29,
    0x11,
    0x17,
    0x17,
    0x29,
    0x11,
    0x12,
    0x12,
    0x23,
    0x23,
    0x12,
    0x12,
    0x16,
    0x16,
    0x18,
    0x18,
    0x19,
    0x20,
    0x18,
    0x18,
    0x1e,
    0x1
}; D2_GLOBAL_GUARD(gaWallNeighborOrientTable, "D2Common::Drlg::gaWallNeighborOrientTable");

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

} // namespace D2Game::PLAYER::PlayerSave

namespace D2Game::Quests::QUESTS::A5Q1 {

} // namespace D2Game::Quests::QUESTS::A5Q1

namespace D2Game::Quests::QUESTS::A5Q2 {

} // namespace D2Game::Quests::QUESTS::A5Q2

namespace D2Game::Quests::QUESTS::A5Q3 {

} // namespace D2Game::Quests::QUESTS::A5Q3

namespace D2Game::Quests::QUESTS::A5Q4 {

} // namespace D2Game::Quests::QUESTS::A5Q4

namespace D2Game::Quests::QUESTS::A5Q5 {

} // namespace D2Game::Quests::QUESTS::A5Q5

namespace D2Game::Quests::QUESTS::A5Q6 {

} // namespace D2Game::Quests::QUESTS::A5Q6

namespace D2Game::Quests::QUESTS::A1Q1 {

} // namespace D2Game::Quests::QUESTS::A1Q1

namespace D2Game::Quests::QUESTS::A1Q2 {

} // namespace D2Game::Quests::QUESTS::A1Q2

namespace D2Game::Quests::QUESTS::A1Q3 {

} // namespace D2Game::Quests::QUESTS::A1Q3

namespace D2Game::Quests::QUESTS::A1Q4 {

} // namespace D2Game::Quests::QUESTS::A1Q4

namespace D2Game::Quests::QUESTS::A1Q5 {

} // namespace D2Game::Quests::QUESTS::A1Q5

namespace D2Game::Quests::QUESTS::A1Q6 {

} // namespace D2Game::Quests::QUESTS::A1Q6

namespace D2Game::Quests::QUESTS::A2Q0 {

} // namespace D2Game::Quests::QUESTS::A2Q0

namespace D2Game::Quests::QUESTS::A2Q1 {

} // namespace D2Game::Quests::QUESTS::A2Q1

namespace D2Game::Quests::QUESTS::A2Q2 {

} // namespace D2Game::Quests::QUESTS::A2Q2

namespace D2Game::Quests::QUESTS::A2Q3 {

} // namespace D2Game::Quests::QUESTS::A2Q3

namespace D2Game::Quests::QUESTS::A2Q4 {

} // namespace D2Game::Quests::QUESTS::A2Q4

namespace D2Game::Quests::QUESTS::A2Q5 {

} // namespace D2Game::Quests::QUESTS::A2Q5

namespace D2Game::Quests::QUESTS::A2Q6 {

} // namespace D2Game::Quests::QUESTS::A2Q6

namespace D2Game::Quests::QUESTS::A2Q7 {

} // namespace D2Game::Quests::QUESTS::A2Q7

namespace D2Game::Quests::QUESTS::A2Q8 {

} // namespace D2Game::Quests::QUESTS::A2Q8

namespace D2Game::Monster::Create {

} // namespace D2Game::Monster::Create

namespace D2Game::Quests::QUESTS::A4Q0 {

} // namespace D2Game::Quests::QUESTS::A4Q0

namespace D2Game::Quests::QUESTS::A4Q1 {

} // namespace D2Game::Quests::QUESTS::A4Q1

namespace D2Game::Quests::QUESTS::A4Q2 {

} // namespace D2Game::Quests::QUESTS::A4Q2

namespace D2Game::Quests::QUESTS::A4Q3 {

} // namespace D2Game::Quests::QUESTS::A4Q3

namespace D2Game::Quests::QUESTS::A4Q4 {

} // namespace D2Game::Quests::QUESTS::A4Q4

namespace D2Game::Quests::QUESTS::A3Q0 {

} // namespace D2Game::Quests::QUESTS::A3Q0

namespace D2Game::Quests::QUESTS::A3Q1 {

} // namespace D2Game::Quests::QUESTS::A3Q1

namespace D2Game::Quests::QUESTS::A3Q2 {

} // namespace D2Game::Quests::QUESTS::A3Q2

namespace D2Game::Quests::QUESTS::A3Q3 {

} // namespace D2Game::Quests::QUESTS::A3Q3

namespace D2Game::Quests::QUESTS::A3Q4 {

} // namespace D2Game::Quests::QUESTS::A3Q4

namespace D2Game::Quests::QUESTS::A3Q5 {

} // namespace D2Game::Quests::QUESTS::A3Q5

namespace D2Game::Quests::QUESTS::A3Q6 {

} // namespace D2Game::Quests::QUESTS::A3Q6

namespace D2Game::SKILLS::SkillNec {

} // namespace D2Game::SKILLS::SkillNec

namespace D2CMP::SRC::CelCmp::CELLIST {

} // namespace D2CMP::SRC::CelCmp::CELLIST

namespace D2CMP {

} // namespace D2CMP

namespace D2CMP::Draw {

} // namespace D2CMP::Draw

namespace D2Common::Chat::Ignorelist::MappingEntryNode {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

char s___AUMappingEntryNode___0074362c[24] = {
    '.',
    '?',
    'A',
    'U',
    'M',
    'a',
    'p',
    'p',
    'i',
    'n',
    'g',
    'E',
    'n',
    't',
    'r',
    'y',
    'N',
    'o',
    'd',
    'e',
    '@',
    '@',
    '\x00',
    '\x00'
}; D2_GLOBAL_GUARD(s___AUMappingEntryNode___0074362c, "D2Common::Chat::Ignorelist::MappingEntryNode::s___AUMappingEntryNode___0074362c");

} // namespace D2Common::Chat::Ignorelist::MappingEntryNode

namespace D2Common::Chat::Ignorelist::StringEntryNode {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

char s___AUStringEntryNode___0074364c[24] = {
    '.',
    '?',
    'A',
    'U',
    'S',
    't',
    'r',
    'i',
    'n',
    'g',
    'E',
    'n',
    't',
    'r',
    'y',
    'N',
    'o',
    'd',
    'e',
    '@',
    '@',
    '\x00',
    '\x00',
    '\x00'
}; D2_GLOBAL_GUARD(s___AUStringEntryNode___0074364c, "D2Common::Chat::Ignorelist::StringEntryNode::s___AUStringEntryNode___0074364c");

} // namespace D2Common::Chat::Ignorelist::StringEntryNode

namespace D2Common {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

char s___AV__TSExplicitList_UStringEntr_0074366c[56] = {
    '.',
    '?',
    'A',
    'V',
    '?',
    '$',
    'T',
    'S',
    'E',
    'x',
    'p',
    'l',
    'i',
    'c',
    'i',
    't',
    'L',
    'i',
    's',
    't',
    '@',
    'U',
    'S',
    't',
    'r',
    'i',
    'n',
    'g',
    'E',
    'n',
    't',
    'r',
    'y',
    'N',
    'o',
    'd',
    'e',
    '@',
    '@',
    '$',
    '0',
    '?',
    'C',
    'C',
    'C',
    'C',
    'C',
    'C',
    'C',
    'D',
    '@',
    '@',
    '@',
    '\x00',
    '\x00',
    '\x00'
}; D2_GLOBAL_GUARD(s___AV__TSExplicitList_UStringEntr_0074366c, "D2Common::s___AV__TSExplicitList_UStringEntr_0074366c");


} // namespace D2Common

namespace D2Common::Chat::Ignorelist {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

char s___AV__TSExplicitList_UMappingEnt_007436ac[56] = {
    '.',
    '?',
    'A',
    'V',
    '?',
    '$',
    'T',
    'S',
    'E',
    'x',
    'p',
    'l',
    'i',
    'c',
    'i',
    't',
    'L',
    'i',
    's',
    't',
    '@',
    'U',
    'M',
    'a',
    'p',
    'p',
    'i',
    'n',
    'g',
    'E',
    'n',
    't',
    'r',
    'y',
    'N',
    'o',
    'd',
    'e',
    '@',
    '@',
    '$',
    '0',
    '?',
    'C',
    'C',
    'C',
    'C',
    'C',
    'C',
    'C',
    'D',
    '@',
    '@',
    '@',
    '\x00',
    '\x00'
}; D2_GLOBAL_GUARD(s___AV__TSExplicitList_UMappingEnt_007436ac, "D2Common::Chat::Ignorelist::s___AV__TSExplicitList_UMappingEnt_007436ac");

} // namespace D2Common::Chat::Ignorelist

namespace D2Common::DUNGEON::Dungeon {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================


} // namespace D2Common::DUNGEON::Dungeon

namespace D2Common::Environment {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

uint32_t gnTimeRates[3] = { 0x80, 0x4, 0x8 }; D2_GLOBAL_GUARD(gnTimeRates, "D2Common::Environment::gnTimeRates");


} // namespace D2Common::Environment

namespace D2Common::Units {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================




} // namespace D2Common::Units

namespace D2Common::Monsters::MONSTERS {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================






} // namespace D2Common::Monsters::MONSTERS

namespace D2Common::Merc {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_007468a0[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::gaMonSeqMonsterTblData_Unknown,
        /* .nCounter1 = */ 0xd,
        /* .nCounter2 = */ 0xd
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::DWORD_007467b0,
        /* .nCounter1 = */ 0x12,
        /* .nCounter2 = */ 0x12
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746820,
        /* .nCounter1 = */ 0x15,
        /* .nCounter2 = */ 0x15
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_007468a0, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007468a0");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00746978[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::gaMonSeqAnimData,
        /* .nCounter1 = */ 0xe,
        /* .nCounter2 = */ 0xe
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007466dc,
        /* .nCounter1 = */ 0x7,
        /* .nCounter2 = */ 0x7
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746948,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00746978, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00746978");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00746a80[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::gaMonSeqAnimData,
        /* .nCounter1 = */ 0xe,
        /* .nCounter2 = */ 0xe
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746a20,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00746a80, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00746a80");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00746b88[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746b28,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746b28,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746b28,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746b28,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746b28,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746b28,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00746b88, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00746b88");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00746c58[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::gaMonSeqAnimData,
        /* .nCounter1 = */ 0xe,
        /* .nCounter2 = */ 0xe
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746c30,
        /* .nCounter1 = */ 0x6,
        /* .nCounter2 = */ 0x6
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00746c58, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00746c58");

D2MonSeqMonsterTbls gaMonSeqMonsterTblData[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    }
}; D2_GLOBAL_GUARD(gaMonSeqMonsterTblData, "D2Common::Merc::gaMonSeqMonsterTblData");

D2MonSeqMonsterTbls gaMonSeqMonsterTblsExtra[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::gaMonSeqMonsterTblData_Unknown,
        /* .nCounter1 = */ 0xd,
        /* .nCounter2 = */ 0xd
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746e08,
        /* .nCounter1 = */ 0xd,
        /* .nCounter2 = */ 0xd
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746e08[13].mode,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    }
}; D2_GLOBAL_GUARD(gaMonSeqMonsterTblsExtra, "D2Common::Merc::gaMonSeqMonsterTblsExtra");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00747088[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::gaMonSeqMonsterTblData_Unknown,
        /* .nCounter1 = */ 0xd,
        /* .nCounter2 = */ 0xd
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746f78,
        /* .nCounter1 = */ 0x15,
        /* .nCounter2 = */ 0x15
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00746f78[21].mode,
        /* .nCounter1 = */ 0x18,
        /* .nCounter2 = */ 0x18
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00747088, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747088");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_007471f0[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::gaMonSeqMonsterTblData_Unknown,
        /* .nCounter1 = */ 0xd,
        /* .nCounter2 = */ 0xd
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747130,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747130[16].sequence,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_007471f0, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007471f0");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_007472c8[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747298,
        /* .nCounter1 = */ 0x8,
        /* .nCounter2 = */ 0x8
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_007472c8, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007472c8");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_007473d8[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747370,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_007473d8, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007473d8");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_007474f8[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747480,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_007474f8, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007474f8");

D2MonSeqMonsterTbls gaMonSeqMonsterTbls[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    }
}; D2_GLOBAL_GUARD(gaMonSeqMonsterTbls, "D2Common::Merc::gaMonSeqMonsterTbls");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00747918[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8,
        /* .nCounter1 = */ 0x16,
        /* .nCounter2 = */ 0x16
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8[22].dir,
        /* .nCounter1 = */ 0x19,
        /* .nCounter2 = */ 0x19
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8[48].sequence,
        /* .nCounter1 = */ 0x1c,
        /* .nCounter2 = */ 0x1c
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8[22].dir,
        /* .nCounter1 = */ 0x19,
        /* .nCounter2 = */ 0x19
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8[76].sequence,
        /* .nCounter1 = */ 0x1b,
        /* .nCounter2 = */ 0x1b
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8[48].sequence,
        /* .nCounter1 = */ 0x1c,
        /* .nCounter2 = */ 0x1c
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8,
        /* .nCounter1 = */ 0x16,
        /* .nCounter2 = */ 0x16
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8,
        /* .nCounter1 = */ 0x16,
        /* .nCounter2 = */ 0x16
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8,
        /* .nCounter1 = */ 0x16,
        /* .nCounter2 = */ 0x16
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8,
        /* .nCounter1 = */ 0x16,
        /* .nCounter2 = */ 0x16
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8,
        /* .nCounter1 = */ 0x16,
        /* .nCounter2 = */ 0x16
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8,
        /* .nCounter1 = */ 0x16,
        /* .nCounter2 = */ 0x16
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00747918, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747918");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00747a08[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00747a08, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747a08");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00747b58[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747ab0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747ab0,
        /* .nCounter1 = */ 0xc,
        /* .nCounter2 = */ 0xc
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747ab0[12].sequence,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00747b58, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747b58");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00747c78[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00747c78, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747c78");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00747d98[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20,
        /* .nCounter1 = */ 0x14,
        /* .nCounter2 = */ 0x14
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00747d98, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747d98");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00747ea0[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40,
        /* .nCounter1 = */ 0xf,
        /* .nCounter2 = */ 0xf
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00747ea0, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747ea0");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00747fb0[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ nullptr,
        /* .nCounter1 = */ 0x0,
        /* .nCounter2 = */ 0x0
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48,
        /* .nCounter1 = */ 0x11,
        /* .nCounter2 = */ 0x11
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00747fb0, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747fb0");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_007480e8[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748058,
        /* .nCounter1 = */ 0x17,
        /* .nCounter2 = */ 0x17
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_007480e8, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007480e8");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_007481f0[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748190,
        /* .nCounter1 = */ 0x10,
        /* .nCounter2 = */ 0x10
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_007481f0, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007481f0");

D2MonSeqMonsterTbls D2MonSeqMonsterTbls_ARRAY_00748310[14] = {
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    },
    {
        /* .pMonSeqTxt = */ (D2MonSeqTxt*)&D2Common::Merc::D2MonSeqTxt_ARRAY_00748298,
        /* .nCounter1 = */ 0x13,
        /* .nCounter2 = */ 0x13
    }
}; D2_GLOBAL_GUARD(D2MonSeqMonsterTbls_ARRAY_00748310, "D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00748310");

} // namespace D2Common::Merc

namespace D2Common::DATATBLS::OverlayTbls {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

uint32_t gaOverlayVariantCodes[43] = {
    0x2074696c,
    0x2074696c,
    0x20736564,
    0x20736564,
    0x20797668,
    0x20797668,
    0x20797668,
    0x2074696c,
    0x20736564,
    0x20797668,
    0x20657861,
    0x20657861,
    0x20616c66,
    0x20616c66,
    0x20786168,
    0x20786168,
    0x2063616d,
    0x2063616d,
    0x206d6373,
    0x206d6373,
    0x0,
    0x20637562,
    0x2067726c,
    0x2074696b,
    0x206c6d73,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x2074696c,
    0x20736564,
    0x20797668,
    0x2074696c,
    0x2064656d,
    0x20797668,
    0x2074696c,
    0x20736564,
    0x20797668
}; D2_GLOBAL_GUARD(gaOverlayVariantCodes, "D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes");



} // namespace D2Common::DATATBLS::OverlayTbls

namespace D2Common::Drlg::DrlgGrid {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

fpFlagOperations apFlagOperations[6] = { (fpFlagOperations)&D2Common::Drlg::DrlgGrid::OrFlag, (fpFlagOperations)&D2Common::Drlg::DrlgGrid::AndFlag, (fpFlagOperations)&D2Common::Drlg::DrlgGrid::XorFlag, (fpFlagOperations)&D2Common::Drlg::DrlgGrid::OverwriteFlag, (fpFlagOperations)&D2Common::Drlg::DrlgGrid::OverwriteFlagIfZero, (fpFlagOperations)&D2Common::Drlg::DrlgGrid::AndNegatedFlag }; D2_GLOBAL_GUARD(apFlagOperations, "D2Common::Drlg::DrlgGrid::apFlagOperations");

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

} // namespace D2Game::UNIT::SUNITNPC

namespace D2Game::UNIT::sunitproxy {

} // namespace D2Game::UNIT::sunitproxy

namespace D2Game::GAME::Clients {

} // namespace D2Game::GAME::Clients

namespace D2Game::Quests::QUESTS {

} // namespace D2Game::Quests::QUESTS

namespace D2Common::DATATBLS::MonsterTbls {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

D2DataTableTxtStrc sgtDataTable = {}; D2_GLOBAL_GUARD(sgtDataTable, "D2Common::DATATBLS::MonsterTbls::sgtDataTable");

// =============================================================================
// Initialized scalars
// =============================================================================

unsigned int gnMonItemPercentTxtRecordCount = {}; D2_GLOBAL_GUARD(gnMonItemPercentTxtRecordCount, "D2Common::DATATBLS::MonsterTbls::gnMonItemPercentTxtRecordCount");

} // namespace D2Common::DATATBLS::MonsterTbls

namespace D2Common::Logging {

// =============================================================================
// Initialized data (arrays, structs, tables)
// =============================================================================

_RTL_CRITICAL_SECTION lpCriticalSection_0096ca30 = {}; D2_GLOBAL_GUARD(lpCriticalSection_0096ca30, "D2Common::Logging::lpCriticalSection_0096ca30");

// =============================================================================
// Initialized scalars
// =============================================================================

FILE * pLOGFILE = 0; D2_GLOBAL_GUARD(pLOGFILE, "D2Common::Logging::pLOGFILE");
BOOL bLOGFILE_ENABLED = 0; D2_GLOBAL_GUARD(bLOGFILE_ENABLED, "D2Common::Logging::bLOGFILE_ENABLED");

} // namespace D2Common::Logging

namespace D2Common::DATATBLS::TokTbls {

// =============================================================================
// Initialized scalars
// =============================================================================

unsigned int nTxtMonModeSize = {}; D2_GLOBAL_GUARD(nTxtMonModeSize, "D2Common::DATATBLS::TokTbls::nTxtMonModeSize");

} // namespace D2Common::DATATBLS::TokTbls

namespace Fog::Debug {

} // namespace Fog::Debug
