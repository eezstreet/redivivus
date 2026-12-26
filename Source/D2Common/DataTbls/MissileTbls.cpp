#include "Source/D2Common/DataTbls/MissileTbls.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/Skills/Skills.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/d2_pool.h"

#ifndef RECON_FPTD_CalcGetKeyWordToNumber_t
#define RECON_FPTD_CalcGetKeyWordToNumber_t
typedef int (__fastcall *CalcGetKeyWordToNumber_t)(char * szKey);
#endif

namespace D2Common::DATATBLS::MissileTbls {

static inline void MISSILETBLS_PadCodeTo4Chars(char * szText1, char * szText2) {
    char cLastChar;
    if (*szText1 == '\0') {
      cLastChar = ' ';
      *szText2 = ' ';
      szText2[1] = ' ';
      szText2[2] = ' ';
    } else {
      *szText2 = *szText1;
      if (szText1[1] == '\0') {
        szText2[1] = ' ';
        szText2[2] = ' ';
        szText2[3] = ' ';
        return;
      }

      szText2[1] = szText1[1];
      if (szText1[2] == '\0') {
        szText2[2] = ' ';
        szText2[3] = ' ';
        return;
      }

      szText2[2] = szText1[2];
      cLastChar = szText1[3];
      if (cLastChar == '\0') {
        szText2[3] = ' ';
        return;
      }
    }

    szText2[3] = cLastChar;
}

// 1.14d mac: 0014669f
int32_t __fastcall MapMissilesTxtKeywordToNumber(char * szKey) {
    int32_t nCmpResult = Storm::Source::SSTR::SStrCmpI(szKey, "min", 0x20);
    if (!nCmpResult) {
      return 0;
    }

    nCmpResult = Storm::Source::SSTR::SStrCmpI(szKey, "max", 0x20);
    if (!nCmpResult) {
      return 1;
    }

    nCmpResult = Storm::Source::SSTR::SStrCmpI(szKey, "rand", 0x20);
    if (!nCmpResult) {
      return 2;
    }

    nCmpResult = Storm::Source::SSTR::SStrCmpI(szKey, "skill", 0x20);
    if (!nCmpResult) {
      return 3;
    }

    nCmpResult = Storm::Source::SSTR::SStrCmpI(szKey, "miss", 0x20);
    return nCmpResult ? -1 : 4;
}

// Validates and resolves a calc-code string (szText) for a missile table column. For nCalcType==1: looks up the code in the skills link table (nLinkType==3) or missiles link table (nLinkType==4); sets *pdwParam=1 on a successful lookup, 0 on fallback via GetClassIdFromName on the misc-calc link. For other nCalcType values: packs the up-to-4-char string into a uint32 and calls GetClassIdFromName on the miss-calc link, always setting *pdwParam=0.
// 1.14d mac: 00146770
int __fastcall MISSILETBLS_ValidateCalcCode(char * szText, int * pOutHasResolvedToConstant, int nAST, int nKeywordNumber) {
    char szCode[4];
    if (nAST == 1) {
      if (nKeywordNumber == 3) {
        if (MonsterTbls::sgtDataTable.pTxtSkillsHeaderLink) {
          int nLinkIdx = Fog::Src::Excel::GetLinkNodeIndex(MonsterTbls::sgtDataTable.pTxtSkillsHeaderLink, szText, 0);
          if (nLinkIdx >= 0) {
            *pOutHasResolvedToConstant = 1;
            return nLinkIdx;
          }

          MISSILETBLS_PadCodeTo4Chars(szText, szCode);
          int nCalcId = Fog::Src::Excel::GetClassIdFromName(MonsterTbls::sgtDataTable.pTxtSkillCalcLink, *(int*)szCode, 1);
          *pOutHasResolvedToConstant = 0;
          return nCalcId;
        }
      } else if (nKeywordNumber == 4) {
        if (MonsterTbls::sgtDataTable.pTxtMissilesLink) {
          int nLinkIdx = Fog::Src::Excel::GetLinkNodeIndex(MonsterTbls::sgtDataTable.pTxtMissilesLink, szText, 0);
          if (nLinkIdx >= 0) {
            *pOutHasResolvedToConstant = 1;
            return nLinkIdx;
          }
        }

        MISSILETBLS_PadCodeTo4Chars(szText, szCode);
        int nCalcId = Fog::Src::Excel::GetClassIdFromName(MonsterTbls::sgtDataTable.pTxtMissCalcLink, *(int*)szCode, 1);
        *pOutHasResolvedToConstant = 0;
        return nCalcId;
      }
    }

    MISSILETBLS_PadCodeTo4Chars(szText, szCode);
    int nCalcId = Fog::Src::Excel::GetClassIdFromName(MonsterTbls::sgtDataTable.pTxtMissCalcLink, *(int*)szCode, 1);
    *pOutHasResolvedToConstant = 0;
    return nCalcId;
}

// 1.14d mac: 00146928
void __fastcall MissileCalcLinker(char * pSrc, void * pRecord, int32_t nOffset, int32_t nSize, int32_t nTxtRow, int32_t nTxtColumn) {
    uint32_t nCalcCodeSize;
    int32_t nParsedLen;
    uint8_t byCalcBuf[1024];
    if (!pRecord) {
      return;
    }
    if (!pSrc) {
      *(uint32_t*)(nOffset + (char*)pRecord) = -1;
      return;
    }

    nCalcCodeSize = Fog::Skills::SKILLS_ParseCalcExpression(pSrc, byCalcBuf, 0x400, (CalcGetKeyWordToNumber_t)MapMissilesTxtKeywordToNumber, nullptr, MISSILETBLS_ValidateCalcCode);
    if ((int)nCalcCodeSize <= 0) {
      *(uint32_t*)(nOffset + (char*)pRecord) = -1;
      return;
    }

    nParsedLen = DataTbls::DATATBLS_AppendDataToBuffer(&MonsterTbls::sgtDataTable.pMissCode, &MonsterTbls::sgtDataTable.nMissCodeSize, &MonsterTbls::sgtDataTable.nMissCodeCapacity, byCalcBuf, nCalcCodeSize);
    *(int32_t*)(nOffset + (char*)pRecord) = nParsedLen;
    return;
}

// Validates a single field of a D2MissilesTxt row (indexed by nMissileIdx) against [nMinVal, nMaxVal] and clamps it in-place if out of range. Reads the field via eFieldType (0=signed byte, 1=unsigned byte, 2=signed short, 3=unsigned short, 4=uint32) at nFieldOffset into the Missile sub-struct. On violation, walks pFieldDescArray to find the matching descriptor, then writes back the clamped value at the same offset and width.
static __inline int __stdcall MISSILETBLS_ValidateAndClampField(uint32_t eFieldType, int nMinVal, int nMaxVal, int32_t nFieldOffset, D2BinFieldInputStrc * pFieldDescArray, int32_t nMissileIdx) {
    D2MissilesTxt* pMissileTxt = nMissileIdx < 0 || nMissileIdx >= ITEMS::Items::sgptDataTable->nTxtMissilesSize ? 0 : ITEMS::Items::sgptDataTable->pTxtMissiles + nMissileIdx;
    int nValue = 0;
    switch (eFieldType) {
      case 0:
        nValue = *(char*)((intptr_t)&pMissileTxt->Missile + nFieldOffset);
      break;
      case 1:
        nValue = *(uint8_t*)((intptr_t)&pMissileTxt->Missile + nFieldOffset);
      break;
      case 2:
        nValue = *(short int*)((intptr_t)&pMissileTxt->Missile + nFieldOffset);
      break;
      case 3:
        nValue = *(uint16_t*)((intptr_t)&pMissileTxt->Missile + nFieldOffset);
      break;
      case 4:
        nValue = *(int*)((intptr_t)&pMissileTxt->Missile + nFieldOffset);
      break;
    }

    if (nValue < nMinVal || nValue > nMaxVal) {
      int nField = 0;
      while (pFieldDescArray[nField].eType != eD2BinFieldInputType::FIELDTYPE_END && pFieldDescArray[nField].nOffset != nFieldOffset) {
        nField++;
      }

      nValue = (nValue > nMinVal ? nValue : nMinVal) < nMaxVal ? (nValue > nMinVal ? nValue : nMinVal) : nMaxVal;
      switch (eFieldType) {
        case 0:
        case 1:
          *(char*)((intptr_t)&pMissileTxt->Missile + nFieldOffset) = (char)nValue;
        return nValue;
        case 2:
        case 3:
          *(short int*)((intptr_t)&pMissileTxt->Missile + nFieldOffset) = (short int)nValue;
        return nValue;
        case 4:
          *(int*)((intptr_t)&pMissileTxt->Missile + nFieldOffset) = nValue;
        return nValue;
      }
    }
    return nValue;
}

// Builds the 148-column field-descriptor table for Missiles.txt (boolean bit-flags packed at offset 4, client/server Do/Hit/Dmg function-pointer columns, param/calc columns wired through MissileCalcLinker, sub-missile and overlay name links, damage/elemental-damage-by-level rows, velocity/accel, graphics, and collision columns) and compiles it into sgtDataTable.pTxtMissiles via CompileTxt (row stride 0x1a4). Post-compile: clamps each row's CollideType into 0..8. Finally serializes the compiled missile code table to a bin file via TXT_SaveTableToBinFile ("misscode"). __fastcall, pMemory = data-table pool. Called once at data-table load.
// @sourcefile .\DATATBLS\MissileTbls.cpp
// 1.14d mac: 001469f9
void __fastcall TXT_AllocTxt_missiles(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc missiles[148] = {
      {"Missile", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"LastCollide", eD2BinFieldInputType::FIELDTYPE_BIT, 0, 4, 0},
      {"Explosion", eD2BinFieldInputType::FIELDTYPE_BIT, 1, 4, 0},
      {"Pierce", eD2BinFieldInputType::FIELDTYPE_BIT, 2, 4, 0},
      {"CanSlow", eD2BinFieldInputType::FIELDTYPE_BIT, 3, 4, 0},
      {"CanDestroy", eD2BinFieldInputType::FIELDTYPE_BIT, 4, 4, 0},
      {"NoMultiShot", eD2BinFieldInputType::FIELDTYPE_BIT, 0xc, 4, 0},
      {"NoUniqueMod", eD2BinFieldInputType::FIELDTYPE_BIT, 0xd, 4, 0},
      {"ClientSend", eD2BinFieldInputType::FIELDTYPE_BIT, 5, 4, 0},
      {"GetHit", eD2BinFieldInputType::FIELDTYPE_BIT, 6, 4, 0},
      {"SoftHit", eD2BinFieldInputType::FIELDTYPE_BIT, 7, 4, 0},
      {"ApplyMastery", eD2BinFieldInputType::FIELDTYPE_BIT, 8, 4, 0},
      {"ReturnFire", eD2BinFieldInputType::FIELDTYPE_BIT, 9, 4, 0},
      {"Town", eD2BinFieldInputType::FIELDTYPE_BIT, 10, 4, 0},
      {"SrcTown", eD2BinFieldInputType::FIELDTYPE_BIT, 0xb, 4, 0},
      {"pCltDoFunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 8, 0},
      {"pCltHitFunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 10, 0},
      {"pSrvDoFunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xc, 0},
      {"pSrvHitFunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xe, 0},
      {"pSrvDmgFunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x10, 0},
      {"Param1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"Param2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"Param3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"Param4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"Param5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"SrvCalc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x80, (void*)MissileCalcLinker},
      {"CltParam1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0},
      {"CltParam2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"CltParam3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0},
      {"CltParam4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0},
      {"CltParam5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0},
      {"CltCalc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x84, (void*)MissileCalcLinker},
      {"sHitPar1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"sHitPar2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"sHitPar3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0},
      {"SHitCalc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x88, (void*)MissileCalcLinker},
      {"cHitPar1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"cHitPar2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0},
      {"cHitPar3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0},
      {"CHitCalc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x8c, (void*)MissileCalcLinker},
      {"dParam1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x78, 0},
      {"dParam2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x7c, 0},
      {"DmgCalc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x90, (void*)MissileCalcLinker},
      {"TravelSound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x12, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"HitSound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x14, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"ProgSound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x34, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"ProgOverlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x36, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"ExplosionMissile", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x16, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"SubMissile1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x18, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"SubMissile2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1a, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"SubMissile3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1c, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"HitSubMissile1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x24, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"HitSubMissile2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x26, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"HitSubMissile3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x28, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"HitSubMissile4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x2a, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"CltSubMissile1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1e, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"CltSubMissile2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x20, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"CltSubMissile3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x22, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"CltHitSubMissile1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x2c, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"CltHitSubMissile2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x2e, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"CltHitSubMissile3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x30, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"CltHitSubMissile4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x32, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"ResultFlags", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xac, 0},
      {"HitFlags", eD2BinFieldInputType::FIELDTYPE_UINT, 0, 0xa8, 0},
      {"HitClass", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x94, 0},
      {"Range", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x96, 0},
      {"LevRange", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x98, 0},
      {"KnockBack", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xae, 0},
      {"animrate", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xa0, 0},
      {"xoffset", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xa2, 0},
      {"yoffset", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xa4, 0},
      {"zoffset", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xa6, 0},
      {"MissileSkill", eD2BinFieldInputType::FIELDTYPE_BIT, 0xf, 4, 0},
      {"Skill", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x194, &MonsterTbls::sgtDataTable.pTxtSkillsHeaderLink},
      {"MinDamage", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb0, 0},
      {"MinLevDam1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb8, 0},
      {"MinLevDam2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xbc, 0},
      {"MinLevDam3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc0, 0},
      {"MinLevDam4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc4, 0},
      {"MinLevDam5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 200, 0},
      {"MaxDamage", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb4, 0},
      {"MaxLevDam1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xcc, 0},
      {"MaxLevDam2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd0, 0},
      {"MaxLevDam3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd4, 0},
      {"MaxLevDam4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd8, 0},
      {"MaxLevDam5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xdc, 0},
      {"DmgSymPerCalc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xe0, (void*)MissileCalcLinker},
      {"EType", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0xe4, &MonsterTbls::sgtDataTable.pTxtElemTypesLink},
      {"EMin", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe8, 0},
      {"MinELev1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf0, 0},
      {"MinELev2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf4, 0},
      {"MinELev3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf8, 0},
      {"MinELev4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xfc, 0},
      {"MinELev5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x100, 0},
      {"EMax", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xec, 0},
      {"MaxELev1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x104, 0},
      {"MaxELev2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x108, 0},
      {"MaxELev3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10c, 0},
      {"MaxELev4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x110, 0},
      {"MaxELev5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x114, 0},
      {"EDmgSymPerCalc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x118, (void*)MissileCalcLinker},
      {"ELen", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x11c, 0},
      {"ELevLen1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x120, 0},
      {"ELevLen2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x124, 0},
      {"ELevLen3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x128, 0},
      {"CltSrcTown", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 300, 0},
      {"SrcDamage", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12d, 0},
      {"SrcMissDmg", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12e, 0},
      {"Half2HSrc", eD2BinFieldInputType::FIELDTYPE_BIT, 0xe, 4, 0},
      {"Vel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9a, 0},
      {"VelLev", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9b, 0},
      {"MaxVel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9c, 0},
      {"Accel", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x9e, 0},
      {"Holy", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12f, 0},
      {"Light", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x130, 0},
      {"Flicker", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x131, 0},
      {"Red", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x132, 0},
      {"Green", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x133, 0},
      {"Blue", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x134, 0},
      {"InitSteps", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x135, 0},
      {"Activate", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x136, 0},
      {"LoopAnim", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x137, 0},
      {"CelFile", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0x138, 0},
      {"AnimLen", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x178, 0},
      {"RandStart", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x17c, 0},
      {"SubLoop", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x180, 0},
      {"SubStart", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x181, 0},
      {"SubStop", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x182, 0},
      {"CollideType", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x183, 0},
      {"CollideKill", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x186, 0},
      {"BreakObjects", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x18f, 0}, //@ 1 = the missile breaks breakable objects (barrels, urns and similar) that it hits.
      {"CollideFriend", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x187, 0},
      {"Collision", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x184, 0},
      {"ClientCol", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x185, 0},
      {"NextHit", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x188, 0},
      {"NextDelay", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x189, 0},
      {"Size", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x18a, 0},
      {"ToHit", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x18b, 0},
      {"AlwaysExplode", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x18c, 0},
      {"Trans", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x18d, 0},
      {"Qty", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x18e, 0}, //@ Read by the game, the original data sets it to 1 for some missiles. Its effect is not documented.
      {"SpecialSetup", eD2BinFieldInputType::FIELDTYPE_INT, 0, 400, 0}, //@ 1 = the missile runs a special setup routine when it is created.
      {"HitShift", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x196, 0},
      {"NumDirections", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a0, 0},
      {"AnimSpeed", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a1, 0},
      {"LocalBlood", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a2, 0},
      {"DamageRate", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x19c, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtMissilesLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MissileTbls.cpp", 0x189);
    MonsterTbls::sgtDataTable.pTxtMissiles = (D2MissilesTxt*)DataTbls::CompileTxt(pMemory, "missiles", missiles, &MonsterTbls::sgtDataTable.nTxtMissilesSize, 0x1a4);
    for (int nMissileIdx = 0; nMissileIdx < MonsterTbls::sgtDataTable.nTxtMissilesSize; nMissileIdx++) {
      MISSILETBLS_ValidateAndClampField(1, 0, 8, 0x183, missiles, nMissileIdx);
    }

    DataTbls::TXT_SaveTableToBinFile(pMemory, "misscode", (D2ArchiveStrc**)&MonsterTbls::sgtDataTable.pMissCode, &MonsterTbls::sgtDataTable.nMissCodeSize, &MonsterTbls::sgtDataTable.nMissCodeCapacity);
}

// @sourcefile .\DATATBLS\MissileTbls.cpp
// 1.14d mac: 00146b5b
void __stdcall MISSILETBLS_FreeTxt() {
    if (MonsterTbls::sgtDataTable.pMissCode) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pMissCode, ".\\DATATBLS\\MissileTbls.cpp", 0x19e);
      MonsterTbls::sgtDataTable.pMissCode = 0;
    }

    MonsterTbls::sgtDataTable.nMissCodeSize = 0;
    MonsterTbls::sgtDataTable.nMissCodeCapacity = 0;
    if (MonsterTbls::sgtDataTable.pTxtMissiles) {
      DataTbls::UnloadBin(MonsterTbls::sgtDataTable.pTxtMissiles);
    }
    if (MonsterTbls::sgtDataTable.pTxtMissilesLink) {
      Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtMissilesLink);
    }

    MonsterTbls::sgtDataTable.nTxtMissilesSize = 0;
}

// 1.14d mac: 00146be8
int32_t __stdcall MISSILETBLS_CalculateVelocity(int32_t nMissileId, int32_t nLevel) {
    D2MissilesTxt* pMissileTxt;
    pMissileTxt = nMissileId >= 0 && nMissileId < MonsterTbls::sgtDataTable.nTxtMissilesSize ? MonsterTbls::sgtDataTable.pTxtMissiles + nMissileId : nullptr;
    if (pMissileTxt) {
      int nVelLevProduct;
      nVelLevProduct = (uint32_t)pMissileTxt->VelLev * nLevel;
      return nVelLevProduct / 8 + (uint32_t)pMissileTxt->Vel;
    }

    return 0;
}

static void * keep_00661a30 = (0 ? (MISSILETBLS_ValidateAndClampField(*(uint32_t *)0, *(int *)0, *(int *)0, *(int32_t *)0, *(D2BinFieldInputStrc * *)0, *(int32_t *)0), (void *)0) : (void *)0);

} // namespace D2Common::DATATBLS::MissileTbls