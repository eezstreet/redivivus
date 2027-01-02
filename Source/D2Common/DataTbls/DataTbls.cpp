#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/D2CharStatsTxt.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Common/DataTbls/AnimTbls.h"
#include "Source/D2Common/DataTbls/ArenaTbls.h"
#include "Source/D2Common/DataTbls/BeltsTbls.h"
#include "Source/D2Common/DataTbls/FieldTbls.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Common/DataTbls/LvlTbls.h"
#include "Source/D2Common/DataTbls/MissileTbls.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/DataTbls/ObjectTbls.h"
#include "Source/D2Common/DataTbls/OverlayTbls.h"
#include "Source/D2Common/DataTbls/TokTbls.h"
#include "Source/D2Common/Txt/Cube.h"
#include "Source/D2Common/Waypoints.h"
#include "Source/D2Common/Skills/Skills.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/Logging/ProfCore.data.h"
#include "Source/D2Headers/D2Arch.h"
#include "Source/D2Headers/d2_pool.h"

#ifndef D2_REALLOC_POOL_AT
#define D2_REALLOC_POOL_AT(pPool, p, size, szFile, nLine) Fog::Memory::ReAllocServerMemory((pPool), (p), (size), (szFile), (nLine), 0)
#endif

static_assert(sizeof(void*) != 4 || sizeof(::D2SkillsPerClassCounter) == 0x1c, "D2_NEW_AT(D2SkillsPerClassCounter): the 32-bit layout must be the 0x1c bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(D2AllStatesDataTbl) == 0x2, "D2AllStatesDataTbl is 0x2 bytes on x86");
static_assert(sizeof(void*) != 4 || sizeof(D2PassiveSkillsPerClassStrc) == 0x2, "D2PassiveSkillsPerClassStrc is 0x2 bytes on x86");

namespace D2Common::DATATBLS::DataTbls {

static void DATATBLS_NormalizeCodeTo4Chars(char * szText1, char * szText2) {
    char cChar;
    if (*szText1 == '\0') {
      cChar = ' ';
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
      cChar = szText1[3];
      if (cChar == '\0') {
        szText2[3] = ' ';
        return;
      }
    }

    szText2[3] = cChar;
}

int32_t __fastcall DATATBLS_LookupStringId(char * szKey) {
    uint16_t* pwszResult;
    uint32_t nStringId = D2Lang::StrTable::strtable::STRTABLE_LookupString((uint8_t*)szKey, &pwszResult);
    if (!(uint16_t)nStringId) {
      nStringId = 0x1506;
    }

    return nStringId;
}

uint32_t __stdcall DATATBLS_GetCompCodeByIndex(int32_t nIndex) {
    if (nIndex >= MonsterTbls::sgtDataTable.nTxtCompCodeSize) {
      return 0;
    }

    return *(uint32_t*)MonsterTbls::sgtDataTable.pTxtCompCode[nIndex].code;
}

DWORD __stdcall TXT_Experience_GetLineLevel(int32_t ePlayerClass, int32_t nLevel) {
    if (ePlayerClass < 0 || ePlayerClass >= 7) {
      ePlayerClass = 0;
    }

    return MonsterTbls::sgtDataTable.pTxtExperience[nLevel + 1].Class[ePlayerClass];
}

// Returns experience.txt row 0 (the MaxLvl row) Class[ePlayerClass], falling back to Class[0] outside 0..6.
// Evidence: reads only [pTxtExperience + class*4]; callers clamp levels to it (006442a0, 0062b5b0, 0057eb10).
D2_INLINE int32_t __stdcall TXT_Experience_GetMaxLevel(int32_t ePlayerClass) {
    if (ePlayerClass < 0 || ePlayerClass >= eD2PlayerClassID::CLASS_COUNT) {
      ePlayerClass = 0;
    }

    return MonsterTbls::sgtDataTable.pTxtExperience->Class[ePlayerClass];
}

// Computes nLevel (EAX) throughout the search loop and falls to bare return; the two known callers (UpdateGameInfo, SERVER_PlayerUpdateExperience) both feed the result straight into an unassigned nNewLevel used to gate a level-up branch.
int __stdcall DATATBLS_GetLevelFromExperience(int32_t ePlayerClass, uint32_t nExperience) {
    if (ePlayerClass < 0 || ePlayerClass >= eD2PlayerClassID::CLASS_COUNT) {
      ePlayerClass = 0;
    }

    D2ExperienceTxt* pExperienceTxt = MonsterTbls::sgtDataTable.pTxtExperience;
    int32_t nMaxLevel = TXT_Experience_GetMaxLevel(ePlayerClass);
    int32_t nLevel = 0;
    while (nExperience >= (uint32_t)pExperienceTxt[nLevel + 1].Class[ePlayerClass] && nLevel < nMaxLevel) {
      nLevel++;
    }

    return nLevel;
}

// @sourcefile .\DATATBLS\DataTbls.cpp
int32_t __fastcall DATATBLS_AppendDataToBuffer(void * * ppBuffer, int * pnSize, int * pnCapacity, void * pSrc, uint32_t nSize) {
    while ((int)(*pnSize + nSize) >= *pnCapacity) {
      void* pRealloced;
      *pnCapacity += 0x400;
      if (*pnCapacity >= 0x7fffffff) {
        return 0;
      }

      pRealloced = D2_REALLOC_POOL_AT(nullptr, *ppBuffer, *pnCapacity, ".\\DATATBLS\\DataTbls.cpp", 0x292);
      *ppBuffer = pRealloced;
    }

    int nOffset = *pnSize;
    memcpy((void*)((char*)*ppBuffer + nOffset), pSrc, nSize);
    *pnSize += nSize;
    return nOffset;
}

int __fastcall DATATBLS_CalcExpr_ParseTokenType(char * szKey) {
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
    if (!nCmpResult) {
      return 4;
    }

    nCmpResult = Storm::Source::SSTR::SStrCmpI(szKey, "stat", 0x20);
    if (!nCmpResult) {
      return 5;
    }

    nCmpResult = Storm::Source::SSTR::SStrCmpI(szKey, "sklvl", 0x20);
    return nCmpResult ? -1 : 6;
}

int __fastcall DATATBLS_CalcExpr_GetArgCount(int nFunctionIndex) {
    return nFunctionIndex == 6 ? 3 : 2;
}

// Resolves a text code to a table row index for the given code type/subtype. For nCodeType==1 it dispatches on nSubType: 3=skills link, 4=missiles link, 5=itemstatcost link (with special-cased base/mod/accr names), 6=skill-calc link; on link-table miss it normalizes szText to a packed 4-char code and looks it up via Excel link tables. Writes the resolved type tag into *pdwOutType (1 = found via link index, 0 = resolved via class-id/code fallback). Returns the table index (or -1/0 on failure). __fastcall.
int __fastcall DATATBLS_LookupCalcCode(char * szText, int * pOutHasResolvedToConstant, int nAST, int nKeywordNumber) {
    int32_t nResult;
    char cFirstChar;
    if (nAST == 1) {
      int nLinkIndex;
      switch (nKeywordNumber) {
        case 3:
          if (MonsterTbls::sgtDataTable.pTxtSkillsLink && (nLinkIndex = Fog::Src::Excel::GetLinkNodeIndex(MonsterTbls::sgtDataTable.pTxtSkillsLink, szText, 0)) >= 0) {
            *pOutHasResolvedToConstant = 1;
            return nLinkIndex;
          }
          DATATBLS_NormalizeCodeTo4Chars(szText, (char*)&nAST);
          nResult = Fog::Src::Excel::GetClassIdFromName(MonsterTbls::sgtDataTable.pTxtSkillCalcLink, nAST, 1);
          *pOutHasResolvedToConstant = 0;
          return nResult;
        case 4:
          if (MonsterTbls::sgtDataTable.pTxtMissilesLink && (nLinkIndex = Fog::Src::Excel::GetLinkNodeIndex(MonsterTbls::sgtDataTable.pTxtMissilesLink, szText, 0)) >= 0) {
            *pOutHasResolvedToConstant = 1;
            return nLinkIndex;
          }
          DATATBLS_NormalizeCodeTo4Chars(szText, (char*)&nAST);
          nResult = Fog::Src::Excel::GetClassIdFromName(MonsterTbls::sgtDataTable.pTxtMissCalcLink, nAST, 1);
          *pOutHasResolvedToConstant = 0;
          return nResult;
        case 5:
          if (MonsterTbls::sgtDataTable.pTxtItemStatCostLink && (nLinkIndex = Fog::Src::Excel::GetLinkNodeIndex(MonsterTbls::sgtDataTable.pTxtItemStatCostLink, szText, 0)) >= 0) {
            *pOutHasResolvedToConstant = 1;
            return nLinkIndex;
          }
          if (!Storm::Source::SSTR::SStrCmpI(szText, "base", 0x20)) {
            *pOutHasResolvedToConstant = 0;
            return 1;
          }
          if (!Storm::Source::SSTR::SStrCmpI(szText, "mod", 0x20)) {
            *pOutHasResolvedToConstant = 0;
            return 2;
          }
          Storm::Source::SSTR::SStrCmpI(szText, "accr", 0x20);
          *pOutHasResolvedToConstant = 0;
          return 0;
        case 6:
          if (MonsterTbls::sgtDataTable.pTxtSkillsLink && (nLinkIndex = Fog::Src::Excel::GetLinkNodeIndex(MonsterTbls::sgtDataTable.pTxtSkillsLink, szText, 0)) >= 0) {
            *pOutHasResolvedToConstant = 1;
            return nLinkIndex;
          }
          DATATBLS_NormalizeCodeTo4Chars(szText, (char*)&nAST);
          nResult = Fog::Src::Excel::GetClassIdFromName(MonsterTbls::sgtDataTable.pTxtSkillCalcLink, nAST, 1);
          *pOutHasResolvedToConstant = 0;
          return nResult;
      }
    }

    char cChar;
    cFirstChar = *szText;
    if (cFirstChar == '\0') {
      cChar = ' ';
      ((char*)&nAST)[0] = cChar;
      ((char*)&nAST)[1] = cChar;
      ((char*)&nAST)[2] = cChar;
      ((char*)&nAST)[3] = cChar;
    } else {
      ((char*)&nAST)[0] = cFirstChar;
      if (szText[1] == '\0') {
        cChar = ' ';
        ((char*)&nAST)[1] = cChar;
        ((char*)&nAST)[2] = cChar;
        ((char*)&nAST)[3] = cChar;
      } else {
        ((char*)&nAST)[1] = szText[1];
        if (szText[2] == '\0') {
          cChar = ' ';
          ((char*)&nAST)[2] = cChar;
          ((char*)&nAST)[3] = cChar;
        } else {
          ((char*)&nAST)[2] = szText[2];
          ((char*)&nAST)[3] = ' ';
          if (szText[3] != '\0') {
            ((char*)&nAST)[3] = szText[3];
          }
        }
      }
    }

    nResult = Fog::Src::Excel::GetClassIdFromName(MonsterTbls::sgtDataTable.pTxtSkillCalcLink, nAST, 1);
    *pOutHasResolvedToConstant = 0;
    return nResult;
}

void __fastcall DATATBLS_CompileSkillCode(char * szText, char * pRecord, int32_t nOffset, int32_t nSize, int32_t nTxtRow, int32_t nTxtColumn) {
    uint32_t nByteCodeLen;
    uint32_t nCompiledLen;
    uint8_t aByteCodeBuf[1024];
    if (!pRecord) {
      return;
    }
    if (!szText) {
      *(uint32_t*)(pRecord + nOffset) = -1;
      return;
    }

    nByteCodeLen = Fog::Skills::SKILLS_ParseCalcExpression(szText, aByteCodeBuf, 0x400, DATATBLS_CalcExpr_ParseTokenType, DATATBLS_CalcExpr_GetArgCount, DATATBLS_LookupCalcCode);
    if ((int)nByteCodeLen <= 0) {
      *(uint32_t*)(pRecord + nOffset) = -1;
      return;
    }

    nCompiledLen = DATATBLS_AppendDataToBuffer(&MonsterTbls::sgtDataTable.pSkillsCode, &MonsterTbls::sgtDataTable.nSkillsCodeSize, &MonsterTbls::sgtDataTable.nSkillsCodeCapacity, aByteCodeBuf, nByteCodeLen);
    *(uint32_t*)(pRecord + nOffset) = nCompiledLen;
}

void __fastcall DATATBLS_CompileSkillDescCode(char * szText, char * pRecord, int32_t nOffset, int32_t nSize, int32_t nTxtRow, int32_t nTxtColumn) {
    uint32_t nByteCodeLen;
    uint32_t nCompiledLen;
    uint8_t aByteCodeBuf[1024];
    if (!pRecord) {
      return;
    }
    if (!szText) {
      *(uint32_t*)(pRecord + nOffset) = -1;
      return;
    }

    nByteCodeLen = Fog::Skills::SKILLS_ParseCalcExpression(szText, aByteCodeBuf, 0x400, DATATBLS_CalcExpr_ParseTokenType, DATATBLS_CalcExpr_GetArgCount, DATATBLS_LookupCalcCode);
    if ((int)nByteCodeLen <= 0) {
      *(uint32_t*)(pRecord + nOffset) = -1;
      return;
    }

    nCompiledLen = DATATBLS_AppendDataToBuffer(&MonsterTbls::sgtDataTable.pSkillDescCode, &MonsterTbls::sgtDataTable.nSkillDescCodeSize, &MonsterTbls::sgtDataTable.nSkillDescCodeCapacity, aByteCodeBuf, nByteCodeLen);
    *(uint32_t*)(pRecord + nOffset) = nCompiledLen;
}

D2AnimDataStrc * __stdcall TXT_AnimTbls_Get() {
    return MonsterTbls::sgtDataTable.pAnimTbls;
}

D2DifficultyLevelsTxt * __stdcall GetDifficultyLevels(int32_t nDifficulty) {
    int nIndex = nDifficulty <= 0 ? 0 : nDifficulty;
    if (nIndex >= MonsterTbls::sgtDataTable.nTxtDifficultyLevelsSize - 1) {
      nIndex = MonsterTbls::sgtDataTable.nTxtDifficultyLevelsSize - 1;
    }

    return MonsterTbls::sgtDataTable.pTxtDifficultyLevels + nIndex;
}

void __fastcall DATATBLS_BuildStatesDataBitMask(D2StatesDataTbls * pStatesData, uint32_t nFlagBit) {
    D2StatesTxt* pTxtStates = MonsterTbls::sgtDataTable.pTxtStates;
    for (uint32_t nStateIdx = 0; (int)nStateIdx < MonsterTbls::sgtDataTable.nTxtStatesSize; nStateIdx++) {
      if ((uint8_t)Fog::BitBuffer::gadwBitMasks[nFlagBit & 7] & *((uint8_t*)pTxtStates[nStateIdx].overlay + ((int)nFlagBit >> 3) + 0xe)) {
        pStatesData->nStateBitmask[(int)nStateIdx >> 5] |= Fog::BitBuffer::gadwBitMasks[nStateIdx & 0x1f];
      }
    }
}

// @sourcefile .\DATATBLS\DataTbls.cpp
void __fastcall DATATBLS_BuildStatesDataList(D2AllStatesDataTbl * * ppAllStatesData, short * pCounter, uint32_t nFlag) {
    D2AllStatesDataTbl* pAllStates = (D2AllStatesDataTbl*)D2_ALLOC_POOL_AT(nullptr, MonsterTbls::sgtDataTable.nTxtStatesSize * sizeof(D2AllStatesDataTbl), ".\\DATATBLS\\DataTbls.cpp", 0x64b);
    *ppAllStatesData = pAllStates;
    memset(pAllStates, 0, MonsterTbls::sgtDataTable.nTxtStatesSize * sizeof(D2AllStatesDataTbl));
    D2StatesTxt* pTxtStates = MonsterTbls::sgtDataTable.pTxtStates;
    *pCounter = 0;
    for (int nStateIdx = 0; nStateIdx < MonsterTbls::sgtDataTable.nTxtStatesSize; nStateIdx++) {
      if (((uint8_t*)pTxtStates[nStateIdx].overlay)[((int)nFlag >> 3) + 0xe] & Fog::BitBuffer::gadwBitMasks[nFlag & 7]) {
        (*ppAllStatesData)[*pCounter].nStateId = (short int)nStateIdx;
        (*pCounter)++;
      }
    }
}

// @sourcefile .\DATATBLS\DataTbls.cpp
void __fastcall TXT_States_AllocItemTypesStateDataTable(D2AllStatesDataTbl * * ppAllStatesData, short * pCounter, int32_t nOffset) {
    D2AllStatesDataTbl* pAllocTable = (D2AllStatesDataTbl*)D2_ALLOC_POOL_AT(nullptr, MonsterTbls::sgtDataTable.nTxtStatesSize * sizeof(D2AllStatesDataTbl), ".\\DATATBLS\\DataTbls.cpp", 0x662);
    *ppAllStatesData = pAllocTable;
    memset(pAllocTable, 0, MonsterTbls::sgtDataTable.nTxtStatesSize * sizeof(D2AllStatesDataTbl));
    D2StatesTxt* pTxtStates = MonsterTbls::sgtDataTable.pTxtStates;
    *pCounter = 0;
    int nStateIdx = 0;
    if (MonsterTbls::sgtDataTable.nTxtStatesSize <= 0) {
      return;
    }

    short int* pItemTypeField = (short int*)((char*)pTxtStates->overlay + nOffset - 2);
    do {
      if (*pItemTypeField > 0) {
        (*ppAllStatesData)[*pCounter].nStateId = (short int)nStateIdx;
        (*pCounter)++;
      }

      nStateIdx++;
      pItemTypeField += 0x1e;
    } while (nStateIdx < MonsterTbls::sgtDataTable.nTxtStatesSize);
}

void __stdcall StoreDataTables(char * szFileName, void * pWriteBuffer, size_t nSize, uint32_t nRecordCount) {
    char szFilePath[260];
    // The compiled .bin is read straight back through the file system (-direct) or the MPQs, so it has to land beside the exe, not in the working directory
    // (which is the project folder under a debugger). If it cannot be written, the stock .bin from the MPQs is loaded instead and the edited .txt is ignored.
    char szDir[260];
    GetModuleFileNameA(nullptr, szDir, sizeof(szDir));
    char* pSlash = strrchr(szDir, '\\');
    if (pSlash) {
      *pSlash = 0;
    }
    strcat(szDir, "\\data");
    CreateDirectoryA(szDir, nullptr);
    strcat(szDir, "\\global");
    CreateDirectoryA(szDir, nullptr);
    strcat(szDir, "\\excel");
    CreateDirectoryA(szDir, nullptr);
    wsprintfA(szFilePath, "%s\\%s", szDir, szFileName);
    FILE* _File = fopen(szFilePath, "wb");
    if (_File) {
      fwrite(&nRecordCount, 4, 1, _File);
      fwrite(pWriteBuffer, nSize, 1, _File);
      fclose(_File);
    }
}

// @sourcefile .\DATATBLS\DataTbls.cpp
void * __fastcall ARCHIVE_LoadDataTables(D2PoolManagerStrc * pMemory, char * szTableName, char * szExtension, uint32_t * pSize, char * szFile, int32_t nLine) {
    char szFilePath[260];
    /* LPCSTR param_2 for wsprintfA */ /* LPSTR param_1 for wsprintfA */ wsprintfA(szFilePath, "%s\\%s%s", "DATA\\GLOBAL\\EXCEL", szTableName, szExtension);
    void* pDVar1 = Fog::Src::ArchiveFile::D2FILE_AllocAndLoadD2File(pMemory, szFilePath, pSize, ".\\DATATBLS\\DataTbls.cpp", 0x82f);
    return pDVar1;
}

// With -direct, a loose .bin written by an earlier -txt run beats the MPQ's, but it goes stale as soon as its .txt is edited. True when a loose .txt
// beside the exe is newer than the loose .bin (or the .bin is missing), so that run compiles the .txt instead of loading the old .bin.
static BOOL DATATBLS_LooseTxtIsNewer(const char * szTableName) {
    char szPath[260];
    GetModuleFileNameA(nullptr, szPath, sizeof(szPath));
    char* pSlash = strrchr(szPath, '\\');
    if (!pSlash) {
      return 0;
    }

    pSlash[1] = 0;
    const char* szFile = !_stricmp(szTableName, "leveldefs") ? "levels" : szTableName;
    char szTxt[260];
    char szBin[260];
    _snprintf(szTxt, sizeof(szTxt), "%sdata\\global\\excel\\%s.txt", szPath, szFile);
    _snprintf(szBin, sizeof(szBin), "%sdata\\global\\excel\\%s.bin", szPath, szFile);
    szTxt[sizeof(szTxt) - 1] = 0;
    szBin[sizeof(szBin) - 1] = 0;
    WIN32_FILE_ATTRIBUTE_DATA sTxt;
    WIN32_FILE_ATTRIBUTE_DATA sBin;
    if (!GetFileAttributesExA(szTxt, GetFileExInfoStandard, &sTxt)) {
      return 0;
    }
    if (!GetFileAttributesExA(szBin, GetFileExInfoStandard, &sBin)) {
      return 1;
    }

    return CompareFileTime(&sTxt.ftLastWriteTime, &sBin.ftLastWriteTime) > 0;
}

// Loads and compiles a DataTbls .txt/.bin table into a parsed binary struct array. If sgtDataTable.bUseTxt is set, loads the .txt via ARCHIVE_LoadDataTables (mapping "leveldefs"->"levels"), parses each line into nEndOffset-sized records via Fog Excel, and writes a ".bin" cache through StoreDataTables. Then loads the table for use (.bin if gpaMiscTxtTables else freshly parsed .txt), returns the record buffer and writes the row count to *nTxtTableSize. Halts via ErrorManager on load failure.
// @sourcefile .\DATATBLS\DataTbls.cpp
void * __stdcall CompileTxt(D2PoolManagerStrc * pMemory, char * szTableName, D2BinFieldInputStrc * pBinFieldInput, int * nTxtTableSize, int32_t nEndOffset) {
    int nStrCmpResult;
    D2BinFieldExcelStrc* pBinField;
    uint32_t nTxtLineCount;
    void* pDataTable;
    void* pParsedData;
    int32_t nRecordCount;
    size_t nBinAllocSize;
    char szTableNameBuf[256];
    uint32_t dwStackCookie;
    uint32_t nSize = 0;
    if (MonsterTbls::sgtDataTable.bUseTxt || DATATBLS_LooseTxtIsNewer(szTableName)) {
      void* pArchiveTxt;
      nStrCmpResult = _stricmp(szTableName, "leveldefs");
      if (!nStrCmpResult) {
        pArchiveTxt = ARCHIVE_LoadDataTables(pMemory, "levels", ".txt", &nSize, ".\\DATATBLS\\DataTbls.cpp", 0x8b9);
      } else {
        pArchiveTxt = ARCHIVE_LoadDataTables(pMemory, szTableName, ".txt", &nSize, ".\\DATATBLS\\DataTbls.cpp", 0x8c0);
      }
      if (!pArchiveTxt) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x8c2);
        exit(-1);
      }

      pBinField = Fog::Src::Excel::STRUCT_CreateBinFieldExcelAndFillData((char*)pArchiveTxt, nSize);
      nTxtLineCount = Fog::Src::Excel::TXT_GetLinesCountFromBinFieldExcel(pBinField);
      nBinAllocSize = nTxtLineCount * nEndOffset;
      pDataTable = D2_ALLOC_POOL_AT(nullptr, nBinAllocSize, ".\\DATATBLS\\DataTbls.cpp", 0x8c9);
      memset(pDataTable, 0, nBinAllocSize);
      Fog::Src::Excel::TXT_ParseDataAndPutIntoStructure(pBinField, pBinFieldInput, (char*)pDataTable, nTxtLineCount, nEndOffset);
      Fog::Src::Excel::TXT_FreeBinFieldExcel(pBinField);
      strcpy(szTableNameBuf, szTableName);
      strcat(szTableNameBuf, ".bin");
      StoreDataTables(szTableNameBuf, pDataTable, nBinAllocSize, nTxtLineCount);
      D2_FREE_POOL_AT(nullptr, pDataTable, ".\\DATATBLS\\DataTbls.cpp", 0x8d6);
    }
    void* pArchive2;
    if (gbTxtAllocCountHeader) {
      pArchive2 = ARCHIVE_LoadDataTables(pMemory, szTableName, ".bin", &nSize, ".\\DATATBLS\\DataTbls.cpp", 0x8de);
    } else {
      nStrCmpResult = _stricmp(szTableName, "leveldefs");
      if (!nStrCmpResult) {
        pArchive2 = ARCHIVE_LoadDataTables(pMemory, "levels", ".txt", &nSize, ".\\DATATBLS\\DataTbls.cpp", 0x8e2);
      } else {
        pArchive2 = ARCHIVE_LoadDataTables(pMemory, szTableName, ".txt", &nSize, ".\\DATATBLS\\DataTbls.cpp", 0x8e4);
      }
    }
    if (!pArchive2) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x8e7);
      exit(-1);
    }
    if (gbTxtAllocCountHeader) {
      nRecordCount = *(int32_t*)pArchive2;
      pParsedData = (int32_t*)pArchive2 + 1;
    } else {
      pBinField = Fog::Src::Excel::STRUCT_CreateBinFieldExcelAndFillData((char*)pArchive2, nSize);
      nRecordCount = Fog::Src::Excel::TXT_GetLinesCountFromBinFieldExcel(pBinField);
      pParsedData = D2_ALLOC_POOL_AT(nullptr, nRecordCount * nEndOffset, ".\\DATATBLS\\DataTbls.cpp", 0x904);
      memset(pParsedData, 0, nRecordCount * nEndOffset);
      Fog::Src::Excel::TXT_ParseDataAndPutIntoStructure(pBinField, pBinFieldInput, (char*)pParsedData, nRecordCount, nEndOffset);
      Fog::Src::Excel::TXT_FreeBinFieldExcel(pBinField);
    }
    if (nTxtTableSize) {
      *nTxtTableSize = nRecordCount;
    }

    return pParsedData;
}

void __stdcall sgtDataTableSetupIfUseTxt(int32_t nMode) {
    MonsterTbls::sgtDataTable.bUseTxt = (uint32_t)!nMode;
}

// @sourcefile .\DATATBLS\DataTbls.cpp
void __stdcall UnloadBin(void * pTxtTable) {
    if (!pTxtTable) {
      return;
    }
    if (gbTxtAllocCountHeader) {
      D2_FREE_POOL_AT(nullptr, (void*)((char*)pTxtTable - 4), ".\\DATATBLS\\DataTbls.cpp", 0x924);
      return;
    }

    D2_FREE_POOL_AT(nullptr, pTxtTable, ".\\DATATBLS\\DataTbls.cpp", 0x926);
}

#if D2_ARCH_X64 || D2_ARCH_ARM64
// Allocates the native table with the header UnloadBin expects, copies each record's spans out of
// the 32-bit table and frees the 32-bit table.
void * WidenBinTable(void * pTxtTable, int32_t nRecords, int32_t nSrcStride, size_t nDstStride, const D2BinRecordSpanStrc * pSpans, int32_t nSpans) {
    if (!pTxtTable) {
      return pTxtTable;
    }

    size_t nHeaderSize = gbTxtAllocCountHeader ? sizeof(int32_t) : 0;
    size_t nAllocSize = nHeaderSize + (size_t)nRecords * nDstStride;
    char* pAlloc = (char*)D2_ALLOC_POOL_AT(nullptr, nAllocSize, ".\\DATATBLS\\DataTbls.cpp", __LINE__);
    if (!pAlloc) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), __LINE__);
      exit(-1);
    }

    memset(pAlloc, 0, nAllocSize);
    if (gbTxtAllocCountHeader) {
      *(int32_t*)pAlloc = nRecords;
    }

    char* pDstTable = pAlloc + nHeaderSize;
    const char* pSrcTable = (const char*)pTxtTable;
    for (int32_t i = 0; i < nRecords; i++) {
      const char* pSrc = pSrcTable + (size_t)i * nSrcStride;
      char* pDst = pDstTable + (size_t)i * nDstStride;
      for (int32_t j = 0; j < nSpans; j++) {
        memcpy(pDst + pSpans[j].nDstOffset, pSrc + pSpans[j].nSrcOffset, pSpans[j].nSize);
      }
    }

    UnloadBin(pTxtTable);
    return pDstTable;
}
#endif

// Populates the wide-string class-name field in every row of the CharStats txt table. For each row, looks up the string-table key via STRTABLE_GetStringByKey; if not found, formats a fallback like "&lt;keyname&gt;" and writes the wide string (up to nWstringSize chars) into the destination field at the computed struct offset.
void __fastcall TXT_CharStats_DefineWideStringClass(D2CharStatsTxt * pTxtCharStats, int32_t nTxtCharStatsSize, int32_t nStructStride, int32_t nSrcFieldOffset, int32_t nDstFieldOffset, uint32_t nWstringSize) {
    int i;
    uint16_t wszTmpBuf[512];
    uint16_t wszSrcBuf[512];
    uint16_t wszShortBuf[32];
    for (i = 0; i < (int)_countof(wszSrcBuf); i++) {
      wszSrcBuf[i] = L'\0';
    }

    for (i = 0; i < (int)_countof(wszTmpBuf); i++) {
      wszTmpBuf[i] = L'\0';
    }

    memset(wszShortBuf + 16, 0, 16 * sizeof(wszShortBuf[0]));
    memset(wszShortBuf, 0, 16 * sizeof(wszShortBuf[0]));
    D2Lang::UTF8_ConvertToWideChar(wszShortBuf + 0x10, "<", 0x10);
    D2Lang::UTF8_ConvertToWideChar(wszShortBuf, ">", 0x10);
    for (int nRow = 0; nRow < nTxtCharStatsSize; nRow++) {
      char* pRecord = (char*)pTxtCharStats + nRow * nStructStride;
      memset(pRecord + nDstFieldOffset, 0, nWstringSize);
      uint16_t* pWideResult = D2Lang::StrTable::strtable::STRTABLE_GetStringByKey((uint8_t*)(pRecord + nSrcFieldOffset));
      if (!pWideResult) {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszSrcBuf, wszShortBuf + 0x10);
        D2Lang::UTF8_ConvertToWideChar(wszTmpBuf, pRecord + nSrcFieldOffset, nWstringSize - 1);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszSrcBuf, wszTmpBuf);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszSrcBuf, wszShortBuf);
        D2Lang::Unicode::UNISYS::WSTRING_PutWideCharIntoBuffer((uint16_t*)(pRecord + nDstFieldOffset), wszSrcBuf, nWstringSize);
      } else {
        D2Lang::Unicode::UNISYS::WSTRING_PutWideCharIntoBuffer((uint16_t*)(pRecord + nDstFieldOffset), pWideResult, nWstringSize);
      }
    }
}

// One-time startup loader for the many small single-column code/name lookup tables in DataTbls. Always compiles compcode. If sgtDataTable.bUseTxt is set, also creates a TxtLink struct and compiles each of: playerclass, bodylocs, storepage, elemtypes, hitclass, colors, hiredesc, monmode, plrmode, monai, monplace, skillcalc, misscalc, skills, events. Each is a CODE4 or NAME_I_WORD keyed table whose compiled pointer + link are stored into the corresponding sgtDataTable.pTxt*/pTxt*Link/nTxt*Size globals. Allocates from pMemory. Pure init side-effects, no return.
// @sourcefile .\DATATBLS\DataTbls.cpp
static void TXT_AllocTxt_VariousSmallTables(D2PoolManagerStrc * pMemory) {
    int nLinesCount;
    D2BinFieldInputStrc compcode[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtCompCodeLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtCompCodeLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x73);
    MonsterTbls::sgtDataTable.pTxtCompCode = (D2CompCodeTxt*)CompileTxt(pMemory, "compcode", compcode, &MonsterTbls::sgtDataTable.nTxtCompCodeSize, 4);
    if (!MonsterTbls::sgtDataTable.bUseTxt) {
      return;
    }

    D2BinFieldInputStrc playerclass[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtPlayerClassLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtPlayerClassLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x84);
    MonsterTbls::sgtDataTable.pTxtPlayerClass = (D2PlayerClassTxt*)CompileTxt(pMemory, "playerclass", playerclass, &nLinesCount, 4);
    D2BinFieldInputStrc bodylocs[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtBodyLocsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x90);
    MonsterTbls::sgtDataTable.pTxtBodyLocs = (D2BodyLocsTxt*)CompileTxt(pMemory, "bodylocs", bodylocs, &nLinesCount, 4);
    D2BinFieldInputStrc storepage[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtStorePageLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtStorePageLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x9c);
    MonsterTbls::sgtDataTable.pTxtStorePage = (D2StorePageTxt*)CompileTxt(pMemory, "storepage", storepage, &nLinesCount, 4);
    D2BinFieldInputStrc elemtypes[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtElemTypesLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtElemTypesLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0xa8);
    MonsterTbls::sgtDataTable.pTxtElemTypes = (D2ElemTypesTxt*)CompileTxt(pMemory, "elemtypes", elemtypes, &nLinesCount, 4);
    D2BinFieldInputStrc hitclass[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtHitClassLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtHitClassLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0xb8);
    MonsterTbls::sgtDataTable.pTxtHitClass = (D2HitClassTxt*)CompileTxt(pMemory, "hitclass", hitclass, &nLinesCount, 4);
    D2BinFieldInputStrc colors[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtColorsLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtColorsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0xc4);
    MonsterTbls::sgtDataTable.pTxtColors = (D2ColorsTxt*)CompileTxt(pMemory, "colors", colors, &nLinesCount, 4);
    //@file hiredesc | HireDesc.txt | This file lists the descriptions of the hirelings, which Hireling.txt refers to.
    D2BinFieldInputStrc hiredesc[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtHireDescLink}, //@ The code of the hireling description, which Hireling.txt refers to.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtHireDescLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0xd0);
    MonsterTbls::sgtDataTable.pTxtHireDesc = (D2HireDescTxt*)CompileTxt(pMemory, "hiredesc", hiredesc, &nLinesCount, 4);
    D2BinFieldInputStrc monmode[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtMonModeLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtMonModeLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0xdc);
    MonsterTbls::sgtDataTable.pTxtMonMode = (D2MonModeTxtSmall*)CompileTxt(pMemory, "monmode", monmode, &nLinesCount, 4);
    D2BinFieldInputStrc plrmode[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtPlrModeLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtPlrModeLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0xe8);
    MonsterTbls::sgtDataTable.pTxtPlrMode = (D2PlrModeTxt*)CompileTxt(pMemory, "plrmode", plrmode, &nLinesCount, 4);
    D2BinFieldInputStrc monai[2] = {
      {"AI", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &MonsterTbls::sgtDataTable.pTxtMonAiLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtMonAiLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0xf4);
    MonsterTbls::sgtDataTable.pTxtMonAi = (D2MonAiTxt*)CompileTxt(pMemory, "monai", monai, &MonsterTbls::sgtDataTable.nTxtMonAiSize, 2);
    D2BinFieldInputStrc monplace[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &MonsterTbls::sgtDataTable.pTxtMonPlaceLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtMonPlaceLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x100);
    MonsterTbls::sgtDataTable.pTxtMonPlace = (D2MonPlaceTxt*)CompileTxt(pMemory, "monplace", monplace, &MonsterTbls::sgtDataTable.nTxtMonPlaceSize, 2);
    D2BinFieldInputStrc skillcalc[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtSkillCalcLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtSkillCalcLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x10c);
    MonsterTbls::sgtDataTable.pTxtSkillCalc = (D2SkillCalcTxt*)CompileTxt(pMemory, "skillcalc", skillcalc, &nLinesCount, 4);
    D2BinFieldInputStrc misscalc[2] = {
      {"code", eD2BinFieldInputType::FIELDTYPE_CODE4, 0, 0, &MonsterTbls::sgtDataTable.pTxtMissCalcLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtMissCalcLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x118);
    MonsterTbls::sgtDataTable.pTxtMissCalc = (D2MissCalcTxt*)CompileTxt(pMemory, "misscalc", misscalc, &nLinesCount, 4);
    D2BinFieldInputStrc skills[2] = {
      {"skill", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &MonsterTbls::sgtDataTable.pTxtSkillsHeaderLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtSkillsHeaderLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x123);
    MonsterTbls::sgtDataTable.pTxtSkillsHeader = (D2SkillsHeaderTxt*)CompileTxt(pMemory, "skills", skills, &nLinesCount, 2);
    D2BinFieldInputStrc events[2] = {
      {"event", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &MonsterTbls::sgtDataTable.pTxtEventsLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtEventsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x12f);
    MonsterTbls::sgtDataTable.pTxtEvents = (D2EventsTxt*)CompileTxt(pMemory, "events", events, &nLinesCount, 2);
}

// Shutdown teardown for the miscellaneous data tables in sgtDataTable. Always frees compcode (table + its TxtLink); then, only when bUseTxt is set, frees the remaining misc txt tables and their TxtLinks: playerclass, bodylocs, storepage, elemtypes, hitclass, colors, hiredesc, monmode, plrmode, monai, monplace, skillcalc, misscalc, skillsheader, events. The base-pointer fixup before FreeServerMemory differs by table (-1 or -2 element offset) and the source-line code passed to the allocator depends on whether gpaMiscTxtTables is set (aggregate vs individual allocation), mirroring how each was allocated.
// @sourcefile .\DATATBLS\DataTbls.cpp
void __stdcall DATATBLS_FreeMiscTxtTables() {
    D2PlayerClassTxt* pMemoryToFree_00;
    D2BodyLocsTxt* pMemoryToFree_01;
    D2StorePageTxt* pMemoryToFree_02;
    D2ElemTypesTxt* pMemoryToFree_03;
    D2HitClassTxt* pMemoryToFree_04;
    D2ColorsTxt* pMemoryToFree_05;
    D2HireDescTxt* pMemoryToFree_06;
    D2MonModeTxtSmall* pMemoryToFree_07;
    D2PlrModeTxt* pMemoryToFree_08;
    D2MonAiTxt* pMemoryToFree_09;
    D2MonPlaceTxt* pMemoryToFree_10;
    D2SkillCalcTxt* pMemoryToFree_11;
    D2MissCalcTxt* pMemoryToFree_12;
    D2SkillsHeaderTxt* pMemoryToFree_13;
    D2EventsTxt* pMemoryToFree_14;
    int32_t nTmp;
    if (MonsterTbls::sgtDataTable.pTxtCompCode) {
      D2CompCodeTxt* pMemoryToFree;
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree = MonsterTbls::sgtDataTable.pTxtCompCode - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree = MonsterTbls::sgtDataTable.pTxtCompCode;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtCompCodeLink);
    if (!MonsterTbls::sgtDataTable.bUseTxt) {
      return;
    }
    if (MonsterTbls::sgtDataTable.pTxtPlayerClass) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_00 = MonsterTbls::sgtDataTable.pTxtPlayerClass - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_00, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_00 = MonsterTbls::sgtDataTable.pTxtPlayerClass;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_00, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtPlayerClassLink);
    if (MonsterTbls::sgtDataTable.pTxtBodyLocs) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_01 = MonsterTbls::sgtDataTable.pTxtBodyLocs - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_01, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_01 = MonsterTbls::sgtDataTable.pTxtBodyLocs;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_01, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtBodyLocsLink);
    if (MonsterTbls::sgtDataTable.pTxtStorePage) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_02 = MonsterTbls::sgtDataTable.pTxtStorePage - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_02, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_02 = MonsterTbls::sgtDataTable.pTxtStorePage;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_02, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtStorePageLink);
    if (MonsterTbls::sgtDataTable.pTxtElemTypes) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_03 = MonsterTbls::sgtDataTable.pTxtElemTypes - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_03, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_03 = MonsterTbls::sgtDataTable.pTxtElemTypes;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_03, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtElemTypesLink);
    if (MonsterTbls::sgtDataTable.pTxtHitClass) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_04 = MonsterTbls::sgtDataTable.pTxtHitClass - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_04, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_04 = MonsterTbls::sgtDataTable.pTxtHitClass;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_04, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtHitClassLink);
    if (MonsterTbls::sgtDataTable.pTxtColors) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_05 = MonsterTbls::sgtDataTable.pTxtColors - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_05, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_05 = MonsterTbls::sgtDataTable.pTxtColors;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_05, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtColorsLink);
    if (MonsterTbls::sgtDataTable.pTxtHireDesc) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_06 = MonsterTbls::sgtDataTable.pTxtHireDesc - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_06, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_06 = MonsterTbls::sgtDataTable.pTxtHireDesc;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_06, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtHireDescLink);
    if (MonsterTbls::sgtDataTable.pTxtMonMode) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_07 = MonsterTbls::sgtDataTable.pTxtMonMode - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_07, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_07 = MonsterTbls::sgtDataTable.pTxtMonMode;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_07, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtMonModeLink);
    if (MonsterTbls::sgtDataTable.pTxtPlrMode) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_08 = MonsterTbls::sgtDataTable.pTxtPlrMode - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_08, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_08 = MonsterTbls::sgtDataTable.pTxtPlrMode;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_08, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtPlrModeLink);
    if (MonsterTbls::sgtDataTable.pTxtMonAi) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_09 = MonsterTbls::sgtDataTable.pTxtMonAi - 2;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_09, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_09 = MonsterTbls::sgtDataTable.pTxtMonAi;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_09, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtMonAiLink);
    if (MonsterTbls::sgtDataTable.pTxtMonPlace) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_10 = MonsterTbls::sgtDataTable.pTxtMonPlace - 2;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_10, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_10 = MonsterTbls::sgtDataTable.pTxtMonPlace;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_10, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtMonPlaceLink);
    if (MonsterTbls::sgtDataTable.pTxtSkillCalc) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_11 = MonsterTbls::sgtDataTable.pTxtSkillCalc - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_11, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_11 = MonsterTbls::sgtDataTable.pTxtSkillCalc;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_11, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtSkillCalcLink);
    if (MonsterTbls::sgtDataTable.pTxtMissCalc) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_12 = MonsterTbls::sgtDataTable.pTxtMissCalc - 1;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_12, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_12 = MonsterTbls::sgtDataTable.pTxtMissCalc;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_12, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtMissCalcLink);
    if (MonsterTbls::sgtDataTable.pTxtSkillsHeader) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_13 = MonsterTbls::sgtDataTable.pTxtSkillsHeader - 2;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_13, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_13 = MonsterTbls::sgtDataTable.pTxtSkillsHeader;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_13, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtSkillsHeaderLink);
    if (MonsterTbls::sgtDataTable.pTxtEvents) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_14 = MonsterTbls::sgtDataTable.pTxtEvents - 2;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_14, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_14 = MonsterTbls::sgtDataTable.pTxtEvents;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_14, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtEventsLink);
}

// Builds the D2BinFieldInputStrc schema for charstats.txt (per-class base stats and starting gear) and compiles it via DataTbls::CompileTxt into sgtDataTable.pTxtCharStats. Schema covers base str/dex/vit/int/stamina/hpadd, per-level and per-attribute growth (Life/Mana/StaminaPerLevel, LifePerVitality, ManaPerMagic, etc.), block/to-hit/walk-run velocity, StrAllSkills/SkillTab/ClassOnly string keys (FIELDTYPE_KEY_WORD via DATATBLS_LookupStringId), 10 class skills (linked to pTxtSkillsLink), 10 starting item body-loc slots (linked to pTxtBodyLocsLink) plus item/count columns. Record stride 0xc4. Then calls TXT_CharStats_DefineWideStringClass to register the class-name wide strings.
void __stdcall TXT_AllocTxt_charstats(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc charstats[75] = {
      {"class", eD2BinFieldInputType::FIELDTYPE_ASCII, 0xf, 0x20, 0},
      {"str", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x30, 0},
      {"dex", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x31, 0},
      {"vit", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x33, 0},
      {"int", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x32, 0},
      {"stamina", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x34, 0},
      {"hpadd", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x35, 0},
      {"PercentStr", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x36, 0}, //@ The percentage of the skill points that go to strength when the class gets its attributes at random (used for the template characters). (Described from the data, not verified in the game code.)
      {"PercentDex", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x38, 0}, //@ The same for dexterity. (Described from the data, not verified in the game code.)
      {"PercentVit", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x39, 0}, //@ The same for vitality. (Described from the data, not verified in the game code.)
      {"PercentInt", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x37, 0}, //@ The same for energy. (Described from the data, not verified in the game code.)
      {"ManaRegen", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x3a, 0},
      {"ToHitFactor", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"WalkVelocity", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x40, 0},
      {"RunVelocity", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x41, 0},
      {"RunDrain", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x42, 0},
      {"LifePerLevel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x43, 0},
      {"StaminaPerLevel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x44, 0},
      {"ManaPerLevel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x45, 0},
      {"LifePerVitality", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x46, 0},
      {"StaminaPerVitality", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x47, 0},
      {"ManaPerMagic", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x48, 0},
      {"BlockFactor", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x49, 0},
      {"basewclass", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x4c, 0},
      {"StrAllSkills", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x52, (void*)DATATBLS_LookupStringId},
      {"StrSkillTab1", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x54, (void*)DATATBLS_LookupStringId},
      {"StrSkillTab2", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x56, (void*)DATATBLS_LookupStringId},
      {"StrSkillTab3", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x58, (void*)DATATBLS_LookupStringId},
      {"StrClassOnly", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x5a, (void*)DATATBLS_LookupStringId},
      {"StartSkill", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xac, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xae, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb0, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb2, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb4, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb6, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 6", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb8, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 7", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xba, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 8", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xbc, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 9", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xbe, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"Skill 10", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xc0, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"StatPerLevel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x50, 0},
      {"SkillPointsPerLevel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4a, 0}, //@ The perk points (skill points) that the class gets for each level it gains. 1 is the original game. Not used when LevelsPerSkillPoint is above 0.
      {"LevelsPerSkillPoint", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4b, 0}, //@ Gives a perk point only every this many levels, instead of SkillPointsPerLevel: 3 = a point at levels 3, 6, 9 and so on, counted from level 1 so the points do not depend on how the levels are reached. 0 = not used.
      {"SkillPointsOffset", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x51, 0}, //@ Moves the levels that LevelsPerSkillPoint gives a perk point at, and can be negative: the points are at the levels that are a multiple of LevelsPerSkillPoint above this number. With LevelsPerSkillPoint 2 and 1 here the points are at levels 3, 5, 7 and so on; with LevelsPerSkillPoint 3 and -1 here they are at levels 2, 5, 8, 11, 14. 0 = the multiples themselves (3, 6, 9). Not used when LevelsPerSkillPoint is 0.
      {"item1loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x60, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item2loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x68, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item3loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x70, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item4loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x78, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item5loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x80, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item6loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x88, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item7loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x90, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item8loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x98, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item9loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0xa0, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item10loc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0xa8, &MonsterTbls::sgtDataTable.pTxtBodyLocsLink},
      {"item1", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x5c, 0},
      {"item1count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x61, 0},
      {"item2", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 100, 0},
      {"item2count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x69, 0},
      {"item3", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x6c, 0},
      {"item3count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x71, 0},
      {"item4", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x74, 0},
      {"item4count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x79, 0},
      {"item5", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x7c, 0},
      {"item5count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x81, 0},
      {"item6", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x84, 0},
      {"item6count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x89, 0},
      {"item7", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x8c, 0},
      {"item7count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x91, 0},
      {"item8", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x94, 0},
      {"item8count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x99, 0},
      {"item9", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x9c, 0},
      {"item9count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa1, 0},
      {"item10", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xa4, 0},
      {"item10count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa9, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtCharStats = (D2CharStatsTxt*)CompileTxt(pMemory, "charstats", charstats, &MonsterTbls::sgtDataTable.nTxtCharStatsSize, 0xc4);
    TXT_CharStats_DefineWideStringClass(MonsterTbls::sgtDataTable.pTxtCharStats, MonsterTbls::sgtDataTable.nTxtCharStatsSize, 0xc4, 0x20, 0, 0x10);
}

// Defines and compiles the experience.txt binary field descriptor table. Registers 8 INT fields (one per player class: Amazon through Assassin) plus an ExpRatio field at consecutive 4-byte offsets, then calls CompileTxt to parse experience.txt into sgtDataTable.pTxtExperience using the provided memory pool.
void __stdcall TXT_AllocTxt_experience(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc experience[9] = {
      {"Amazon", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"Sorceress", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"Necromancer", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"Paladin", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"Barbarian", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"Druid", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"Assassin", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"ExpRatio", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtExperience = (D2ExperienceTxt*)CompileTxt(pMemory, "experience", experience, nullptr, 0x20);
}

DWORD __stdcall TXT_Experience_GetExpRatio(int32_t nLevel) {
    if (!MonsterTbls::sgtDataTable.pTxtExperience) {
      return 0;
    }
    if (nLevel <= 0) {
      return MonsterTbls::sgtDataTable.pTxtExperience->ExpRatio;
    }
    if (nLevel > MonsterTbls::sgtDataTable.pTxtExperience->Class[0]) {
      return 0;
    }

    return MonsterTbls::sgtDataTable.pTxtExperience[nLevel + 1].ExpRatio;
}

// @sourcefile .\DATATBLS\DataTbls.cpp
void __fastcall TXT_SaveTableToBinFile(D2PoolManagerStrc * pMemory, char * szTableName, D2ArchiveStrc * * ppInput, int * pSize2, int * pSize1) {
    FILE* pFile;
    uint32_t nLoadedSize;
    char szFilePath[260];
    if (MonsterTbls::sgtDataTable.bUseTxt && *ppInput) {
      /* LPCSTR param_2 for wsprintfA */ /* LPSTR param_1 for wsprintfA */ wsprintfA(szFilePath, "%s\\%s.bin", "DATA\\GLOBAL\\EXCEL", szTableName);
      pFile = fopen(szFilePath, "wb");
      if (pFile) {
        fwrite(*ppInput, *pSize2, 1, pFile);
        fclose(pFile);
      }

      D2_FREE_POOL_AT(nullptr, *ppInput, ".\\DATATBLS\\DataTbls.cpp", 0x275);
    }

    void* pLoadedArchive = ARCHIVE_LoadDataTables(pMemory, szTableName, ".bin", &nLoadedSize, ".\\DATATBLS\\DataTbls.cpp", 0x27a);
    *ppInput = (D2ArchiveStrc*)pLoadedArchive;
    *pSize1 = nLoadedSize;
    *pSize2 = nLoadedSize;
}

// Loads and compiles Skills.txt and SkillDesc.txt into the engine's runtime tables. Builds two large D2BinFieldInputStrc schemas (skills: flags, mana/level reqs, damage, elemental, calc/srvprgfunc string-linker columns, state and reqskill cross-links; skilldesc) and compiles both into sgtDataTable (pTxtSkills/nTxtSkillsCount, pTxtSkillDesc/nTxtSkillDescSize, their txt-links, nPassiveSkillsCount). Also derives per-class skill index tables (pSkillsPerClassStrc, pPassiveSkillsPerClassStrc, pSkillsPerClassCounter, nSkillCountMaxPerClass) and cross-references pets (pTxtPetType.nSkillId). Caches skillscode/skilldesccode bins. Must run after pTxtPetType is loaded; halts via ErrorManager on count overflow. Skill record stride 0x23c. __stdcall(pMemory).
// @sourcefile .\DATATBLS\DataTbls.cpp
void __stdcall TXT_AllocTxt_skill_skilldesc(D2PoolManagerStrc * pMemory) {
    D2TxtLinkStrc* pRangeLink = 0;
    D2TxtLinkStrc* pMonStatsLink = 0;
    D2TxtLinkStrc* pSkillDescLink = 0;
    int nRecordCount;
    void* pMonStatsTable = 0;
    void* pSkillDescTable = 0;
    D2BinFieldInputStrc pskilldesc[114] = {
      {"skilldesc", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &MonsterTbls::sgtDataTable.pTxtSkillDescLink},
      {"skillpage", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 2, 0},
      {"skillrow", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 3, 0},
      {"skillcolumn", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 4, 0},
      {"ListRow", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 5, 0},
      {"ListPool", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 6, 0}, //@ Which list of the skill tree the skill is shown in (the list pool the skill belongs to). (Described from the data, not verified in the game code.)
      {"iconcel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 7, 0},
      {"str name", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 8, (void*)DATATBLS_LookupStringId},
      {"str short", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 10, (void*)DATATBLS_LookupStringId},
      {"str long", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0xc, (void*)DATATBLS_LookupStringId},
      {"str alt", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0xe, (void*)DATATBLS_LookupStringId},
      {"str mana", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x10, (void*)DATATBLS_LookupStringId},
      {"descdam", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x12, 0},
      {"descatt", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x14, 0},
      {"ddam calc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x18, (void*)DATATBLS_CompileSkillDescCode},
      {"ddam calc2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x1c, (void*)DATATBLS_CompileSkillDescCode},
      {"p1dmelem", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x20, &MonsterTbls::sgtDataTable.pTxtElemTypesLink},
      {"p1dmmin", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x24, (void*)DATATBLS_CompileSkillDescCode},
      {"p1dmmax", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x30, (void*)DATATBLS_CompileSkillDescCode},
      {"p2dmelem", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x21, &MonsterTbls::sgtDataTable.pTxtElemTypesLink},
      {"p2dmmin", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x28, (void*)DATATBLS_CompileSkillDescCode},
      {"p2dmmax", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x34, (void*)DATATBLS_CompileSkillDescCode},
      {"p3dmelem", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x22, &MonsterTbls::sgtDataTable.pTxtElemTypesLink},
      {"p3dmmin", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x2c, (void*)DATATBLS_CompileSkillDescCode},
      {"p3dmmax", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x38, (void*)DATATBLS_CompileSkillDescCode},
      {"descmissile1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x3c, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"descmissile2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x3e, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"descmissile3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x40, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"descline1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x42, 0},
      {"desctexta1", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x54, (void*)DATATBLS_LookupStringId},
      {"desctextb1", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x76, (void*)DATATBLS_LookupStringId},
      {"desccalca1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x98, (void*)DATATBLS_CompileSkillDescCode},
      {"desccalcb1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xdc, (void*)DATATBLS_CompileSkillDescCode},
      {"descline2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x43, 0},
      {"desctexta2", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x56, (void*)DATATBLS_LookupStringId},
      {"desctextb2", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x78, (void*)DATATBLS_LookupStringId},
      {"desccalca2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x9c, (void*)DATATBLS_CompileSkillDescCode},
      {"desccalcb2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xe0, (void*)DATATBLS_CompileSkillDescCode},
      {"descline3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x44, 0},
      {"desctexta3", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x58, (void*)DATATBLS_LookupStringId},
      {"desctextb3", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x7a, (void*)DATATBLS_LookupStringId},
      {"desccalca3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xa0, (void*)DATATBLS_CompileSkillDescCode},
      {"desccalcb3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xe4, (void*)DATATBLS_CompileSkillDescCode},
      {"descline4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x45, 0},
      {"desctexta4", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x5a, (void*)DATATBLS_LookupStringId},
      {"desctextb4", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x7c, (void*)DATATBLS_LookupStringId},
      {"desccalca4", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xa4, (void*)DATATBLS_CompileSkillDescCode},
      {"desccalcb4", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xe8, (void*)DATATBLS_CompileSkillDescCode},
      {"descline5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x46, 0},
      {"desctexta5", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x5c, (void*)DATATBLS_LookupStringId},
      {"desctextb5", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x7e, (void*)DATATBLS_LookupStringId},
      {"desccalca5", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xa8, (void*)DATATBLS_CompileSkillDescCode},
      {"desccalcb5", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xec, (void*)DATATBLS_CompileSkillDescCode},
      {"descline6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x47, 0},
      {"desctexta6", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x5e, (void*)DATATBLS_LookupStringId},
      {"desctextb6", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x80, (void*)DATATBLS_LookupStringId},
      {"desccalca6", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xac, (void*)DATATBLS_CompileSkillDescCode},
      {"desccalcb6", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xf0, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc2line1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x48, 0},
      {"dsc2texta1", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x60, (void*)DATATBLS_LookupStringId},
      {"dsc2textb1", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x82, (void*)DATATBLS_LookupStringId},
      {"dsc2calca1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xb0, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc2calcb1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xf4, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc2line2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x49, 0},
      {"dsc2texta2", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x62, (void*)DATATBLS_LookupStringId},
      {"dsc2textb2", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x84, (void*)DATATBLS_LookupStringId},
      {"dsc2calca2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xb4, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc2calcb2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xf8, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc2line3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4a, 0},
      {"dsc2texta3", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 100, (void*)DATATBLS_LookupStringId},
      {"dsc2textb3", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x86, (void*)DATATBLS_LookupStringId},
      {"dsc2calca3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xb8, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc2calcb3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xfc, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc2line4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4b, 0},
      {"dsc2texta4", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x66, (void*)DATATBLS_LookupStringId},
      {"dsc2textb4", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x88, (void*)DATATBLS_LookupStringId},
      {"dsc2calca4", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xbc, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc2calcb4", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x100, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3line1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4c, 0},
      {"dsc3texta1", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x68, (void*)DATATBLS_LookupStringId},
      {"dsc3textb1", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x8a, (void*)DATATBLS_LookupStringId},
      {"dsc3calca1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xc0, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3calcb1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x104, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3line2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4d, 0},
      {"dsc3texta2", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x6a, (void*)DATATBLS_LookupStringId},
      {"dsc3textb2", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x8c, (void*)DATATBLS_LookupStringId},
      {"dsc3calca2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xc4, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3calcb2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x108, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3line3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4e, 0},
      {"dsc3texta3", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x6c, (void*)DATATBLS_LookupStringId},
      {"dsc3textb3", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x8e, (void*)DATATBLS_LookupStringId},
      {"dsc3calca3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 200, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3calcb3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x10c, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3line4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4f, 0},
      {"dsc3texta4", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x6e, (void*)DATATBLS_LookupStringId},
      {"dsc3textb4", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x90, (void*)DATATBLS_LookupStringId},
      {"dsc3calca4", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xcc, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3calcb4", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x110, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3line5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x50, 0},
      {"dsc3texta5", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x70, (void*)DATATBLS_LookupStringId},
      {"dsc3textb5", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x92, (void*)DATATBLS_LookupStringId},
      {"dsc3calca5", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xd0, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3calcb5", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x114, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3line6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x51, 0},
      {"dsc3texta6", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x72, (void*)DATATBLS_LookupStringId},
      {"dsc3textb6", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x94, (void*)DATATBLS_LookupStringId},
      {"dsc3calca6", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xd4, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3calcb6", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x118, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3line7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x52, 0},
      {"dsc3texta7", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x74, (void*)DATATBLS_LookupStringId},
      {"dsc3textb7", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0x96, (void*)DATATBLS_LookupStringId},
      {"dsc3calca7", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xd8, (void*)DATATBLS_CompileSkillDescCode},
      {"dsc3calcb7", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x11c, (void*)DATATBLS_CompileSkillDescCode},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    //@enum SkillKind | Where a skill is learned.
    //@value 0 = A perk: shown in the perk tree (the skill tree window) and ranked up with perk points, as skills are in the original game
    //@value 1 = A book skill: learned from a book (an item with a pSpell of 31 and the skill in pSpellSkill), shown in the Skill Book, levelled by using it
    //@enum SkillXpCurve | The experience needed for each level of a book skill.
    //@value 0 = The Fast column of SkillExperience.txt
    //@value 1 = The Normal column
    //@value 2 = The Slow column
    //@value 3 = The Epic column
    //@enum SkillPointFunc | What happens when a point is placed in a perk, or taken back.
    //@value 0 = Nothing
    //@value 1 = Sets a base stat from aurastat and aurastatcalc of the same number (for example the points of a stat)
    //@value 2 = Sets the level of a skill from sumskill and sumskNcalc of the same number
    //@enum SkillXpMode | What gives a book skill experience.
    //@value 0 = Nothing: the skill only gains experience from its books
    //@value 1 = Each use of the skill (xppercast)
    //@value 2 = Each use of the skill that affects an enemy, once, even if the missile has sub missiles (xppercast)
    //@value 3 = Each second the aura or buff is active, not in town (xppersecond)
    //@value 4 = Each hit the player makes while the aura or buff is active (xppercast)
    //@value 5 = Each hit of the monsters that the skill summoned (xppercast)
    D2BinFieldInputStrc skills[267] = {
      {"skill", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"charclass", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0xc, &MonsterTbls::sgtDataTable.pTxtPlayerClassLink},
      {"skilldesc", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x194, &pSkillDescLink},
      {"srvstfunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x2c, 0},
      {"srvdofunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x2e, 0},
      {"srvprgfunc1", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x30, 0},
      {"srvprgfunc2", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x32, 0},
      {"srvprgfunc3", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x34, 0},
      {"prgcalc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x38, (void*)DATATBLS_CompileSkillCode},
      {"prgcalc2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x3c, (void*)DATATBLS_CompileSkillCode},
      {"prgcalc3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x40, (void*)DATATBLS_CompileSkillCode},
      {"prgdam", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x44, 0},
      {"srvmissile", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x46, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"srvmissilea", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x48, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"srvmissileb", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x4a, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"srvmissilec", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x4c, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"srvoverlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x4e, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"lob", eD2BinFieldInputType::FIELDTYPE_BIT, 1, 4, 0},
      {"decquant", eD2BinFieldInputType::FIELDTYPE_BIT, 0, 4, 0},
      {"immediate", eD2BinFieldInputType::FIELDTYPE_BIT, 0xf, 4, 0},
      {"aurafilter", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"aurastate", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x80, &MonsterTbls::sgtDataTable.pTxtStatesLink},
      {"auratargetstate", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x82, &MonsterTbls::sgtDataTable.pTxtStatesLink},
      {"auralencalc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x60, (void*)DATATBLS_CompileSkillCode},
      {"aurarangecalc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 100, (void*)DATATBLS_CompileSkillCode},
      {"aurastat1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x54, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"aurastatcalc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x68, (void*)DATATBLS_CompileSkillCode},
      {"aurastat2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x56, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"aurastatcalc2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x6c, (void*)DATATBLS_CompileSkillCode},
      {"aurastat3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x58, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"aurastatcalc3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x70, (void*)DATATBLS_CompileSkillCode},
      {"aurastat4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x5a, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"aurastatcalc4", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x74, (void*)DATATBLS_CompileSkillCode},
      {"aurastat5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x5c, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"aurastatcalc5", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x78, (void*)DATATBLS_CompileSkillCode},
      {"aurastat6", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x5e, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"aurastatcalc6", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x7c, (void*)DATATBLS_CompileSkillCode},
      {"auraevent1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x84, &MonsterTbls::sgtDataTable.pTxtEventsLink},
      {"auraeventfunc1", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x8a, 0},
      {"auraevent2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x86, &MonsterTbls::sgtDataTable.pTxtEventsLink},
      {"auraeventfunc2", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x8c, 0},
      {"auraevent3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x88, &MonsterTbls::sgtDataTable.pTxtEventsLink},
      {"auraeventfunc3", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x8e, 0},
      {"auratgtevent", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x90, &MonsterTbls::sgtDataTable.pTxtEventsLink}, //@ An event that triggers the function of auratgteventfunc on the targets of the aura. | ref events.event
      {"auratgteventfunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x92, 0}, //@ The function that is called on a target of the aura when its event happens. Not used by the original data. (Described from the data, not verified in the game code.)
      {"passivestate", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x94, &MonsterTbls::sgtDataTable.pTxtStatesLink},
      {"passiveitype", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x96, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"passivestat1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x98, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"passivecalc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xa4, (void*)DATATBLS_CompileSkillCode},
      {"passivestat2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x9a, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"passivecalc2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xa8, (void*)DATATBLS_CompileSkillCode},
      {"passivestat3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x9c, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"passivecalc3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xac, (void*)DATATBLS_CompileSkillCode},
      {"passivestat4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x9e, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"passivecalc4", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xb0, (void*)DATATBLS_CompileSkillCode},
      {"passivestat5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xa0, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"passivecalc5", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xb4, (void*)DATATBLS_CompileSkillCode},
      {"passiveevent", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb8, &MonsterTbls::sgtDataTable.pTxtEventsLink}, //@ An event that triggers the function of passiveeventfunc for the player who has the passive skill. | ref events.event
      {"passiveeventfunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xba, 0}, //@ The function that is called when the event of a passive skill happens. Not used by the original data. (Described from the data, not verified in the game code.)
      {"summon", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xbc, &pMonStatsLink},
      {"pettype", eD2BinFieldInputType::FIELDTYPE_NAME_CHAR, 0, 0xbe, &MonsterTbls::sgtDataTable.pTxtPetTypeLink},
      {"summode", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0xbf, &MonsterTbls::sgtDataTable.pTxtMonModeLink},
      {"petmax", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xc0, (void*)DATATBLS_CompileSkillCode},
      {"sumskill1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xc4, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"sumsk1calc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xd0, (void*)DATATBLS_CompileSkillCode},
      {"sumskill2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xc6, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"sumsk2calc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xd4, (void*)DATATBLS_CompileSkillCode},
      {"sumskill3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 200, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"sumsk3calc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xd8, (void*)DATATBLS_CompileSkillCode},
      {"sumskill4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xca, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"sumsk4calc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xdc, (void*)DATATBLS_CompileSkillCode},
      {"sumskill5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xcc, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"sumsk5calc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0xe0, (void*)DATATBLS_CompileSkillCode},
      {"sumumod", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xe4, 0},
      {"sumoverlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xe6, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"cltmissile", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xe8, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"cltmissilea", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xea, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"cltmissileb", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xec, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"cltmissilec", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xee, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"cltmissiled", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xf0, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"cltstfunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf2, 0},
      {"cltdofunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf4, 0},
      {"cltprgfunc1", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf6, 0},
      {"cltprgfunc2", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf8, 0},
      {"cltprgfunc3", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xfa, 0},
      {"stsuccessonly", eD2BinFieldInputType::FIELDTYPE_BIT, 0xc, 4, 0},
      {"stsound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xfc, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"stsoundclass", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xfe, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"stsounddelay", eD2BinFieldInputType::FIELDTYPE_BIT, 0xd, 4, 0},
      {"weaponsnd", eD2BinFieldInputType::FIELDTYPE_BIT, 0xe, 4, 0},
      {"dosound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x100, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"dosound a", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x102, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"dosound b", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x104, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"tgtsound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x10a, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"tgtoverlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x108, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"castoverlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x106, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"cltoverlaya", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x110, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"cltoverlayb", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x112, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"prgsound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x10e, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"prgoverlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x10c, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"cltcalc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x114, (void*)DATATBLS_CompileSkillCode},
      {"cltcalc2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x118, (void*)DATATBLS_CompileSkillCode},
      {"cltcalc3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x11c, (void*)DATATBLS_CompileSkillCode},
      {"warp", eD2BinFieldInputType::FIELDTYPE_BIT, 0x26, 4, 0},
      {"anim", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x10, &MonsterTbls::sgtDataTable.pTxtPlrModeLink},
      {"seqtrans", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x12, &MonsterTbls::sgtDataTable.pTxtPlrModeLink},
      {"monanim", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x11, &MonsterTbls::sgtDataTable.pTxtMonModeLink},
      {"seqnum", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x13, 0},
      {"seqinput", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x16, 0},
      {"range", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x14, &pRangeLink},
      {"weapsel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x168, 0},
      {"itypea1", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x18, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"itypea2", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x1a, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"itypea3", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x1c, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"etypea1", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x24, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"etypea2", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x26, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"itypeb1", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x1e, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"itypeb2", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x20, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"itypeb3", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x22, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"etypeb1", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x28, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"etypeb2", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x2a, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"maxlvl", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 300, 0},
      {"progressive", eD2BinFieldInputType::FIELDTYPE_BIT, 2, 4, 0},
      {"finishing", eD2BinFieldInputType::FIELDTYPE_BIT, 3, 4, 0},
      {"prgstack", eD2BinFieldInputType::FIELDTYPE_BIT, 7, 4, 0},
      {"InTown", eD2BinFieldInputType::FIELDTYPE_BIT, 8, 4, 0},
      {"ResultFlags", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x12e, 0},
      {"HitFlags", eD2BinFieldInputType::FIELDTYPE_UINT, 0, 0x130, 0},
      {"HitClass", eD2BinFieldInputType::FIELDTYPE_UINT, 0, 0x134, 0},
      {"Kick", eD2BinFieldInputType::FIELDTYPE_BIT, 9, 4, 0},
      {"passive", eD2BinFieldInputType::FIELDTYPE_BIT, 4, 4, 0},
      {"aura", eD2BinFieldInputType::FIELDTYPE_BIT, 5, 4, 0},
      {"periodic", eD2BinFieldInputType::FIELDTYPE_BIT, 6, 4, 0},
      {"perdelay", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x128, (void*)DATATBLS_CompileSkillCode},
      {"general", eD2BinFieldInputType::FIELDTYPE_BIT, 0x23, 4, 0}, //@ 1 = the skill is one of the basic skills that every character has, like Attack, Kick and Throw. (Described from the data, not verified in the game code.)
      {"scroll", eD2BinFieldInputType::FIELDTYPE_BIT, 0x24, 4, 0},
      {"ItemEffect", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x16a, 0},
      {"ItemCltEffect", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x16c, 0},
      {"ItemTgtDo", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1d, 4, 0},
      {"ItemCheckStart", eD2BinFieldInputType::FIELDTYPE_BIT, 0x21, 4, 0},
      {"ItemCltCheckStart", eD2BinFieldInputType::FIELDTYPE_BIT, 0x22, 4, 0},
      {"ItemTarget", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x120, 0},
      {"ItemCastSound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x122, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"ItemCastOverlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x124, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"InGame", eD2BinFieldInputType::FIELDTYPE_BIT, 10, 4, 0},
      {"lineofsight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 399, 0},
      {"attackrank", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x18e, 0},
      {"noammo", eD2BinFieldInputType::FIELDTYPE_BIT, 0x10, 4, 0},
      {"enhanceable", eD2BinFieldInputType::FIELDTYPE_BIT, 0x11, 4, 0},
      {"durability", eD2BinFieldInputType::FIELDTYPE_BIT, 0x12, 4, 0},
      {"UseAttackRate", eD2BinFieldInputType::FIELDTYPE_BIT, 0x13, 4, 0},
      {"SelectProc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x15, 0},
      {"TargetableOnly", eD2BinFieldInputType::FIELDTYPE_BIT, 0x14, 4, 0},
      {"SearchEnemyXY", eD2BinFieldInputType::FIELDTYPE_BIT, 0x15, 4, 0},
      {"SearchEnemyNear", eD2BinFieldInputType::FIELDTYPE_BIT, 0x16, 4, 0},
      {"SearchOpenXY", eD2BinFieldInputType::FIELDTYPE_BIT, 0x17, 4, 0},
      {"TargetCorpse", eD2BinFieldInputType::FIELDTYPE_BIT, 0x18, 4, 0},
      {"TargetPet", eD2BinFieldInputType::FIELDTYPE_BIT, 0x19, 4, 0},
      {"TargetAlly", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1a, 4, 0},
      {"TargetItem", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1b, 4, 0},
      {"AttackNoMana", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1c, 4, 0},
      {"leftskill", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1e, 4, 0},
      {"interrupt", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1f, 4, 0},
      {"TgtPlaceCheck", eD2BinFieldInputType::FIELDTYPE_BIT, 0x20, 4, 0},
      {"repeat", eD2BinFieldInputType::FIELDTYPE_BIT, 0xb, 4, 0},
      {"skpoints", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x170, (void*)DATATBLS_CompileSkillCode},
      {"reqlevel", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x174, 0},
      {"reqstr", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x176, 0},
      {"reqdex", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x178, 0},
      {"reqint", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x17a, 0},
      {"reqvit", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x17c, 0},
      {"reqskill1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x17e, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"reqskill2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x180, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"reqskill3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x182, &MonsterTbls::sgtDataTable.pTxtSkillsLink},
      {"delay", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 400, (void*)DATATBLS_CompileSkillCode}, //@ The time in frames that the skill cannot be used again after it was cast (its cooldown). A calculation, see SkillCalc.txt. (Described from the data, not verified in the game code.)
      {"usemanaondo", eD2BinFieldInputType::FIELDTYPE_BIT, 0x25, 4, 0},
      {"startmana", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x184, 0},
      {"minmana", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x186, 0},
      {"manashift", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x188, 0},
      {"mana", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x18a, 0},
      {"lvlmana", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x18c, 0},
      {"Param1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x148, 0},
      {"Param2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14c, 0},
      {"Param3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x150, 0},
      {"Param4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x154, 0},
      {"Param5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x158, 0},
      {"Param6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x15c, 0},
      {"Param7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x160, 0},
      {"Param8", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x164, 0},
      {"calc1", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x138, (void*)DATATBLS_CompileSkillCode},
      {"calc2", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x13c, (void*)DATATBLS_CompileSkillCode},
      {"calc3", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x140, (void*)DATATBLS_CompileSkillCode},
      {"calc4", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x144, (void*)DATATBLS_CompileSkillCode},
      {"ToHit", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x198, 0},
      {"LevToHit", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x19c, 0},
      {"ToHitCalc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x1a0, (void*)DATATBLS_CompileSkillCode},
      {"HitShift", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a4, 0},
      {"SrcDam", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a5, 0},
      {"MinDam", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1a8, 0},
      {"MinLevDam1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1b0, 0},
      {"MinLevDam2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1b4, 0},
      {"MinLevDam3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1b8, 0},
      {"MinLevDam4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1bc, 0},
      {"MinLevDam5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c0, 0},
      {"MaxDam", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1ac, 0},
      {"MaxLevDam1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c4, 0},
      {"MaxLevDam2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c8, 0},
      {"MaxLevDam3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1cc, 0},
      {"MaxLevDam4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1d0, 0},
      {"MaxLevDam5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1d4, 0},
      {"DmgSymPerCalc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x1d8, (void*)DATATBLS_CompileSkillCode},
      {"EType", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x1dc, &MonsterTbls::sgtDataTable.pTxtElemTypesLink},
      {"EMin", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1e0, 0},
      {"EMinLev1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1e8, 0},
      {"EMinLev2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1ec, 0},
      {"EMinLev3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1f0, 0},
      {"EMinLev4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 500, 0},
      {"EMinLev5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1f8, 0},
      {"EMax", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1e4, 0},
      {"EMaxLev1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1fc, 0},
      {"EMaxLev2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x200, 0},
      {"EMaxLev3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x204, 0},
      {"EMaxLev4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x208, 0},
      {"EMaxLev5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20c, 0},
      {"EDmgSymPerCalc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x210, (void*)DATATBLS_CompileSkillCode},
      {"ELen", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x214, 0},
      {"ELevLen1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x218, 0},
      {"ELevLen2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x21c, 0},
      {"ELevLen3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x220, 0},
      {"ELenSymPerCalc", eD2BinFieldInputType::FIELDTYPE_LINKER_INT, 0, 0x224, (void*)DATATBLS_CompileSkillCode},
      {"restrict", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x228, 0},
      {"state1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x22a, &MonsterTbls::sgtDataTable.pTxtStatesLink},
      {"state2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x22c, &MonsterTbls::sgtDataTable.pTxtStatesLink},
      {"state3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x22e, &MonsterTbls::sgtDataTable.pTxtStatesLink},
      {"aitype", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x230, 0},
      {"aibonus", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x232, 0},
      {"cost mult", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x234, 0},
      {"cost add", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x238, 0},
      {"kind", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x23c, 0}, //@ What kind of skill this is. Only the skills of kind 1 are learned from books. | enum SkillKind
      {"learnlvl ama", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x23d, 0}, //@ Book skills: the level the first book gives a Amazon that reads it. 0 = the class cannot learn the skill from a book. Later books of the skill only add experience (xpbook).
      {"learnlvl sor", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x23e, 0}, //@ Book skills: the level the first book gives a Sorceress that reads it. 0 = the class cannot learn the skill from a book. Later books of the skill only add experience (xpbook).
      {"learnlvl nec", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x23f, 0}, //@ Book skills: the level the first book gives a Necromancer that reads it. 0 = the class cannot learn the skill from a book. Later books of the skill only add experience (xpbook).
      {"learnlvl pal", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x240, 0}, //@ Book skills: the level the first book gives a Paladin that reads it. 0 = the class cannot learn the skill from a book. Later books of the skill only add experience (xpbook).
      {"learnlvl bar", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x241, 0}, //@ Book skills: the level the first book gives a Barbarian that reads it. 0 = the class cannot learn the skill from a book. Later books of the skill only add experience (xpbook).
      {"learnlvl dru", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x242, 0}, //@ Book skills: the level the first book gives a Druid that reads it. 0 = the class cannot learn the skill from a book. Later books of the skill only add experience (xpbook).
      {"learnlvl ass", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x243, 0}, //@ Book skills: the level the first book gives a Assassin that reads it. 0 = the class cannot learn the skill from a book. Later books of the skill only add experience (xpbook).
      {"xppercast", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x244, 0}, //@ Book skills: the experience gained for each use of the skill (xpmode 1), or for each use that affects an enemy (xpmode 2).
      {"xppersecond", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x248, 0}, //@ Book skills: the experience gained for each second that the aura or buff of the skill is active (xpmode 3). Not gained in town.
      {"xpbook", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24c, 0}, //@ Book skills: the experience that each book of the skill read after the first one gives. The first book sets the level from the learnlvl column of the class instead. Reading a book does not drain the other skills.
      {"xpcurve", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x250, 0}, //@ Book skills: which column of SkillExperience.txt gives the experience needed for each level of the skill. | enum SkillXpCurve
      {"xpdrain", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x254, 0}, //@ Book skills: the percent of the experience that the skill gains that is also taken from the other book skills of the player, multiplied by the number of book skills the player has learned. The 5 skills that gained experience most recently are never drained; of the others the one with the lowest level loses experience first, and none falls below the experience of its current level. 0 = no drain.
      {"reqlevelstep", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x258, 0}, //@ The number of character levels that each level (rank) of the skill adds to reqlevel: a skill of level L needs reqlevel + L x reqlevelstep. 0 = 1, as in the original game.
      {"reqskilllvl1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x259, 0}, //@ The level (rank) that the player needs in the skill of reqskill1, to place a point in this skill or to read its book. 0 = 1.
      {"reqskilllvl2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25a, 0}, //@ The level (rank) that the player needs in the skill of reqskill2, to place a point in this skill or to read its book. 0 = 1.
      {"reqskilllvl3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25b, 0}, //@ The level (rank) that the player needs in the skill of reqskill3, to place a point in this skill or to read its book. 0 = 1.
      {"hardptfunc1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25c, 0}, //@ A function that is run when a point is placed in the skill (a perk). It works on the parameters of number 1 of the skill (aurastat1, sumskill1 and so on). | enum SkillPointFunc
      {"hardptfunc2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25d, 0}, //@ A function that is run when a point is placed in the skill (a perk). It works on the parameters of number 2 of the skill (aurastat2, sumskill2 and so on). | enum SkillPointFunc
      {"hardptfunc3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25e, 0}, //@ A function that is run when a point is placed in the skill (a perk). It works on the parameters of number 3 of the skill (aurastat3, sumskill3 and so on). | enum SkillPointFunc
      {"respecfunc1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25f, 0}, //@ A function that is run when the points of the skill are taken back (a respec), the reverse of hardptfunc1. | enum SkillPointFunc
      {"respecfunc2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x260, 0}, //@ A function that is run when the points of the skill are taken back (a respec), the reverse of hardptfunc2. | enum SkillPointFunc
      {"respecfunc3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x261, 0}, //@ A function that is run when the points of the skill are taken back (a respec), the reverse of hardptfunc3. | enum SkillPointFunc
      {"xprange", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x262, 0}, //@ Book skills: only the enemies that are at most this many levels above or below the level of the player make a use count for experience (it is not based on damage). 0 = enemies of any level.
      {"xpmode", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x263, 0}, //@ Book skills: what gives the skill experience. | enum SkillXpMode
      {"reqskillclass1", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x268, &MonsterTbls::sgtDataTable.pTxtPlayerClassLink}, //@ The class that the requirement of reqskill1 is for (a class code of PlrClass.txt, for example ama). Blank = every class. A player of another class does not need reqskill1.
      {"reqskillclass2", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x269, &MonsterTbls::sgtDataTable.pTxtPlayerClassLink}, //@ The class that the requirement of reqskill2 is for (a class code of PlrClass.txt, for example ama). Blank = every class. A player of another class does not need reqskill2.
      {"reqskillclass3", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x26a, &MonsterTbls::sgtDataTable.pTxtPlayerClassLink}, //@ The class that the requirement of reqskill3 is for (a class code of PlrClass.txt, for example ama). Blank = every class. A player of another class does not need reqskill3.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    if (MonsterTbls::sgtDataTable.bUseTxt) {
      pRangeLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x51f);
      Fog::Src::Excel::FOG_AddTxtLinkRecord(pRangeLink, 0x656e6f6e);
      Fog::Src::Excel::FOG_AddTxtLinkRecord(pRangeLink, 0x20683268);
      Fog::Src::Excel::FOG_AddTxtLinkRecord(pRangeLink, 0x20676e72);
      Fog::Src::Excel::FOG_AddTxtLinkRecord(pRangeLink, 0x68746f62);
      Fog::Src::Excel::FOG_AddTxtLinkRecord(pRangeLink, 0x20636f6c);
      D2BinFieldInputStrc monstats[2] = {
        {"Id", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &pMonStatsLink},
        {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
      };
      pMonStatsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x52c);
      pMonStatsTable = CompileTxt(pMemory, "monstats", monstats, &nRecordCount, 2);
      D2BinFieldInputStrc skilldesc[2] = {
        {"skilldesc", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &pSkillDescLink},
        {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
      };
      pSkillDescLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x535);
      pSkillDescTable = CompileTxt(pMemory, "skilldesc", skilldesc, &nRecordCount, 2);
    }

    MonsterTbls::sgtDataTable.pTxtSkillsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x53c);
    MonsterTbls::sgtDataTable.pTxtSkills = (D2SkillsTxt*)CompileTxt(pMemory, "skills", skills, &MonsterTbls::sgtDataTable.nTxtSkillsCount, 0x26c);
    if (!(MonsterTbls::sgtDataTable.nTxtSkillsCount < 0x7fff)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x53e);
      exit(-1);
    }

    MonsterTbls::sgtDataTable.nPassiveSkillsCount = 0;
    MonsterTbls::sgtDataTable.pTxtSkillDescLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x542);
    MonsterTbls::sgtDataTable.pTxtSkillDesc = (D2SkillDescTxt*)CompileTxt(pMemory, "skilldesc", pskilldesc, &MonsterTbls::sgtDataTable.nTxtSkillDescSize, 0x120);
    if (!(MonsterTbls::sgtDataTable.nTxtSkillDescSize < 0x7fff)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x544);
      exit(-1);
    }

    if (MonsterTbls::sgtDataTable.bUseTxt) {
      Fog::Src::Excel::STRUCT_FreeTxtLink(pRangeLink);
      Fog::Src::Excel::STRUCT_FreeTxtLink(pMonStatsLink);
      UnloadBin(pMonStatsTable);
      Fog::Src::Excel::STRUCT_FreeTxtLink(pSkillDescLink);
      UnloadBin(pSkillDescTable);
    }

    TXT_SaveTableToBinFile(pMemory, "skillscode", (D2ArchiveStrc**)&MonsterTbls::sgtDataTable.pSkillsCode, &MonsterTbls::sgtDataTable.nSkillsCodeSize, &MonsterTbls::sgtDataTable.nSkillsCodeCapacity);
    TXT_SaveTableToBinFile(pMemory, "skilldesccode", (D2ArchiveStrc**)&MonsterTbls::sgtDataTable.pSkillDescCode, &MonsterTbls::sgtDataTable.nSkillDescCodeSize, &MonsterTbls::sgtDataTable.nSkillDescCodeCapacity);
    MonsterTbls::sgtDataTable.pSkillsPerClassCounter = D2_NEW_POOL_AT(nullptr, D2SkillsPerClassCounter, ".\\DATATBLS\\DataTbls.cpp", 0x556);
    for (int nClass = 0; nClass < 7; nClass++) {
      (&MonsterTbls::sgtDataTable.pSkillsPerClassCounter->Amazon)[nClass] = 0;
    }

    for (int nSkill = 0; nSkill < MonsterTbls::sgtDataTable.nTxtSkillsCount; nSkill++) {
      D2SkillsTxt* pSkillsTxt = &MonsterTbls::sgtDataTable.pTxtSkills[nSkill];
      if (pSkillsTxt->charclass >= 0 && pSkillsTxt->charclass < 7) {
        (&MonsterTbls::sgtDataTable.pSkillsPerClassCounter->Amazon)[pSkillsTxt->charclass]++;
      }
      if (pSkillsTxt->passivestate >= 0) {
        MonsterTbls::sgtDataTable.nPassiveSkillsCount++;
      }
    }

    MonsterTbls::sgtDataTable.nSkillCountMaxPerClass = 0;
    for (int nClass = 0; nClass < 7; nClass++) {
      if ((&MonsterTbls::sgtDataTable.pSkillsPerClassCounter->Amazon)[nClass] > MonsterTbls::sgtDataTable.nSkillCountMaxPerClass) {
        MonsterTbls::sgtDataTable.nSkillCountMaxPerClass = (&MonsterTbls::sgtDataTable.pSkillsPerClassCounter->Amazon)[nClass];
      }
    }

    MonsterTbls::sgtDataTable.pSkillsPerClassStrc = (int16_t*)D2_ALLOC_POOL_AT(nullptr, MonsterTbls::sgtDataTable.nSkillCountMaxPerClass * 7 * sizeof(int16_t), ".\\DATATBLS\\DataTbls.cpp", 0x576);
    memset(MonsterTbls::sgtDataTable.pSkillsPerClassStrc, 0, MonsterTbls::sgtDataTable.nSkillCountMaxPerClass * 7 * sizeof(int16_t));
    for (int nClass = 0; nClass < 7; nClass++) {
      (&MonsterTbls::sgtDataTable.pSkillsPerClassCounter->Amazon)[nClass] = 0;
    }

    MonsterTbls::sgtDataTable.pPassiveSkillsPerClassStrc = (D2PassiveSkillsPerClassStrc*)D2_ALLOC_POOL_AT(nullptr, MonsterTbls::sgtDataTable.nPassiveSkillsCount * sizeof(D2PassiveSkillsPerClassStrc), ".\\DATATBLS\\DataTbls.cpp", 0x57a);
    memset(MonsterTbls::sgtDataTable.pPassiveSkillsPerClassStrc, 0, MonsterTbls::sgtDataTable.nPassiveSkillsCount * sizeof(D2PassiveSkillsPerClassStrc));
    MonsterTbls::sgtDataTable.nPassiveSkillsCount = 0;
    for (int nSkill = 0; nSkill < MonsterTbls::sgtDataTable.nTxtSkillsCount; nSkill++) {
      D2SkillsTxt* pSkillsTxt = &MonsterTbls::sgtDataTable.pTxtSkills[nSkill];
      if (pSkillsTxt->charclass >= 0 && pSkillsTxt->charclass < 7) {
        MonsterTbls::sgtDataTable.pSkillsPerClassStrc[pSkillsTxt->charclass * MonsterTbls::sgtDataTable.nSkillCountMaxPerClass + (&MonsterTbls::sgtDataTable.pSkillsPerClassCounter->Amazon)[pSkillsTxt->charclass]] = (int16_t)nSkill;
        (&MonsterTbls::sgtDataTable.pSkillsPerClassCounter->Amazon)[pSkillsTxt->charclass]++;
      }
      if (pSkillsTxt->passivestate >= 0) {
        MonsterTbls::sgtDataTable.pPassiveSkillsPerClassStrc[MonsterTbls::sgtDataTable.nPassiveSkillsCount].nSkillId = (int16_t)nSkill;
        MonsterTbls::sgtDataTable.nPassiveSkillsCount++;
      }
    }

    for (int nSkill = 0; nSkill < MonsterTbls::sgtDataTable.nTxtSkillsCount; nSkill++) {
      if (MonsterTbls::sgtDataTable.pTxtSkills[nSkill].pettype >= 0 && MonsterTbls::sgtDataTable.pTxtSkills[nSkill].pettype < MonsterTbls::sgtDataTable.nTxtPetTypeSize) {
        D2PetTypeTxt* pPetTypeTxt = &MonsterTbls::sgtDataTable.pTxtPetType[MonsterTbls::sgtDataTable.pTxtSkills[nSkill].pettype];
        if (pPetTypeTxt->nSkillIndexCounter < 15) {
          pPetTypeTxt->nSkillId[pPetTypeTxt->nSkillIndexCounter] = (short int)nSkill;
          pPetTypeTxt->nSkillIndexCounter++;
        }
      }
    }
}

// Frees all skills and skill-description txt table allocations from the global sgtDataTable. Releases pSkillsPerClassCounter, pSkillsPerClassStrc, pPassiveSkillsPerClassStrc, pSkillsCodeUnk1, pSkillsDescCodeUnk1, pTxtSkills (with a -1 entry offset when gpaMiscTxtTables is set), and pTxtSkillDesc. Also frees the txt link structures for skills and skill descriptions and resets all associated counts to zero.
// @sourcefile .\DATATBLS\DataTbls.cpp
void __stdcall DATATBLS_FreeSkillsTxtTables() {
    D2SkillDescTxt* pMemoryToFree_00;
    int32_t nTmp;
    if (MonsterTbls::sgtDataTable.pSkillsPerClassCounter) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pSkillsPerClassCounter, ".\\DATATBLS\\DataTbls.cpp", 0x5b8);
      MonsterTbls::sgtDataTable.pSkillsPerClassCounter = 0;
    }
    if (MonsterTbls::sgtDataTable.pSkillsPerClassStrc) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pSkillsPerClassStrc, ".\\DATATBLS\\DataTbls.cpp", 0x5be);
      MonsterTbls::sgtDataTable.pSkillsPerClassStrc = 0;
    }

    MonsterTbls::sgtDataTable.nSkillCountMaxPerClass = 0;
    if (MonsterTbls::sgtDataTable.pPassiveSkillsPerClassStrc) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pPassiveSkillsPerClassStrc, ".\\DATATBLS\\DataTbls.cpp", 0x5c5);
      MonsterTbls::sgtDataTable.pPassiveSkillsPerClassStrc = 0;
    }

    MonsterTbls::sgtDataTable.nPassiveSkillsCount = 0;
    if (MonsterTbls::sgtDataTable.pSkillsCode) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pSkillsCode, ".\\DATATBLS\\DataTbls.cpp", 0x5cc);
      MonsterTbls::sgtDataTable.pSkillsCode = 0;
    }

    MonsterTbls::sgtDataTable.nSkillsCodeSize = 0;
    MonsterTbls::sgtDataTable.nSkillsCodeCapacity = 0;
    if (MonsterTbls::sgtDataTable.pSkillDescCode) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pSkillDescCode, ".\\DATATBLS\\DataTbls.cpp", 0x5d4);
      MonsterTbls::sgtDataTable.pSkillDescCode = 0;
    }

    MonsterTbls::sgtDataTable.nSkillDescCodeSize = 0;
    MonsterTbls::sgtDataTable.nSkillDescCodeCapacity = 0;
    if (MonsterTbls::sgtDataTable.pTxtSkills) {
      D2SkillsTxt* pMemoryToFree;
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree = (D2SkillsTxt*)((char*)MonsterTbls::sgtDataTable.pTxtSkills - 4); // the count header; this was [-1].costadd when a record was 0x23c long
        D2_FREE_POOL_AT(nullptr, pMemoryToFree, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree = MonsterTbls::sgtDataTable.pTxtSkills;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtSkillsLink);
    MonsterTbls::sgtDataTable.nTxtSkillsCount = 0;
    if (MonsterTbls::sgtDataTable.pTxtSkillDesc) {
      if (gbTxtAllocCountHeader) {
        nTmp = 0x924;
        pMemoryToFree_00 = (D2SkillDescTxt*)(MonsterTbls::sgtDataTable.pTxtSkillDesc[-1].dsc3calcb + 6);
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_00, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nTmp = 0x926;
        pMemoryToFree_00 = MonsterTbls::sgtDataTable.pTxtSkillDesc;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_00, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtSkillDescLink);
    MonsterTbls::sgtDataTable.nTxtSkillDescSize = 0;
}

// Loads and parses difficultylevels.txt into sgtDataTable.pTxtDifficultyLevels. Builds the D2BinFieldInputStrc field-binding schema (ResistPenalty, DeathExpPenalty, Uber/UltraCodeOdds, Life/ManaStealDivisor, Monster*Divisor, *DamageBonus/Percent, StaticFieldMin, Gamble* odds, etc., each mapped to its struct offset) and calls CompileTxt (record stride 0x58) to allocate the parsed rows from the pMemory pool. Asserts exactly 3 rows (Normal/Nightmare/Hell), halting with Fog error 0x61f otherwise. Called once during data-table init.
void __stdcall TXT_AllocTxt_difficultylevels(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc difficultylevels[23] = {
      {"ResistPenalty", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"DeathExpPenalty", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"UberCodeOddsNormal", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0}, //@ The chance in percent, 0 to 100, that a base item that drops is upgraded to its exceptional version (its uber code). Used for normal drops. (Described from the data, not verified in the game code.)
      {"UberCodeOddsGood", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0}, //@ The same as UberCodeOddsNormal, for good drops (the higher quality drops). (Described from the data, not verified in the game code.)
      {"UltraCodeOddsNormal", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0}, //@ The chance in percent, 0 to 100, that a base item that drops is upgraded to its elite version (its ultra code). Used for normal drops. (Described from the data, not verified in the game code.)
      {"UltraCodeOddsGood", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0}, //@ The same as UltraCodeOddsNormal, for good drops. (Described from the data, not verified in the game code.)
      {"LifeStealDivisor", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"ManaStealDivisor", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"MonsterSkillBonus", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"MonsterFreezeDivisor", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"MonsterColdDivisor", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"AiCurseDivisor", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"UniqueDamageBonus", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"ChampionDamageBonus", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"HireableBossDamagePercent", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0}, //@ The percentage of its normal damage that a boss deals to a hireling.
      {"MonsterCEDamagePercent", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"StaticFieldMin", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"GambleRare", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"GambleSet", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"GambleUnique", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"GambleUber", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"GambleUltra", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtDifficultyLevels = (D2DifficultyLevelsTxt*)CompileTxt(pMemory, "difficultylevels", difficultylevels, &MonsterTbls::sgtDataTable.nTxtDifficultyLevelsSize, 0x58);
    if (MonsterTbls::sgtDataTable.nTxtDifficultyLevelsSize == 3) {
      return;
    }

    Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x61f);
    exit(-1);
}

// Loads and compiles states.txt into sgtDataTable.pTxtStates (record stride 0x3C). Builds the column-binding descriptor: state name (linked to the States txt-link), group, a large block of behavior bit-flags (nosend/hide/transform/aura/active/curse/curable/staydeath variants/bossinv/shatter/etc.), per-state overlays (overlay1-4/pgsv/cast/rem), linked stat/missile/skill/sounds/itemtype/itemtrans, gfx fields, and client/server event+func indices. Creates the txt-link, calls CompileTxt, and error-halts if more than 255 states. Then allocates and zero-fills the per-state bitmask data tables (pStatesDataTbls, one 32-bit-rounded bitmask block per state, 0x28 entries) via DATATBLS_BuildStatesDataBitMask, and builds the grouped state lists for flag classes 0x04/0x0B/0x10/0x05 and the item-types state-data table. __fastcall(pMemory). Side effect: populates global state data tables.
// @sourcefile .\DATATBLS\DataTbls.cpp
void __fastcall TXT_AllocTxt_states(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc states[70] = {
      {"state", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &MonsterTbls::sgtDataTable.pTxtStatesLink},
      {"group", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x1e, 0},
      {"nosend", eD2BinFieldInputType::FIELDTYPE_BIT, 0, 0x10, 0},
      {"hide", eD2BinFieldInputType::FIELDTYPE_BIT, 2, 0x10, 0},
      {"transform", eD2BinFieldInputType::FIELDTYPE_BIT, 3, 0x10, 0},
      {"aura", eD2BinFieldInputType::FIELDTYPE_BIT, 1, 0x10, 0},
      {"pgsv", eD2BinFieldInputType::FIELDTYPE_BIT, 4, 0x10, 0},
      {"active", eD2BinFieldInputType::FIELDTYPE_BIT, 5, 0x10, 0},
      {"remhit", eD2BinFieldInputType::FIELDTYPE_BIT, 6, 0x10, 0},
      {"damblue", eD2BinFieldInputType::FIELDTYPE_BIT, 7, 0x10, 0},
      {"damred", eD2BinFieldInputType::FIELDTYPE_BIT, 8, 0x10, 0},
      {"attblue", eD2BinFieldInputType::FIELDTYPE_BIT, 9, 0x10, 0},
      {"attred", eD2BinFieldInputType::FIELDTYPE_BIT, 10, 0x10, 0},
      {"curse", eD2BinFieldInputType::FIELDTYPE_BIT, 0xb, 0x10, 0},
      {"curable", eD2BinFieldInputType::FIELDTYPE_BIT, 0xc, 0x10, 0},
      {"plrstaydeath", eD2BinFieldInputType::FIELDTYPE_BIT, 0xd, 0x10, 0},
      {"monstaydeath", eD2BinFieldInputType::FIELDTYPE_BIT, 0xe, 0x10, 0},
      {"bossstaydeath", eD2BinFieldInputType::FIELDTYPE_BIT, 0xf, 0x10, 0},
      {"disguise", eD2BinFieldInputType::FIELDTYPE_BIT, 0x10, 0x10, 0},
      {"bossinv", eD2BinFieldInputType::FIELDTYPE_BIT, 0x25, 0x10, 0},
      {"meleeonly", eD2BinFieldInputType::FIELDTYPE_BIT, 0x26, 0x10, 0},
      {"restrict", eD2BinFieldInputType::FIELDTYPE_BIT, 0x11, 0x10, 0},
      {"blue", eD2BinFieldInputType::FIELDTYPE_BIT, 0x12, 0x10, 0}, //@ 1 = the state is shown in blue on the unit. (Described from the data, not verified in the game code.)
      {"armblue", eD2BinFieldInputType::FIELDTYPE_BIT, 0x13, 0x10, 0},
      {"rfblue", eD2BinFieldInputType::FIELDTYPE_BIT, 0x14, 0x10, 0},
      {"rcblue", eD2BinFieldInputType::FIELDTYPE_BIT, 0x15, 0x10, 0},
      {"rlblue", eD2BinFieldInputType::FIELDTYPE_BIT, 0x16, 0x10, 0},
      {"rpblue", eD2BinFieldInputType::FIELDTYPE_BIT, 0x17, 0x10, 0},
      {"stambarblue", eD2BinFieldInputType::FIELDTYPE_BIT, 0x18, 0x10, 0},
      {"armred", eD2BinFieldInputType::FIELDTYPE_BIT, 0x19, 0x10, 0},
      {"rfred", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1a, 0x10, 0},
      {"rcred", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1b, 0x10, 0},
      {"rlred", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1c, 0x10, 0},
      {"rpred", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1d, 0x10, 0},
      {"exp", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1e, 0x10, 0},
      {"shatter", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1f, 0x10, 0},
      {"life", eD2BinFieldInputType::FIELDTYPE_BIT, 0x20, 0x10, 0},
      {"udead", eD2BinFieldInputType::FIELDTYPE_BIT, 0x21, 0x10, 0},
      {"green", eD2BinFieldInputType::FIELDTYPE_BIT, 0x22, 0x10, 0},
      {"nooverlays", eD2BinFieldInputType::FIELDTYPE_BIT, 0x23, 0x10, 0},
      {"notondead", eD2BinFieldInputType::FIELDTYPE_BIT, 0x27, 0x10, 0},
      {"noclear", eD2BinFieldInputType::FIELDTYPE_BIT, 0x24, 0x10, 0},
      {"overlay1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 2, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"overlay2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 4, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"overlay3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 6, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"overlay4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 8, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"pgsvoverlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xe, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"castoverlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 10, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"removerlay", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xc, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"stat", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x18, &MonsterTbls::sgtDataTable.pTxtItemStatCostLink},
      {"setfunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x1a, 0},
      {"remfunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x1c, 0},
      {"missile", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x3a, &MonsterTbls::sgtDataTable.pTxtMissilesLink},
      {"skill", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x38, &MonsterTbls::sgtDataTable.pTxtSkillsHeaderLink},
      {"colorpri", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x20, 0},
      {"colorshift", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x21, 0},
      {"light-r", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x22, 0},
      {"light-g", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x23, 0},
      {"light-b", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x24, 0},
      {"onsound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x26, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"offsound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x28, &MonsterTbls::sgtDataTable.pTxtSoundsLink},
      {"itemtype", eD2BinFieldInputType::FIELDTYPE_CODE_SHORT, 0, 0x2a, &MonsterTbls::sgtDataTable.pTxtItemTypesLink},
      {"itemtrans", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x2c, &MonsterTbls::sgtDataTable.pTxtColorsLink},
      {"gfxtype", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2d, 0},
      {"gfxclass", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x2e, 0},
      {"cltevent", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x30, &MonsterTbls::sgtDataTable.pTxtEventsLink},
      {"clteventfunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x32, 0},
      {"cltactivefunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x34, 0},
      {"srvactivefunc", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x36, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtStatesLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x6c7);
    MonsterTbls::sgtDataTable.pTxtStates = (D2StatesTxt*)CompileTxt(pMemory, "states", states, &MonsterTbls::sgtDataTable.nTxtStatesSize, 0x3c);
    if (MonsterTbls::sgtDataTable.nTxtStatesSize >= 0x100) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x6c9);
      exit(-1);
    }

    size_t nMaskBytes = ((MonsterTbls::sgtDataTable.nTxtStatesSize + 0x1f) / 32) * 4;
    size_t nAllocSize = nMaskBytes * 40;
    MonsterTbls::sgtDataTable.pStatesDataTbls = (D2StatesDataTbls*)D2_ALLOC_POOL_AT(nullptr, nAllocSize, ".\\DATATBLS\\DataTbls.cpp", 0x6ce);
    memset(MonsterTbls::sgtDataTable.pStatesDataTbls, 0, nAllocSize);
    for (int nStateIdx = 0; nStateIdx < (int)(sizeof(MonsterTbls::sgtDataTable.pSingleStateDataTbl) / sizeof(MonsterTbls::sgtDataTable.pSingleStateDataTbl[0])); nStateIdx++) {
      D2StatesDataTbls* pStateDataEntry = (D2StatesDataTbls*)((uint32_t*)MonsterTbls::sgtDataTable.pStatesDataTbls + nStateIdx * (nMaskBytes >> 2));
      MonsterTbls::sgtDataTable.pSingleStateDataTbl[nStateIdx] = pStateDataEntry;
      DATATBLS_BuildStatesDataBitMask(pStateDataEntry, nStateIdx);
    }

    DATATBLS_BuildStatesDataList(&MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x04, &MonsterTbls::sgtDataTable.nAllStatesDataTblFlag0x04Size, 4);
    DATATBLS_BuildStatesDataList(&MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x0B, &MonsterTbls::sgtDataTable.nAllStatesDataTblFlag0x0BSize, 0xb);
    DATATBLS_BuildStatesDataList((D2AllStatesDataTbl**)&MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x10, &MonsterTbls::sgtDataTable.nAllStatesDataTblFlag0x10Size, 0x10);
    DATATBLS_BuildStatesDataList((D2AllStatesDataTbl**)&MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x05, &MonsterTbls::sgtDataTable.nAllStatesDataTblFlag0x05Size, 5);
    TXT_States_AllocItemTypesStateDataTable((D2AllStatesDataTbl**)&MonsterTbls::sgtDataTable.pStatesItemTypesDataTbl, &MonsterTbls::sgtDataTable.nStatesItemTypesDataTblSize, 0x2a);
}

// Frees all states.txt-derived allocations from sgtDataTable: the D2StatesDataTbls block, four D2AllStatesDataTbl flag-indexed blocks (0x04, 0x0B, 0x10, 0x05), zeroes the single-state array, frees pTxtStates (adjusting the pointer by -1 row if gpaMiscTxtTables is set), and releases the Excel txt-link. Sets each pointer to null after freeing.
// @sourcefile .\DATATBLS\DataTbls.cpp
void __stdcall DATATBLS_FreeStatesTxtTables() {
    if (MonsterTbls::sgtDataTable.pStatesDataTbls) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pStatesDataTbls, ".\\DATATBLS\\DataTbls.cpp", 0x6e8);
      MonsterTbls::sgtDataTable.pStatesDataTbls = 0;
    }
    if (MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x04) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x04, ".\\DATATBLS\\DataTbls.cpp", 0x6ed);
      MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x04 = 0;
    }
    if (MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x0B) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x0B, ".\\DATATBLS\\DataTbls.cpp", 0x6f2);
      MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x0B = 0;
    }
    if (MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x10) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x10, ".\\DATATBLS\\DataTbls.cpp", 0x6f7);
      MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x10 = 0;
    }
    if (MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x05) {
      D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x05, ".\\DATATBLS\\DataTbls.cpp", 0x6fc);
      MonsterTbls::sgtDataTable.pAllStatesDataTblFlag0x05 = 0;
    }

    memset(MonsterTbls::sgtDataTable.pSingleStateDataTbl, 0, sizeof(MonsterTbls::sgtDataTable.pSingleStateDataTbl));
    if (MonsterTbls::sgtDataTable.pTxtStates) {
      D2StatesTxt* pMemoryToFree;
      if (gbTxtAllocCountHeader) {
        pMemoryToFree = (D2StatesTxt*)&MonsterTbls::sgtDataTable.pTxtStates[-1].skill;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        pMemoryToFree = MonsterTbls::sgtDataTable.pTxtStates;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtStatesLink);
}

// DataTbls init: builds the column descriptor list for pettype.txt and compiles it into the global pet-type table. Fills a local D2BinFieldInputStrc array describing each column (pet type id, group, basemax, the warp/range/partysend/unsummon/automap/drawhp bitflags, icontype, baseicon, mclass1-4/micon1-4, name keyword) with offsets/types into D2PetTypeTxt, creates the TxtLink, then calls CompileTxt to load the file. Stores result and row count in sgtDataTable.pTxtPetType / nTxtPetTypeSize. Halts if more than 255 rows; clamps size to 0x100. Called once during table loading.
// @sourcefile .\DATATBLS\DataTbls.cpp
void __fastcall TXT_AllocTxt_pettype(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc aFieldDefs[21] = {
      {"pet type", eD2BinFieldInputType::FIELDTYPE_NAME_I_INT, 0, 0, &MonsterTbls::sgtDataTable.pTxtPetTypeLink},
      {"group", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 8, 0},
      {"basemax", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 10, 0},
      {"warp", eD2BinFieldInputType::FIELDTYPE_BIT, 0, 4, 0},
      {"range", eD2BinFieldInputType::FIELDTYPE_BIT, 1, 4, 0},
      {"partysend", eD2BinFieldInputType::FIELDTYPE_BIT, 2, 4, 0},
      {"unsummon", eD2BinFieldInputType::FIELDTYPE_BIT, 3, 4, 0},
      {"automap", eD2BinFieldInputType::FIELDTYPE_BIT, 4, 4, 0},
      {"drawhp", eD2BinFieldInputType::FIELDTYPE_BIT, 5, 4, 0},
      {"icontype", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe, 0},
      {"baseicon", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x20, 0xf, 0},
      {"mclass1", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xb2, 0},
      {"micon1", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x20, 0x2f, 0},
      {"mclass2", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xb4, 0},
      {"micon2", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x20, 0x4f, 0},
      {"mclass3", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xb6, 0},
      {"micon3", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x20, 0x6f, 0},
      {"mclass4", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xb8, 0},
      {"micon4", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x20, 0x8f, 0},
      {"name", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0xc, (void*)DATATBLS_LookupStringId},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtPetTypeLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\DataTbls.cpp", 0x729);
    MonsterTbls::sgtDataTable.pTxtPetType = (D2PetTypeTxt*)CompileTxt(pMemory, "pettype", aFieldDefs, &MonsterTbls::sgtDataTable.nTxtPetTypeSize, 0xe0);
    if (MonsterTbls::sgtDataTable.nTxtPetTypeSize >= 0x100) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x72b);
      exit(-1);
    }

    /* Why it adjust size ? */ MonsterTbls::sgtDataTable.nTxtPetTypeSize = MonsterTbls::sgtDataTable.nTxtPetTypeSize <= 0 ? 0 : MonsterTbls::sgtDataTable.nTxtPetTypeSize;
    if (MonsterTbls::sgtDataTable.nTxtPetTypeSize < 0x100) {
      return;
    }

    MonsterTbls::sgtDataTable.nTxtPetTypeSize = 0x100;
}

// Tears down all D2Common data tables loaded from TXT/BIN files at shutdown or reload. Calls every subsystem's dedicated Free function (skills, states, items, monsters, levels, objects, overlays, missiles, tokens, inventory, arena, cube, etc.) and directly frees CharStats, PetType, Experience, and DifficultyLevels blocks via Fog::Memory::FreeServerMemory.
// @sourcefile .\DATATBLS\DataTbls.cpp
void __stdcall FreeTables() {
    D2PetTypeTxt* pMemoryToFree_00;
    D2ExperienceTxt* pMemoryToFree_01;
    int32_t nLineNum;
    DATATBLS_FreeMiscTxtTables();
    if (MonsterTbls::sgtDataTable.pTxtCharStats) {
      D2CharStatsTxt* pMemoryToFree;
      if (gbTxtAllocCountHeader) {
        nLineNum = 0x924;
        pMemoryToFree = (D2CharStatsTxt*)(MonsterTbls::sgtDataTable.pTxtCharStats[-1].Skill + 9);
        D2_FREE_POOL_AT(nullptr, pMemoryToFree, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nLineNum = 0x926;
        pMemoryToFree = MonsterTbls::sgtDataTable.pTxtCharStats;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    MissileTbls::MISSILETBLS_FreeTxt();
    OverlayTbls::OVERLAYTBLS_FreeOverlayTables();
    DATATBLS_FreeSkillsTxtTables();
    ItemTbls::ITEMTBLS_FreeItemStatCost();
    DATATBLS_FreeStatesTxtTables();
    if (MonsterTbls::sgtDataTable.pTxtPetType) {
      if (gbTxtAllocCountHeader) {
        nLineNum = 0x924;
        pMemoryToFree_00 = (D2PetTypeTxt*)(MonsterTbls::sgtDataTable.pTxtPetType[-1].nSkillId + 0xe);
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_00, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nLineNum = 0x926;
        pMemoryToFree_00 = MonsterTbls::sgtDataTable.pTxtPetType;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_00, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtPetTypeLink);
    ItemTbls::TXT_FreeTxt_Items();
    ItemTbls::ITEMTBLS_FreeProperties();
    ItemTbls::ITEMTBLS_FreeMagicAffixes();
    ItemTbls::ITEMTBLS_FreeRareAffixes();
    ItemTbls::ITEMTBLS_FreeUniqueItems();
    ItemTbls::ITEMTBLS_FreeSetsAndSetItems();
    ItemTbls::DATATBLS_UnloadQualityItemsTxt();
    ItemTbls::DATATBLS_UnloadLowQualityItemsTxt();
    ItemTbls::DATATBLS_UnloadGemsTxt();
    ItemTbls::DATATBLS_UnloadBooksTxt();
    ItemTbls::DATATBLS_UnloadItemRatioTxt();
    ItemTbls::FreeGambleTable();
    ItemTbls::ITEMTBLS_FreeItemTypes();
    MonsterTbls::DATATBLS_UnloadMonTypeTxt();
    TokTbls::FreeTokenTables();
    if (MonsterTbls::sgtDataTable.pTxtExperience) {
      if (gbTxtAllocCountHeader) {
        nLineNum = 0x924;
        pMemoryToFree_01 = (D2ExperienceTxt*)&MonsterTbls::sgtDataTable.pTxtExperience[-1].ExpRatio;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_01, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      } else {
        nLineNum = 0x926;
        pMemoryToFree_01 = MonsterTbls::sgtDataTable.pTxtExperience;
        D2_FREE_POOL_AT(nullptr, pMemoryToFree_01, ".\\DATATBLS\\DataTbls.cpp", 0x926);
      }
    }

    AnimTbls::ANIMDATA_FreeAnimDataRecord(MonsterTbls::sgtDataTable.pAnimTbls);
    MonsterTbls::MONSTERTBLS_UnloadMonsterTxts();
    LvlTbls::LVLTBLS_FreeLevelsTxt();
    LvlTbls::LVLTBLS_FreeLevelDefsTxt();
    LvlTbls::DATATBLS_UnloadLevelTypesTxt();
    LvlTbls::TXT_LvlTbls_Free();
    LvlTbls::TXT_LvlWarp_Free();
    LvlTbls::TXT_FreeTxt_LvlMaze();
    LvlTbls::TXT_FreeTxt_LvlLight();
    LvlTbls::TXT_FreeTxt_LvlTown();
    LvlTbls::TXT_FreeTxt_LvlEnv();
    LvlTbls::TXT_FreeTxt_LvlOutdoorFill();
    LvlTbls::LVLTBLS_FreeLvlTypeTileLibraries();
    LvlTbls::TXT_FreeTxt_LvlSub();
    LvlTbls::FreeAutoMapLvlTbls();
    ObjectTbls::TXT_FreeTxt_Objects();
    D2Common::Waypoints::TXT_FreeTxt_Waypoints();
    ObjectTbls::OBJECTTBLS_FreeObjGroupTxt();
    ObjectTbls::TXT_FreeTxt_ObjPreset();
    ObjectTbls::TXT_Shrines_Free();
    TokTbls::FreeInventoryTable();
    ItemTbls::ITEMTBLS_FreeRunes();
    FieldTbls::FIELDTBLS_FreeFieldData();
    BeltsTbls::FreeBeltsTxt();
    MonsterTbls::DATATBLS_UnloadMonItemPercentTxt();
    ArenaTbls::FreeArenaTxt();
    Txt::Cube::CUBE_FreeCubeMainTable();
    ArenaTbls::FreeCharTemplateTxt();
    Txt::Cube::FIELDTBLS_FreeTables_NoOp();
    if (!MonsterTbls::sgtDataTable.pTxtDifficultyLevels) {
      return;
    }
    if (gbTxtAllocCountHeader) {
      D2_FREE_POOL_AT(nullptr, &MonsterTbls::sgtDataTable.pTxtDifficultyLevels[-1].GambleUltra, ".\\DATATBLS\\DataTbls.cpp", 0x924);
      return;
    }

    D2_FREE_POOL_AT(nullptr, MonsterTbls::sgtDataTable.pTxtDifficultyLevels, ".\\DATATBLS\\DataTbls.cpp", 0x926);
}

// Initialises all D2Common game-data text tables by sequentially calling individual TXT_AllocTxt_* loaders for every table category (items, monsters, skills, sounds, overlays, stats, levels, objects, arena, cubemod, belts, etc.). Called once at startup with the Fog memory pool; bGametypeIsOBNetHost and nZero2 gate expansion-specific level sub-tables.
void __stdcall TXT_InitTxtFiles(D2PoolManagerStrc * pMemory, int32_t nZero2, int32_t bGametypeIsOBNetHost) {
    TXT_AllocTxt_VariousSmallTables(pMemory);
    ItemTbls::TXT_AllocTxt_itemtypes(pMemory);
    MonsterTbls::TXT_AllocTxt_montype(pMemory);
    MonsterTbls::TXT_AllocTxt_sounds(pMemory);
    TXT_AllocTxt_pettype(pMemory);
    OverlayTbls::TXT_AllocTxt_overlay(pMemory);
    ItemTbls::TXT_AllocTxt_itemstatcost(pMemory);
    ItemTbls::TXT_AllocTxt_properties(pMemory);
    MissileTbls::TXT_AllocTxt_missiles(pMemory);
    TXT_AllocTxt_states(pMemory);
    TXT_AllocTxt_skill_skilldesc(pMemory);
    TXT_AllocTxt_charstats(pMemory);
    ArenaTbls::TXT_LoadArenaTxt(pMemory);
    ArenaTbls::TXT_LoadCharTemplateTxt(pMemory);
    ItemTbls::TXT_AllocTxt_items(pMemory);
    ItemTbls::TXT_AllocTxt_MagicAffixes(pMemory);
    ItemTbls::TXT_AllocTxt_RareAffixes(pMemory);
    ItemTbls::TXT_AllocTxt_uniqueitems(pMemory);
    ItemTbls::TXT_AllocTxt_setitems(pMemory);
    ItemTbls::TXT_AllocTxt_gems(pMemory);
    ItemTbls::TXT_AllocTxt_books(pMemory);
    ItemTbls::TXT_AllocTxt_qualityitems(pMemory);
    ItemTbls::TXT_AllocTxt_lowqualityitems(pMemory);
    ItemTbls::TXT_AllocTxt_runes(pMemory);
    ItemTbls::TXT_AllocTxt_itemratio(pMemory);
    ItemTbls::TXT_AllocTxt_gamble(pMemory);
    TokTbls::TXT_AllocTxt_plrmode_plrtype(pMemory);
    TokTbls::TXT_AllocTxt_monmode(pMemory);
    TokTbls::TXT_AllocTxt_objtype_objmode(pMemory);
    TokTbls::TXT_AllocTxt_composit(pMemory);
    TokTbls::TXT_AllocTxt_armtype(pMemory);
    TXT_AllocTxt_experience(pMemory);
    MonsterTbls::sgtDataTable.pAnimTbls = AnimTbls::TXT_AllocTxt_AnimTbls(pMemory);
    MonsterTbls::TXT_AllocMonsterTables(pMemory);
    LvlTbls::TXT_AllocTxt_levels(pMemory);
    LvlTbls::TXT_AllocTxt_leveldefs(pMemory);
    LvlTbls::TXT_AllocTxt_lvltypes(pMemory);
    if (nZero2) {
      LvlTbls::LVLTBLS_LoadLvlTypeTileLibraries(pMemory);
    }

    LvlTbls::TXT_AllocTxt_lvlprest(pMemory, nZero2);
    LvlTbls::TXT_AllocTxt_lvlwarp(pMemory);
    LvlTbls::TXT_AllocTxt_lvlmaze(pMemory);
    LvlTbls::TXT_AllocTxt_lvllight(pMemory);
    LvlTbls::TXT_AllocTxt_lvltown(pMemory);
    LvlTbls::TXT_AllocTxt_lvlenv(pMemory);
    LvlTbls::TXT_AllocTxt_lvloutdoorfill(pMemory);
    LvlTbls::TXT_AllocTxt_lvlsub(pMemory, nZero2, bGametypeIsOBNetHost);
    LvlTbls::TXT_AllocTxt_automap(pMemory);
    D2Common::Waypoints::TXT_AllocTxt_waypoints(pMemory);
    ObjectTbls::TXT_AllocTxt_objects(pMemory);
    ObjectTbls::TXT_AllocTxt_objgroup(pMemory);
    ObjectTbls::TXT_AllocTxt_objspawn(pMemory);
    ObjectTbls::TXT_AllocTxt_objspawnpool(pMemory);
    ObjectTbls::TXT_AllocTxt_objkey(pMemory);
    ObjectTbls::TXT_AllocTxt_objcluster(pMemory);
    ObjectTbls::TXT_AllocTxt_objpreset(pMemory);
    ObjectTbls::TXT_AllocTxt_shrines(pMemory);
    TokTbls::TXT_AllocTxt_inventory(pMemory);
    FieldTbls::FIELDTBLS_LoadExpFieldFile(pMemory);
    BeltsTbls::LoadBeltsTxt(pMemory);
    MonsterTbls::DATATBLS_LoadMonItemPercentTxt(pMemory);
    Txt::Cube::FIELDTBLS_InitTxtFiles_NoOp(pMemory);
    Txt::Cube::CUBE_LoadCubeMainTable(pMemory);
    TXT_AllocTxt_difficultylevels(pMemory);
    MonsterTbls::TXT_FreeTxt_sounds();
}

} // namespace D2Common::DATATBLS::DataTbls

#if !defined(_WIN32) && D2_OS_MAC
#include "Source/Fog/Src/Excel/Excel.h"

namespace D2Common::DATATBLS::DataTbls {

// 1.14d mac: 001401ca
void DATATBLS_SwapTableRecords(const void * pFieldSizes, int32_t nRows, void * pData, int32_t nRecordSize) {
    if (gbTxtAllocCountHeader == 0) {
      return;
    }
    Fog::Src::Excel::TXT_SwapTableRecords(pFieldSizes, pData, nRows, nRecordSize);
}

} // namespace D2Common::DATATBLS::DataTbls
#endif
