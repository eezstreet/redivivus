#include "Source/D2Client/Utils.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Headers/d2_platform.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


namespace D2Client::_Utils {

// 1.14d mac: 00100894
void __fastcall UTILS_OnUnitModeChange_NoOp(D2UnitStrc * pUnit) {

}

// 1.14d mac: 00100899
void __fastcall ANIM_OnSkillCastStub(D2UnitStrc * pUnit, D2UnitStrc * pTargetUnit) {

}

// 1.14d mac: 000977c5
int32_t __fastcall RollRandomNumerUpToArgument(int32_t nNumber) {
    return D2_SeedRollLimited(&UNIT::Player::GetPlayerUnit_UI()->sSeed, nNumber);
}

// 1.14d mac: 00097805
int32_t __fastcall RollRandomNumber(int32_t nMin, int32_t nMax) {
    int32_t nRoll = RollRandomNumerUpToArgument(nMax - nMin + 1);
    return nRoll + nMin;
}

int32_t __fastcall RollRandomNumberTimesTwo(int32_t nRange) {
    int32_t nRoll = RollRandomNumerUpToArgument(nRange * 2 + 1);
    return nRoll - nRange;
}

// 1.14d mac: 00097843
float __stdcall CalculateHypotenuse(float a, float b) {
    a = b * b + a * a;
    long double fVar1 = sqrt((double)a);
    return (float)fVar1;
}

float __stdcall CalculateHypotenusePowered(float fX, float fY) {
    return fY * fY + fX * fX;
}

} // namespace D2Client::_Utils