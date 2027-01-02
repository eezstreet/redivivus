#include "Source/D2Common/Skills/Core/SkillXpCore.h"

uint32_t SkillXp_GetExperienceForLevel(const D2SkillXpRowStrc * aRows, int32_t nRows, int32_t nCurve, int32_t nLevel) {
    if (!aRows || nRows <= 0 || nCurve < 0 || nCurve >= D2_SKILLXP_CURVES || nLevel <= 0) {
      return 0;
    }

    if (nLevel >= nRows) {
      nLevel = nRows - 1;
    }

    return (uint32_t)aRows[nLevel].aCurve[nCurve];
}

int32_t SkillXp_GetMaxLevel(int32_t nRows) {
    return nRows > 0 ? nRows - 1 : 0;
}

int32_t SkillXp_GetLevelFromExperience(const D2SkillXpRowStrc * aRows, int32_t nRows, int32_t nCurve, uint32_t nExperience, int32_t nMaxLevel) {
    int32_t nLevel = 1;
    while (nLevel < nMaxLevel && nLevel < SkillXp_GetMaxLevel(nRows) && nExperience >= SkillXp_GetExperienceForLevel(aRows, nRows, nCurve, nLevel + 1)) {
      nLevel++;
    }

    return nLevel;
}

int32_t SkillXp_GetStartLevel(int32_t nLearnLevel, int32_t nMaxLevel) {
    if (nMaxLevel > 0 && nLearnLevel > nMaxLevel) {
      return nMaxLevel;
    }

    return nLearnLevel;
}

int32_t SkillXp_PrereqApplies(int32_t nReqClass, int32_t nPlayerClass) {
    return nReqClass < 0 || nReqClass == nPlayerClass;
}

int32_t SkillXp_PrereqLevel(int32_t nReqSkillLevel) {
    return nReqSkillLevel > 1 ? nReqSkillLevel : 1;
}

int32_t SkillXp_PrereqMet(int32_t nHaveLevel, int32_t nReqSkillLevel) {
    return nHaveLevel > 0 && nHaveLevel >= SkillXp_PrereqLevel(nReqSkillLevel);
}

int32_t SkillXp_InLevelWindow(int32_t nPlayerLevel, int32_t nMonsterLevel, int32_t nRange) {
    if (nRange <= 0) {
      return 1;
    }

    const int32_t nDiff = nPlayerLevel - nMonsterLevel;
    return (nDiff < 0 ? -nDiff : nDiff) <= nRange;
}

int32_t SkillXp_GetDrainAmount(int32_t nGained, int32_t nDrainPercent, int32_t nLearned) {
    if (nGained <= 0 || nDrainPercent <= 0 || nLearned <= 0) {
      return 0;
    }

    return nGained * nDrainPercent / 100 * nLearned;
}

int32_t SkillXp_Drain(D2SkillXpEntryStrc * aEntries, int32_t nEntries, int32_t nSafe, int32_t nToDrain) {
    for (int32_t i = 0; i < nEntries; i++) {
      aEntries[i].nDrained = 0;
    }

    if (nEntries <= nSafe || nToDrain <= 0) {
      return 0;
    }

    // latest to gain experience first
    for (int32_t i = 1; i < nEntries; i++) {
      const D2SkillXpEntryStrc sKey = aEntries[i];
      int32_t k = i - 1;
      while (k >= 0 && aEntries[k].nLastFrame < sKey.nLastFrame) {
        aEntries[k + 1] = aEntries[k];
        k--;
      }

      aEntries[k + 1] = sKey;
    }

    D2SkillXpEntryStrc* aVictims = aEntries + nSafe;
    const int32_t nVictims = nEntries - nSafe;
    // lowest level first, the earlier gain first among equals (the list is latest first, so stop short of an equal level)
    for (int32_t i = 1; i < nVictims; i++) {
      const D2SkillXpEntryStrc sKey = aVictims[i];
      int32_t k = i - 1;
      while (k >= 0 && aVictims[k].nLevel >= sKey.nLevel) {
        aVictims[k + 1] = aVictims[k];
        k--;
      }

      aVictims[k + 1] = sKey;
    }

    int32_t nTaken = 0;
    for (int32_t i = 0; i < nVictims && nToDrain > 0; i++) {
      int32_t nLoss = aVictims[i].nExperience - aVictims[i].nFloor;
      if (nLoss > nToDrain) {
        nLoss = nToDrain;
      }

      if (nLoss > 0) {
        aVictims[i].nExperience -= nLoss;
        aVictims[i].nDrained = nLoss;
        nToDrain -= nLoss;
        nTaken += nLoss;
      }
    }

    return nTaken;
}

// The points a character of nLevel has had in all, by nLevelsPerPoint and nOffset.
static int32_t SkillXp_GetPointsUpToLevel(int32_t nLevel, int32_t nLevelsPerPoint, int32_t nOffset) {
    const int32_t nSpan = nLevel - nOffset;
    return nSpan > 0 ? nSpan / nLevelsPerPoint : 0;
}

int32_t SkillXp_GetPointsForLevels(int32_t nFromLevel, int32_t nToLevel, int32_t nPerLevel, int32_t nLevelsPerPoint, int32_t nOffset) {
    if (nLevelsPerPoint > 0) {
      return SkillXp_GetPointsUpToLevel(nToLevel, nLevelsPerPoint, nOffset) - SkillXp_GetPointsUpToLevel(nFromLevel, nLevelsPerPoint, nOffset);
    }

    return (nToLevel - nFromLevel) * nPerLevel;
}
