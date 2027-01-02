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
struct D2DamageStrc;
struct D2InventoryStrc;
struct D2MonStatsTxt;
struct D2MonsterRegionFieldStrc;
struct D2MonsterRegionStrc;
struct D2RoomStrc;
struct D2SeedStrc;
struct D2UnitStrc;
struct SGAMEDATA;
enum class eD2Skills : uint32_t;

// Skills.txt xpmode: when a learned book skill earns its xppercast. xprange limits the enemies that count to those within that many
// levels of the player (0 = any). Skills of item charges or gear never earn xp, nor drain the others.
#define D2_SKILLXPMODE_NONE 0
#define D2_SKILLXPMODE_USE 1 // every use, a hit is not needed (buffs)
#define D2_SKILLXPMODE_HIT 2 // once per use, and only if the use affects an enemy: missile (and its sub-missiles), curse, debuff, direct hit
#define D2_SKILLXPMODE_ACTIVE 3 // per second the aura or buff is on (the server counts the seconds)
#define D2_SKILLXPMODE_HITWHILE 4 // per hit the player makes while the aura or buff is on
#define D2_SKILLXPMODE_MINIONHIT 5 // per hit of the minions the skill summoned

namespace D2Game::SKILLS::SkillBook {

// Redivivus: skills learned from books and perks ranked with points. A skill with kind 1 in Skills.txt is a book skill: an item
// with a pSpell of 31 and a pSpellSkill in its Misc.txt row teaches it, using it earns experience (SkillExperience.txt) and a use drains xp from the other book skills.
// A skill with kind 0 is a perk and works like the vanilla skill tree, with hardptfunc/respecfunc for extra effects.

// Reads a skill book (an item with a pSpell of 31). Teaches the skill on the first read, adds xpbook after that. Returns 1 when
// the book was read and has to be consumed, 0 when the player cannot learn the skill.
BOOL __fastcall LearnFromBook(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, int32_t nSpellSkill);
// Adds experience to a learned book skill, levels it up and drains the other book skills by its xpdrain.
void __fastcall AddExperience(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, eD2Skills eSkill, int32_t nExperience, BOOL bDrain);
// Every game frame of a player. Once a second it pays xpmode 3 (aura or buff on, outside of town): xppersecond.
void __fastcall OnPlayerFrame(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit);
// A player used pSkill: xppercast, at once, or (xprange) once the use has hit an enemy. A skill from item charges or gear gains nothing.
void __fastcall OnSkillUsed(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, struct D2SkillStrc * pSkill);
// pCaster's skill eSkill affected the enemy pVictim (a missile hit, a curse, a direct hit): pays the use of an xpmode 2 skill, once.
void __fastcall NoteEffect(::SGAMEDATA * pGame, struct D2UnitStrc * pCaster, eD2Skills eSkill, struct D2UnitStrc * pVictim);
// A missile of pOwner's skill eSkill hits pTarget. Its damage is not also counted as a direct hit of the current skill.
void __fastcall BeginMissileHit(::SGAMEDATA * pGame, struct D2UnitStrc * pOwner, eD2Skills eSkill, struct D2UnitStrc * pTarget);
void __fastcall EndMissileHit();
// pAttacker (a player, or the minion of one) hit pVictim: direct hits of the current skill, xpmode 4 and xpmode 5.
void __fastcall OnEnemyHit(::SGAMEDATA * pGame, struct D2UnitStrc * pAttacker, struct D2UnitStrc * pVictim);
// A perk went from nOldLevel to nNewLevel (a respec is a change to 0): runs its hardptfunc or respecfunc columns.
void __fastcall RunPointFuncs(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, eD2Skills eSkill, BOOL bRespec, int32_t nOldLevel, int32_t nNewLevel);

} // namespace D2Game::SKILLS::SkillBook
