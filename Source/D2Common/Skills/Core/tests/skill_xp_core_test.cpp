// Tests of the skill experience rules (Source/D2Common/Skills/Core) and of data/global/excel/SkillExperience.txt.
// `cmake --build . --target skill_xp_core_test`, then run it; exit status 0 means every check passed.

#include "Source/D2Common/Skills/Core/SkillXpCore.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int gnChecks = 0;
static int gnFailures = 0;

#define CHECK(cond) do { gnChecks++; if (!(cond)) { gnFailures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define CHECK_EQ(a, b) do { gnChecks++; const long long nA = (long long)(a); const long long nB = (long long)(b); if (nA != nB) { gnFailures++; printf("FAIL %s:%d: %s = %lld, expected %lld\n", __FILE__, __LINE__, #a, nA, nB); } } while (0)

// Levels 0 to 5. Curve 1 is the second column.
static const D2SkillXpRowStrc gaRows[6] = {
    { { 0, 0, 0, 0 } },
    { { 0, 0, 0, 0 } },
    { { 100, 250, 600, 1500 } },
    { { 300, 800, 1900, 4800 } },
    { { 700, 1700, 4000, 10000 } },
    { { 1200, 3000, 7000, 17000 } }
};

static void TestCurve() {
    CHECK_EQ(SkillXp_GetMaxLevel(6), 5);
    CHECK_EQ(SkillXp_GetMaxLevel(0), 0);
    CHECK_EQ(SkillXp_GetExperienceForLevel(gaRows, 6, 0, 2), 100);
    CHECK_EQ(SkillXp_GetExperienceForLevel(gaRows, 6, 3, 4), 10000);
    CHECK_EQ(SkillXp_GetExperienceForLevel(gaRows, 6, 1, 1), 0);
    CHECK_EQ(SkillXp_GetExperienceForLevel(gaRows, 6, 1, 0), 0);
    CHECK_EQ(SkillXp_GetExperienceForLevel(gaRows, 6, 1, -3), 0);
    CHECK_EQ(SkillXp_GetExperienceForLevel(gaRows, 6, 4, 3), 0);    // no such curve
    CHECK_EQ(SkillXp_GetExperienceForLevel(gaRows, 6, -1, 3), 0);
    CHECK_EQ(SkillXp_GetExperienceForLevel(gaRows, 6, 1, 99), 3000); // past the table: the last row
    CHECK_EQ(SkillXp_GetExperienceForLevel(0, 0, 1, 3), 0);          // no table

    // the level an amount of experience reaches
    CHECK_EQ(SkillXp_GetLevelFromExperience(gaRows, 6, 1, 0, 5), 1);
    CHECK_EQ(SkillXp_GetLevelFromExperience(gaRows, 6, 1, 249, 5), 1);
    CHECK_EQ(SkillXp_GetLevelFromExperience(gaRows, 6, 1, 250, 5), 2);   // exactly the threshold
    CHECK_EQ(SkillXp_GetLevelFromExperience(gaRows, 6, 1, 799, 5), 2);
    CHECK_EQ(SkillXp_GetLevelFromExperience(gaRows, 6, 1, 800, 5), 3);
    CHECK_EQ(SkillXp_GetLevelFromExperience(gaRows, 6, 1, 999999, 5), 5); // the table's top
    CHECK_EQ(SkillXp_GetLevelFromExperience(gaRows, 6, 1, 999999, 3), 3); // the skill's own maxlvl
    CHECK_EQ(SkillXp_GetLevelFromExperience(gaRows, 6, 0, 1200, 99), 5);  // maxlvl past the table
    // the slower the curve, the lower the level for the same experience
    CHECK(SkillXp_GetLevelFromExperience(gaRows, 6, 0, 1000, 5) > SkillXp_GetLevelFromExperience(gaRows, 6, 3, 1000, 5));
    // a level's threshold reaches that level
    for (int32_t nCurve = 0; nCurve < D2_SKILLXP_CURVES; nCurve++) {
      for (int32_t nLevel = 1; nLevel <= 5; nLevel++) {
        CHECK_EQ(SkillXp_GetLevelFromExperience(gaRows, 6, nCurve, SkillXp_GetExperienceForLevel(gaRows, 6, nCurve, nLevel), 5), nLevel);
      }
    }
}

static void TestStartLevel() {
    CHECK_EQ(SkillXp_GetStartLevel(3, 20), 3);   // Druid Thunderstorm
    CHECK_EQ(SkillXp_GetStartLevel(1, 20), 1);   // Sorceress
    CHECK_EQ(SkillXp_GetStartLevel(8, 5), 5);    // held to maxlvl
    CHECK_EQ(SkillXp_GetStartLevel(8, 0), 8);    // maxlvl 0 = no limit
    CHECK_EQ(SkillXp_GetStartLevel(0, 20), 0);   // 0 = the class cannot learn it; the caller checks
}

static void TestPrereqs() {
    CHECK(SkillXp_PrereqApplies(-1, 0));
    CHECK(SkillXp_PrereqApplies(-1, 6));
    CHECK(SkillXp_PrereqApplies(2, 2));
    CHECK(!SkillXp_PrereqApplies(2, 3));
    CHECK_EQ(SkillXp_PrereqLevel(0), 1);
    CHECK_EQ(SkillXp_PrereqLevel(1), 1);
    CHECK_EQ(SkillXp_PrereqLevel(4), 4);
    CHECK(!SkillXp_PrereqMet(0, 0));   // not learned
    CHECK(!SkillXp_PrereqMet(0, 1));
    CHECK(SkillXp_PrereqMet(1, 0));
    CHECK(SkillXp_PrereqMet(1, 1));
    CHECK(!SkillXp_PrereqMet(3, 4));
    CHECK(SkillXp_PrereqMet(4, 4));
    CHECK(SkillXp_PrereqMet(9, 4));
}

static void TestLevelWindow() {
    CHECK(SkillXp_InLevelWindow(20, 20, 3));
    CHECK(SkillXp_InLevelWindow(20, 23, 3));   // the edge counts, either way
    CHECK(SkillXp_InLevelWindow(20, 17, 3));
    CHECK(!SkillXp_InLevelWindow(20, 24, 3));
    CHECK(!SkillXp_InLevelWindow(20, 16, 3));
    CHECK(SkillXp_InLevelWindow(20, 90, 0));   // no window
    CHECK(SkillXp_InLevelWindow(1, 90, -1));
}

static void TestDrainAmount() {
    CHECK_EQ(SkillXp_GetDrainAmount(100, 10, 1), 10);
    CHECK_EQ(SkillXp_GetDrainAmount(100, 10, 4), 40);   // more skills, more drain
    CHECK_EQ(SkillXp_GetDrainAmount(100, 0, 4), 0);     // no drain set
    CHECK_EQ(SkillXp_GetDrainAmount(0, 10, 4), 0);
    CHECK_EQ(SkillXp_GetDrainAmount(100, 10, 0), 0);
    CHECK_EQ(SkillXp_GetDrainAmount(5, 10, 3), 0);      // rounds down before it is multiplied
}

static D2SkillXpEntryStrc Entry(int32_t nLevel, int32_t nExperience, int32_t nFloor, int32_t nLastFrame, int32_t nId) {
    D2SkillXpEntryStrc s;
    s.nLevel = nLevel;
    s.nExperience = nExperience;
    s.nFloor = nFloor;
    s.nLastFrame = nLastFrame;
    s.nDrained = 0;
    s.pUser = (void*)(intptr_t)nId;
    return s;
}

static int Find(D2SkillXpEntryStrc * a, int32_t n, int32_t nId) {
    for (int32_t i = 0; i < n; i++) {
      if ((intptr_t)a[i].pUser == nId) {
        return i;
      }
    }

    return -1;
}

static void TestDrain() {
    // Five or fewer skills: nobody loses anything.
    {
      D2SkillXpEntryStrc a[5];
      for (int32_t i = 0; i < 5; i++) {
        a[i] = Entry(2, 500, 100, 10 + i, i);
      }

      CHECK_EQ(SkillXp_Drain(a, 5, 5, 1000), 0);
      for (int32_t i = 0; i < 5; i++) {
        CHECK_EQ(a[i].nExperience, 500);
      }
    }

    // Seven skills: the five that gained last are safe; of the other two the lower level pays first.
    {
      D2SkillXpEntryStrc a[7];
      a[0] = Entry(5, 900, 400, 1, 0);    // old, high
      a[1] = Entry(2, 300, 100, 2, 1);    // old, low
      a[2] = Entry(3, 500, 200, 100, 2);
      a[3] = Entry(3, 500, 200, 101, 3);
      a[4] = Entry(3, 500, 200, 102, 4);
      a[5] = Entry(3, 500, 200, 103, 5);
      a[6] = Entry(3, 500, 200, 104, 6);
      CHECK_EQ(SkillXp_Drain(a, 7, 5, 150), 150);
      CHECK_EQ(a[Find(a, 7, 1)].nExperience, 300 - 150);   // the lower level took it all
      CHECK_EQ(a[Find(a, 7, 0)].nExperience, 900);
      for (int32_t i = 2; i <= 6; i++) {
        CHECK_EQ(a[Find(a, 7, i)].nExperience, 500);       // the safe five
      }
    }

    // The low skill runs down to its floor, then the next one pays the rest.
    {
      D2SkillXpEntryStrc a[7];
      a[0] = Entry(5, 900, 400, 1, 0);
      a[1] = Entry(2, 300, 100, 2, 1);
      for (int32_t i = 2; i < 7; i++) {
        a[i] = Entry(3, 500, 200, 100 + i, i);
      }

      CHECK_EQ(SkillXp_Drain(a, 7, 5, 350), 350);
      CHECK_EQ(a[Find(a, 7, 1)].nExperience, 100);          // at its floor, not below
      CHECK_EQ(a[Find(a, 7, 1)].nDrained, 200);
      CHECK_EQ(a[Find(a, 7, 0)].nExperience, 900 - 150);
      CHECK_EQ(a[Find(a, 7, 0)].nDrained, 150);
    }

    // More drain than there is to take: takes what there is, never below a floor.
    {
      D2SkillXpEntryStrc a[6];
      a[0] = Entry(4, 700, 500, 1, 0);
      for (int32_t i = 1; i < 6; i++) {
        a[i] = Entry(3, 500, 200, 100 + i, i);
      }

      CHECK_EQ(SkillXp_Drain(a, 6, 5, 100000), 200);
      CHECK_EQ(a[Find(a, 6, 0)].nExperience, 500);
    }

    // A skill already at its floor pays nothing, and the next pays instead.
    {
      D2SkillXpEntryStrc a[7];
      a[0] = Entry(1, 0, 0, 1, 0);       // lowest level, nothing to give
      a[1] = Entry(2, 400, 100, 2, 1);
      for (int32_t i = 2; i < 7; i++) {
        a[i] = Entry(3, 500, 200, 100 + i, i);
      }

      CHECK_EQ(SkillXp_Drain(a, 7, 5, 50), 50);
      CHECK_EQ(a[Find(a, 7, 0)].nExperience, 0);
      CHECK_EQ(a[Find(a, 7, 1)].nExperience, 350);
    }

    // Equal levels: the skill that gained longer ago pays first.
    {
      D2SkillXpEntryStrc a[7];
      a[0] = Entry(2, 400, 100, 7, 0);
      a[1] = Entry(2, 400, 100, 3, 1);
      for (int32_t i = 2; i < 7; i++) {
        a[i] = Entry(3, 500, 200, 100 + i, i);
      }

      CHECK_EQ(SkillXp_Drain(a, 7, 5, 60), 60);
      CHECK_EQ(a[Find(a, 7, 1)].nExperience, 340);
      CHECK_EQ(a[Find(a, 7, 0)].nExperience, 400);
    }

    // Nothing asked, nothing taken; an empty list is fine.
    {
      D2SkillXpEntryStrc a[6];
      for (int32_t i = 0; i < 6; i++) {
        a[i] = Entry(2, 400, 100, i, i);
      }

      CHECK_EQ(SkillXp_Drain(a, 6, 5, 0), 0);
      CHECK_EQ(SkillXp_Drain(a, 0, 5, 100), 0);
    }

    // The gaining skill (the latest) is always among the safe ones, even at the lowest level.
    {
      D2SkillXpEntryStrc a[6];
      a[0] = Entry(1, 50, 0, 1000, 0);   // just gained
      for (int32_t i = 1; i < 6; i++) {
        a[i] = Entry(9, 5000, 4000, 10 + i, i);
      }

      SkillXp_Drain(a, 6, 5, 300);
      CHECK_EQ(a[Find(a, 6, 0)].nExperience, 50);
      CHECK_EQ(a[Find(a, 6, 1)].nExperience, 4700);   // the oldest of the rest paid
    }
}

// data/global/excel/SkillExperience.txt: tab separated, a header row (Level, Fast, Normal, Slow, Epic), then a row per level from 0.
static void TestDataFile() {
    char szPath[512];
    snprintf(szPath, sizeof(szPath), "%s/data/global/excel/SkillExperience.txt", D2_TEST_ROOT);
    FILE* pFile = fopen(szPath, "rb");
    CHECK(pFile != 0);
    if (!pFile) {
      return;
    }

    D2SkillXpRowStrc aRows[64];
    int32_t nRows = 0;
    char szLine[256];
    int32_t nLine = 0;
    while (fgets(szLine, sizeof(szLine), pFile) && nRows < 64) {
      if (nLine++ == 0) {
        CHECK(strstr(szLine, "Fast") != 0 && strstr(szLine, "Epic") != 0);
        continue;
      }

      int32_t nLevelCol, a, b, c, d;
      if (sscanf(szLine, "%d %d %d %d %d", &nLevelCol, &a, &b, &c, &d) == 5 && nLevelCol == nRows) {
        aRows[nRows].aCurve[0] = a;
        aRows[nRows].aCurve[1] = b;
        aRows[nRows].aCurve[2] = c;
        aRows[nRows].aCurve[3] = d;
        nRows++;
      }
    }

    fclose(pFile);
    CHECK(nRows >= 2);
    CHECK_EQ(nRows, 31);   // levels 0 to 30
    for (int32_t nCurve = 0; nCurve < D2_SKILLXP_CURVES; nCurve++) {
      CHECK_EQ(aRows[0].aCurve[nCurve], 0);
      CHECK_EQ(aRows[1].aCurve[nCurve], 0);   // level 1 is where a skill starts
      for (int32_t nLevel = 2; nLevel < nRows; nLevel++) {
        CHECK(aRows[nLevel].aCurve[nCurve] > aRows[nLevel - 1].aCurve[nCurve]);   // a level always costs something
      }
    }

    // the curves are ordered: Fast < Normal < Slow < Epic at every level
    for (int32_t nLevel = 2; nLevel < nRows; nLevel++) {
      for (int32_t nCurve = 1; nCurve < D2_SKILLXP_CURVES; nCurve++) {
        CHECK(aRows[nLevel].aCurve[nCurve] > aRows[nLevel].aCurve[nCurve - 1]);
      }
    }
}

static void TestPerkPoints() {
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 2, 1, 0, 0), 1);      // the default: a point a level
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 6, 1, 0, 0), 5);
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 6, 2, 0, 0), 10);     // two a level
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 6, 0, 0, 0), 0);      // none
    CHECK_EQ(SkillXp_GetPointsForLevels(6, 1, 1, 0, 0), -5);     // a lower level takes them back
    // one per 3 levels: at 3, 6, 9 ...
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 2, 1, 3, 0), 0);
    CHECK_EQ(SkillXp_GetPointsForLevels(2, 3, 1, 3, 0), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 3, 1, 3, 0), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 9, 5, 3, 0), 3);      // the per level number is not used
    CHECK_EQ(SkillXp_GetPointsForLevels(3, 4, 1, 3, 0), 0);      // the point of 3 is not paid twice
    CHECK_EQ(SkillXp_GetPointsForLevels(5, 7, 1, 3, 0), 1);      // a jump over a multiple
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 1, 1, 3, 0), 0);
    CHECK_EQ(SkillXp_GetPointsForLevels(9, 2, 1, 3, 0), -3);
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 99, 1, 1, 0), 98);    // a point every level, as 1 per level
    // walking up level by level gives what going at once does
    int32_t nTotal = 0;
    for (int32_t nLevel = 1; nLevel < 40; nLevel++) {
      nTotal += SkillXp_GetPointsForLevels(nLevel, nLevel + 1, 1, 4, 0);
    }

    CHECK_EQ(nTotal, SkillXp_GetPointsForLevels(1, 40, 1, 4, 0));
    CHECK_EQ(nTotal, 10);

    // the offset moves the levels: per 2, offset 1 gives levels 3, 5, 7
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 2, 1, 2, 1), 0);
    CHECK_EQ(SkillXp_GetPointsForLevels(2, 3, 1, 2, 1), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(3, 4, 1, 2, 1), 0);
    CHECK_EQ(SkillXp_GetPointsForLevels(4, 5, 1, 2, 1), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(6, 7, 1, 2, 1), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 7, 1, 2, 1), 3);
    // per 3, offset -1 gives levels 2, 5, 8, 11, 14
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 2, 1, 3, -1), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(2, 4, 1, 3, -1), 0);
    CHECK_EQ(SkillXp_GetPointsForLevels(4, 5, 1, 3, -1), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(7, 8, 1, 3, -1), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(10, 11, 1, 3, -1), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(13, 14, 1, 3, -1), 1);
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 14, 1, 3, -1), 5);
    // the levels a character has a point at, listed
    {
      const int32_t aExpected[5] = { 2, 5, 8, 11, 14 };
      int32_t nFound = 0;
      for (int32_t nLevel = 2; nLevel <= 14; nLevel++) {
        if (SkillXp_GetPointsForLevels(nLevel - 1, nLevel, 1, 3, -1) == 1) {
          CHECK(nFound < 5 && aExpected[nFound] == nLevel);
          nFound++;
        }
      }

      CHECK_EQ(nFound, 5);
    }

    // a big offset: nothing before the first level, then the usual steps
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 10, 1, 3, 10), 0);
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 13, 1, 3, 10), 1);   // level 13
    // levels back down take the points away, and the offset does not matter for the way there and back
    CHECK_EQ(SkillXp_GetPointsForLevels(14, 1, 1, 3, -1), -5);
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 40, 1, 4, 3) + SkillXp_GetPointsForLevels(40, 1, 1, 4, 3), 0);
    // no levels per point: the offset is not used
    CHECK_EQ(SkillXp_GetPointsForLevels(1, 6, 1, 0, 5), 5);
}

int main() {
    TestCurve();
    TestStartLevel();
    TestPrereqs();
    TestLevelWindow();
    TestDrainAmount();
    TestDrain();
    TestDataFile();
    TestPerkPoints();
    printf("%d checks, %d failed\n", gnChecks, gnFailures);
    return gnFailures ? 1 : 0;
}
