#include "Source/D2Common/Skills/SkillExperience.h"
#include "Source/D2Common/Skills/Core/SkillXpCore.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/d2_pool.h"

static D2SkillExperienceTxt * sgpTxtSkillExperience = 0;
static int nTxtSkillExperienceSize = 0;

namespace D2Common::SkillExperience {

// Compiles SkillExperience.txt.
void __fastcall TXT_AllocTxt_skillexperience(D2PoolManagerStrc * pMemory) {
    //@file skillexperience | SkillExperience.txt | The experience that a book skill needs for each level. A row is a level (the first column, Level, is only for reading: the rows are the levels 0, 1, 2 and so on, and level 1 is where a skill starts, so rows 0 and 1 are 0). The four columns are the curves that the xpcurve column of Skills.txt chooses from (0 = Fast, 1 = Normal, 2 = Slow, 3 = Epic). A number is the total experience that reaches the level, so it must grow from row to row. A skill cannot go above the last row, nor above its maxlvl.
    D2BinFieldInputStrc aSkillExperience[D2_SKILL_XP_CURVES + 1] = {
      {"Fast", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0}, //@ The total experience that reaches this level on curve 0 (Fast). | int
      {"Normal", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0}, //@ The total experience that reaches this level on curve 1 (Normal). | int
      {"Slow", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0}, //@ The total experience that reaches this level on curve 2 (Slow). | int
      {"Epic", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0}, //@ The total experience that reaches this level on curve 3 (Epic). | int
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtSkillExperience = (D2SkillExperienceTxt*)D2Common::DATATBLS::DataTbls::CompileTxt(pMemory, "skillexperience", aSkillExperience, &nTxtSkillExperienceSize, sizeof(D2SkillExperienceTxt));
}

void __stdcall TXT_FreeTxt_SkillExperience() {
    if (sgpTxtSkillExperience) {
      D2Common::DATATBLS::DataTbls::UnloadBin(sgpTxtSkillExperience);
    }

    sgpTxtSkillExperience = 0;
    nTxtSkillExperienceSize = 0;
}

int32_t __stdcall GetMaxLevel() {
    return SkillXp_GetMaxLevel(nTxtSkillExperienceSize);
}

uint32_t __stdcall GetExperienceForLevel(int32_t nCurve, int32_t nLevel) {
    return SkillXp_GetExperienceForLevel((const D2SkillXpRowStrc*)sgpTxtSkillExperience, nTxtSkillExperienceSize, nCurve, nLevel);
}

int32_t __stdcall GetLevelFromExperience(int32_t nCurve, uint32_t nExperience, int32_t nMaxLevel) {
    return SkillXp_GetLevelFromExperience((const D2SkillXpRowStrc*)sgpTxtSkillExperience, nTxtSkillExperienceSize, nCurve, nExperience, nMaxLevel);
}

} // namespace D2Common::SkillExperience
