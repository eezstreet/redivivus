#pragma once
// The rules of skill experience that need nothing of the game: the XP curves, the level a skill starts at, the prerequisite test,
// the enemy level window and the drain. The game code (D2Game/Skills/SkillBook.cpp, D2Common/Skills) calls these, and
// Core/tests/skill_xp_core_test.cpp tests them on their own.

#include <stdint.h>

#define D2_SKILLXP_CURVES 4

// One row of SkillExperience.txt: the experience that reaches the row's level, on each curve.
struct D2SkillXpRowStrc {
    int32_t aCurve[D2_SKILLXP_CURVES];
};

// The experience that reaches nLevel on nCurve. 0 for level 1 and lower and for a curve or table that is not there; a level past the
// table is the last row.
uint32_t SkillXp_GetExperienceForLevel(const D2SkillXpRowStrc * aRows, int32_t nRows, int32_t nCurve, int32_t nLevel);
// The highest level of the table (rows are levels 0 to nRows - 1).
int32_t SkillXp_GetMaxLevel(int32_t nRows);
// The level nExperience reaches on nCurve, at least 1 and at most nMaxLevel.
int32_t SkillXp_GetLevelFromExperience(const D2SkillXpRowStrc * aRows, int32_t nRows, int32_t nCurve, uint32_t nExperience, int32_t nMaxLevel);

// The level a first read gives: the class's learnlvl, held to the skill's maxlvl (0 = no limit).
int32_t SkillXp_GetStartLevel(int32_t nLearnLevel, int32_t nMaxLevel);

// Whether a prerequisite (reqskill / reqskillclass) counts for a player of nPlayerClass: a class of -1 counts for everyone.
int32_t SkillXp_PrereqApplies(int32_t nReqClass, int32_t nPlayerClass);
// The level a prerequisite needs: reqskilllvl, 0 meaning 1.
int32_t SkillXp_PrereqLevel(int32_t nReqSkillLevel);
// Whether a player holding nHaveLevel of the required skill (0 = not learned) meets the prerequisite.
int32_t SkillXp_PrereqMet(int32_t nHaveLevel, int32_t nReqSkillLevel);

// Whether a monster is within nRange levels of the player; a range of 0 or less counts every monster.
int32_t SkillXp_InLevelWindow(int32_t nPlayerLevel, int32_t nMonsterLevel, int32_t nRange);

// The experience to take from the other skills for a gain of nGained on a skill with xpdrain of nDrainPercent, with nLearned skills known.
int32_t SkillXp_GetDrainAmount(int32_t nGained, int32_t nDrainPercent, int32_t nLearned);

// A learned skill as the drain sees it.
struct D2SkillXpEntryStrc {
    int32_t nLevel;       // the skill's level
    int32_t nExperience;  // its experience; the drain lowers it
    int32_t nFloor;       // the experience its current level starts at; it is never drained below this
    int32_t nLastFrame;   // the frame it last gained experience
    int32_t nDrained;     // out: what was taken from it
    void* pUser;          // the caller's own, carried along
};

#define D2_SKILLXP_SAFE_SKILLS 5

// Takes nToDrain from the entries. The nSafe that gained experience most recently are left alone; of the rest the lowest level is
// drained first (the one that gained earlier first among equals), each down to its nFloor at most. The array is reordered.
// Returns what was taken.
int32_t SkillXp_Drain(D2SkillXpEntryStrc * aEntries, int32_t nEntries, int32_t nSafe, int32_t nToDrain);

// The perk points (skill points) a character gets for going from nFromLevel to nToLevel (either way: a lower level takes points away).
// nLevelsPerPoint above 0 is one point every nLevelsPerPoint levels (see below) and nPerLevel is not used; else it is nPerLevel points for each level.
// With nLevelsPerPoint the points are at the levels L where L - nOffset is a multiple of nLevelsPerPoint and above 0:
//   per 3, offset 0: levels 3, 6, 9     per 2, offset 1: levels 3, 5, 7     per 3, offset -1: levels 2, 5, 8, 11
int32_t SkillXp_GetPointsForLevels(int32_t nFromLevel, int32_t nToLevel, int32_t nPerLevel, int32_t nLevelsPerPoint, int32_t nOffset);
