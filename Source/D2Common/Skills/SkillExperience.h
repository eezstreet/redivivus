#pragma once

#include <stdint.h>

struct D2PoolManagerStrc;

// Redivivus: the experience a learned skill needs for each level. One row of SkillExperience.txt per skill level (row 0 is level 0),
// one column per curve. A cell is the total experience needed to reach that level, like Experience.txt does for characters.
// Skills.txt picks a curve for a skill with its xpcurve column (0 = Fast, 1 = Normal, 2 = Slow, 3 = Epic).
#define D2_SKILL_XP_CURVES 4

struct D2SkillExperienceTxt {
    /* 0x00 */ int32_t aCurve[D2_SKILL_XP_CURVES];
};

namespace D2Common::SkillExperience {

void __fastcall TXT_AllocTxt_skillexperience(struct D2PoolManagerStrc * pMemory);
void __stdcall TXT_FreeTxt_SkillExperience();
// The highest level the table has a row for.
int32_t __stdcall GetMaxLevel();
// Total experience needed to reach nLevel on nCurve. Levels past the table repeat its last row.
uint32_t __stdcall GetExperienceForLevel(int32_t nCurve, int32_t nLevel);
// The highest level (1 to nMaxLevel) that nExperience reaches on nCurve.
int32_t __stdcall GetLevelFromExperience(int32_t nCurve, uint32_t nExperience, int32_t nMaxLevel);

} // namespace D2Common::SkillExperience
