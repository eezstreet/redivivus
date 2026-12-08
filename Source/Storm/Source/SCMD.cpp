#include "Source/Storm/Source/SCMD.h"
#include "Source/D2Client/ClientModeInGame.h"
#include "Source/Storm/H/stpl.h"
#include "Source/Storm/Source/SList.inline.h"
#include "Source/Storm/Source/SSystem.h"
#include "Source/Storm/Storm.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/D2MinMax.h"
#include "Source/Storm/Source/SCMD.data.h"
static_assert(sizeof(void*) != 4 || sizeof(CMDDEF) == 0x40, "SMemAlloc(sizeof(CMDDEF)): the 32-bit layout must be the 0x40 bytes 1.14d allocates");

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


#ifndef RECON_FPTD_pfnSCmdErrorCallback
#define RECON_FPTD_pfnSCmdErrorCallback
typedef int32_t (__stdcall *pfnSCmdErrorCallback)(uint32_t * pErrorInfo);
#endif
#ifndef RECON_FPTD_pfnSCmdUnknownArgCallback
#define RECON_FPTD_pfnSCmdUnknownArgCallback
typedef int (__stdcall *pfnSCmdUnknownArgCallback)(char * szArg);
#endif
#ifndef RECON_FPTD_SCMDCALLBACK
#define RECON_FPTD_SCMDCALLBACK
typedef BOOL (__stdcall *SCMDCALLBACK)(CMDPARAMS * pParams, char * szCmdLine);
#endif

StormLinkedListStrc gStormCmdListHeadBackslash = {
    /* .nLinkOffset = */ 0x0,
    /* .head = */ {
        /* .pPrevLink = */ (StormLinkStrc*)&gStormCmdListHeadBackslash.head.pPrevLink,
        /* .pNext = */ 0x0
    }
}; D2_GLOBAL_GUARD(gStormCmdListHeadBackslash, "gStormCmdListHeadBackslash");
StormLinkedListStrc gStormCmdListHeadSlash = {
    /* .nLinkOffset = */ 0x0,
    /* .head = */ {
        /* .pPrevLink = */ (StormLinkStrc*)&gStormCmdListHeadSlash.head.pPrevLink,
        /* .pNext = */ 0x0
    }
}; D2_GLOBAL_GUARD(gStormCmdListHeadSlash, "gStormCmdListHeadSlash");
static uint32_t gbScmdHasPriorityCommand = 0; D2_STATIC_GUARD(gbScmdHasPriorityCommand, "gbScmdHasPriorityCommand");

namespace Storm::Source {

// Parses command-line boolean argument with optional +/- prefix. Updates bitmask in cmdDef based on flags (sets bits on +/true, clears bits on -/false). Also updates external bitmask pointer if provided.
// @blizzard ConvertBool (SCMD.CPP)
static void __fastcall SCMD_ConvertBool(CMDDEF * cmdDef, char * str, uint32_t * outConsumed) {
    BOOL bSetFlags;
    uint32_t* pTradeBitmask;
    if (*str == '-') {
      bSetFlags = FALSE;
      *outConsumed = 1;
    } else if (*str == '+') {
      bSetFlags = TRUE;
      *outConsumed = 1;
    } else {
      bSetFlags = ((uint8_t)cmdDef->nArgTypeFlags & 1) != 1;
    }

    cmdDef->uValue.dwUnsignedValue &= ~cmdDef->dwSetMask;
    if (bSetFlags) {
      cmdDef->uValue.dwUnsignedValue = cmdDef->dwSetValue | cmdDef->uValue.dwUnsignedValue;
    }

    pTradeBitmask = (uint32_t*)cmdDef->pVariable;
    if (!pTradeBitmask) {
      return;
    }

    *pTradeBitmask &= ~cmdDef->dwSetMask;
    if (!bSetFlags) {
      return;
    }

    *(uint32_t*)cmdDef->pVariable |= cmdDef->dwSetValue;
}

// Parses command-line integer argument using strtol (signed) or strtoul (unsigned) based on command definition flags. Stores parsed value and reports consumed character count. Copies result to external buffer if provided.
// @blizzard ConvertNumber (SCMD.CPP)
static void __stdcall SCMD_ConvertNumber(CMDDEF * cmdDef, char * str, int * outConsumed) {
    uint32_t uParsedValue;
    char* pcParseEnd = 0;
    if (cmdDef->nArgTypeFlags & 1) {
      uParsedValue = strtol(str, &pcParseEnd, 0);
      cmdDef->uValue.bValue = uParsedValue;
    } else {
      uParsedValue = strtoul(str, &pcParseEnd, 0);
      cmdDef->uValue.bValue = uParsedValue;
    }
    if (pcParseEnd) {
      *outConsumed = (int)(pcParseEnd - str);
    } else {
      uint32_t pcStrEnd;
      pcStrEnd = SSTR::SStrLen(str);
      *outConsumed = pcStrEnd;
    }
    if (!cmdDef->pVariable) {
      return;
    }

    uint32_t nCopySize = cmdDef->dwVariableBytes;
    if (nCopySize > 4) {
      nCopySize = 4;
    }

    SMem::SMemCopy(cmdDef->pVariable, &cmdDef->uValue, nCopySize);
}

// @sourcefile .\SOURCE\SCMD.CPP
// @blizzard ConvertString (SCMD.CPP)
static void __stdcall SCMD_ConvertString(CMDDEF * cmdDef, char * str, uint32_t * outConsumed) {
    uint32_t nLen = SSTR::SStrLen(str);
    *outConsumed = nLen;
    if (cmdDef->uValue.szStringValue) {
      SMem::SMemFree(cmdDef->uValue.szStringValue, ".\\SOURCE\\SCMD.CPP", 0x8b, 0);
    }

    uint32_t nFlags = 0;
    uint32_t nLine = 0x8c;
    char* szValueCopy = ".\\SOURCE\\SCMD.CPP";
    szValueCopy = (char*)SMem::SMemAlloc(SSTR::SStrLen(str) + 1, szValueCopy, nLine, nFlags);
    cmdDef->uValue.szStringValue = szValueCopy;
    SSTR::SStrCopy(szValueCopy, str, 0x7fffffff);
    if (!cmdDef->pVariable) {
      return;
    }

    SSTR::SStrCopy((char*)cmdDef->pVariable, str, cmdDef->dwVariableBytes);
}

// @blizzard GenerateError (SCMD.CPP)
// 1.14d mac: 0000db26
static void __stdcall SCMD_GenerateError(uint32_t errorCode, pfnSCmdErrorCallback pfnCallback, char * szItem) {
    char szFmtBuf[256];
    {
      int nMsgIdx;
      UINT uID;
      switch (errorCode) {
        case 0x85100065:
          nMsgIdx = 0;
          uID = 0x5201;
          break;
        case 0x8510006d:
          nMsgIdx = 1;
          uID = 0x5202;
          break;
        case 0x6e:
          nMsgIdx = 2;
          uID = 0x5203;
          break;
        default:
          return;
      }
      char szMsgBuf[256];
      szMsgBuf[0] = '\0';
      LoadStringA(SSystem::StormGetInstance(), uID, szMsgBuf, 0x100);
      if (!szMsgBuf[0]) {
        SSTR::SStrCopy(szMsgBuf, gaSCMD_FallbackMessages[nMsgIdx], 0x100);
      }
      if (strstr(szMsgBuf, "%s")) {
        wsprintfA(szFmtBuf, szMsgBuf, szItem);
      } else {
        SSTR::SStrCopy(szFmtBuf, szMsgBuf, 0x100);
      }
      if (szFmtBuf[0]) {
        SSTR::SStrPack(szFmtBuf, "\n", 0x100);
      }
    }

    SErr::SErrSetLastError(errorCode);
    CMDERROR sCallbackArgs;
    sCallbackArgs.dwErrorCode = errorCode;
    sCallbackArgs.pszItem = szItem;
    sCallbackArgs.pszErrorText = szFmtBuf;
    (*pfnCallback)(&sCallbackArgs.dwErrorCode);
}

// @blizzard ProcessFile (SCMD.CPP)
static BOOL __stdcall SCMD_ProcessFile(char * filename, StormCmdProcessingStrc * pProcessing, CMDDEF * * dwCmdList, pfnSCmdUnknownArgCallback pfnCallback, pfnSCmdErrorCallback pfnErrorCallback) {
    DWORD dwBytesRead;
    HANDLE hFile = CreateFileA(filename, 0x80000000, 1, (LPSECURITY_ATTRIBUTES)0x0, 3, 0x8000000, (HANDLE)0x0);
    if (hFile == (HANDLE)-1) {
      if (pfnErrorCallback) {
        SCMD_GenerateError(0x6e, pfnErrorCallback, filename);
      }

      return 0;
    }

    DWORD nNumberOfBytesToRead = GetFileSize(hFile, (LPDWORD)0x0);
    char* lpBuffer = (char*)SMem::SMemAlloc(nNumberOfBytesToRead + 1, ".\\SOURCE\\SCMD.CPP", 0x153, 0);
    /* LPOVERLAPPED lpOverlapped for ReadFile */ /* LPDWORD lpNumberOfBytesRead for ReadFile */ /* DWORD nNumberOfBytesToRead for ReadFile */ /* LPVOID lpBuffer for ReadFile */ /* HANDLE hFile for ReadFile */ ReadFile(hFile, lpBuffer, nNumberOfBytesToRead, &dwBytesRead, (LPOVERLAPPED)0x0);
    /* HANDLE hObject for CloseHandle */ CloseHandle(hFile);
    lpBuffer[dwBytesRead] = '\0';
    char* pFileData = lpBuffer;
    BOOL nResult = SCMD_ProcessString(&pFileData, pProcessing, dwCmdList, pfnCallback, pfnErrorCallback);
    SMem::SMemFree(lpBuffer, ".\\SOURCE\\SCMD.CPP", 0x164, 0);
    return nResult;
}

// @blizzard FindFlagDef (SCMD.CPP)
static CMDDEF * __stdcall SCMD_FindFlagDef(CMDDEF * cmdList, char * str, int minLen) {
    int nStrLen = SSTR::SStrLen(str);
    int nBestLen = minLen - 1;
    CMDDEF* pBest = 0;
    for (CMDDEF* pCmd = cmdList; pCmd; pCmd = (intptr_t)pCmd->pNext <= 0 ? nullptr : pCmd->pNext) {
      int nCmdLen = pCmd->nTextLen;
      if (nCmdLen > nBestLen && nCmdLen <= nStrLen) {
        BOOL bMatch;
        if (pCmd->nArgTypeFlags & 0x100) {
          bMatch = !strncmp(pCmd->szName, str, nCmdLen);
        } else {
          bMatch = !_strnicmp(pCmd->szName, str, nCmdLen);
        }

        if (bMatch) {
          nBestLen = pCmd->nTextLen;
          pBest = pCmd;
        }
      }
    }

    return pBest;
}

// Registers one command-line argument definition into Storm's command list.
// @oracle SCmdRegisterArgument
// @oracle-source Storm export vector SCmdRegisterArgument @100cbcac -> code 10008240 = the traceback-named function .SCmdRegisterArgument, in Mac PPC 1.10b Storm
// @rename-basis Behaviour plus a cross-architecture body match. .SCmdRegisterArgument is reached from .SCmdRegisterArgList @10008550 with all eight PowerPC argument registers r3..r10 loaded; this function has the same eight arguments and is called from SCmdRegisterArgList 006c4e50 with the same eight values in the same order, (rec[0], rec[1], rec[2], 0, 0, 1, -1, rec[3]).
// @former-name SCMD_RegisterCommand
BOOL __stdcall SCmdRegisterArgument(uint32_t dwFlags, uint32_t dwId, char * szText, void * pVariable, uint32_t dwVariableBytes, uint32_t dwSetValue, uint32_t dwSetMask, SCMDCALLBACK pfnCallback) {
    CMDDEF* ppBackslashCmdNode;
    CMDDEF** pCmdDef;
    CMDDEF** pCmdDef2;
    CMDDEF* pPrevLink;
    CMDDEF* pListHead;
    if (!szText) {
      szText = "";
    }

    int32_t nTextLen = SSTR::SStrLen(szText);
    D2_CHECKS_BEGIN;
    D2_CHECK(nTextLen < 0x10);
    D2_CHECK(!dwVariableBytes || pVariable);
    D2_CHECK((dwFlags & 0x3000000) != 0x2000000 || !gbScmdHasPriorityCommand);
    D2_CHECK((dwFlags & 0x3000000) || nTextLen > 0);
    D2_CHECK((dwFlags & 0x30000) || !pVariable || dwVariableBytes == 4);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);

    if (!(dwFlags & 0x3000000)) {
      CMDDEF* pNewNode;
      pNewNode = (CMDDEF*)SMem::SMemAlloc(sizeof(CMDDEF), s___AUCMDDEF___0074c47c, -2, 8);
      if (pNewNode) {
        pNewNode->pPrev = 0;
        pNewNode->pNext = 0;
        pPrevLink = pNewNode;
      } else {
        pPrevLink = 0;
        pNewNode = (CMDDEF*)&gStormCmdListHeadSlash.head;
      }

      pListHead = pNewNode->pPrev;
      if (pListHead) {
        pCmdDef = (CMDDEF**)D2_StormNextLink(pNewNode, -1);
        *pCmdDef = pListHead;
        pNewNode->pPrev->pNext = pNewNode->pNext;
        pNewNode->pPrev = 0;
        pNewNode->pNext = 0;
      }

      StormLinkStrc* pTail = gStormCmdListHeadSlash.head.pPrevLink;
      pNewNode->pPrev = (CMDDEF*)pTail;
      pNewNode->pNext = (CMDDEF*)pTail->pNext;
      pTail->pNext = (intptr_t)pPrevLink;
      gStormCmdListHeadSlash.head.pPrevLink = (StormLinkStrc*)pNewNode;
    } else {
      ppBackslashCmdNode = (CMDDEF*)SMem::SMemAlloc(sizeof(CMDDEF), s___AUCMDDEF___0074c47c, -2, 8);
      if (ppBackslashCmdNode) {
        ppBackslashCmdNode->pPrev = 0;
        ppBackslashCmdNode->pNext = 0;
        pPrevLink = ppBackslashCmdNode;
      } else {
        pPrevLink = 0;
        ppBackslashCmdNode = (CMDDEF*)&gStormCmdListHeadBackslash.head;
      }

      pListHead = ppBackslashCmdNode->pPrev;
      if (pListHead) {
        pCmdDef2 = (CMDDEF**)D2_StormNextLink(ppBackslashCmdNode, -1);
        *pCmdDef2 = pListHead;
        ppBackslashCmdNode->pPrev->pNext = ppBackslashCmdNode->pNext;
        ppBackslashCmdNode->pPrev = 0;
        ppBackslashCmdNode->pNext = 0;
      }

      StormLinkStrc* pTail = gStormCmdListHeadBackslash.head.pPrevLink;
      ppBackslashCmdNode->pPrev = (CMDDEF*)pTail;
      ppBackslashCmdNode->pNext = (CMDDEF*)pTail->pNext;
      pTail->pNext = (intptr_t)pPrevLink;
      gStormCmdListHeadBackslash.head.pPrevLink = (StormLinkStrc*)ppBackslashCmdNode;
    }

    SSTR::SStrCopy(pPrevLink->szName, szText, 0x10);
    pPrevLink->nCmdGroupId = dwId;
    pPrevLink->nTextLen = nTextLen;
    pPrevLink->nArgTypeFlags = dwFlags;
    pPrevLink->pVariable = pVariable;
    pPrevLink->dwVariableBytes = dwVariableBytes;
    pPrevLink->dwSetMask = dwSetMask;
    pPrevLink->dwSetValue = dwSetValue;
    pPrevLink->pfnCallback = pfnCallback;
    if (!(dwFlags & 0x30000) && dwFlags & 1) {
      pPrevLink->uValue.dwUnsignedValue = dwSetValue;
    } else {
      pPrevLink->uValue.bValue = 0;
    }
    if ((dwFlags & 0x3000000) == 0x1000000) {
      gbScmdHasPriorityCommand = 1;
    }

    return 1;
}

// @blizzard PerformConversion (SCMD.CPP)
// 1.14d mac: 0000dec7
static BOOL __fastcall SCMD_PerformConversion(char * str, CMDDEF * cmdDef, int * outConsumed) {
    StormLinkedListStrc* pListHead;
    uint32_t nLine;
    uint32_t nFlags;
    CMDPARAMS sParams;
    CMDDEF* pOtherCmd;
    char* szSrcFile;
    *outConsumed = 0;
    uint32_t nArgTypeFlags = cmdDef->nArgTypeFlags & 0x30000;
    if (nArgTypeFlags) {
      if (nArgTypeFlags != 0x10000) {
        if (nArgTypeFlags != 0x20000) {
          return 0;
        }

        SCMD_ConvertString(cmdDef, str, (uint32_t*)outConsumed);
      } else {
        SCMD_ConvertNumber(cmdDef, str, outConsumed);
      }
    } else {
      SCMD_ConvertBool(cmdDef, str, (uint32_t*)outConsumed);
    }

    cmdDef->bSupplied = 1;
    if (cmdDef->pfnCallback) {
      BOOL nCbResult;
      sParams.dwFlags = cmdDef->nArgTypeFlags;
      sParams.dwId = cmdDef->nCmdGroupId;
      sParams.szName = cmdDef->szName;
      sParams.pVariable = cmdDef->pVariable;
      sParams.dwSetValue = cmdDef->dwSetValue;
      sParams.dwSetMask = cmdDef->dwSetMask;
      sParams.uValue = cmdDef->uValue;
      nCbResult = cmdDef->pfnCallback(&sParams, str);
      if (!nCbResult) {
        return 0;
      }
    }

    int i = 0;
    do {
      pListHead = &gStormCmdListHeadSlash;
      if (!i) {
        pListHead = &gStormCmdListHeadBackslash;
      }

      for (pOtherCmd = (CMDDEF*)pListHead->head.pNext; (intptr_t)pOtherCmd > 0; pOtherCmd = pOtherCmd->pNext) {
        if (pOtherCmd->nCmdGroupId == cmdDef->nCmdGroupId) {
          nArgTypeFlags = pOtherCmd->nArgTypeFlags & 0x30000;
          if (nArgTypeFlags == (cmdDef->nArgTypeFlags & 0x30000) && pOtherCmd != cmdDef) {
            pOtherCmd->bSupplied = 1;
            if (nArgTypeFlags == 0x20000) {
              if (pOtherCmd->uValue.szStringValue) {
                SMem::SMemFree(pOtherCmd->uValue.szStringValue, ".\\SOURCE\\SCMD.CPP", 0x120, 0);
              }

              nFlags = 0;
              nLine = 0x121;
              szSrcFile = ".\\SOURCE\\SCMD.CPP";
              szSrcFile = (char*)SMem::SMemAlloc(SSTR::SStrLen(cmdDef->uValue.szStringValue) + 1, szSrcFile, nLine, nFlags);
              pOtherCmd->uValue.szStringValue = szSrcFile;
              SSTR::SStrCopy(szSrcFile, cmdDef->uValue.szStringValue, 0x7fffffff);
            } else {
              pOtherCmd->uValue = cmdDef->uValue;
            }
          }
        }
      }

      i++;
    } while (i <= 1);

    return 1;
}

// @blizzard ProcessCurrentFlag (SCMD.CPP)
static BOOL __thiscall SCMD_ProcessCurrentFlag(StormCmdProcessingStrc * pProcessing, char * szArgLine, int * outConsumed) {
    *outConsumed = 0;
    CMDDEF* cmdDef = pProcessing->pCmdDef;
    pProcessing->pCmdDef = 0;
    while (cmdDef) {
      int nArgConsumed;
      if (!SCMD_PerformConversion(szArgLine, cmdDef, &nArgConsumed)) {
        return 0;
      }
      *outConsumed = *outConsumed > nArgConsumed ? *outConsumed : nArgConsumed;
      cmdDef = SCMD_FindFlagDef((intptr_t)cmdDef->pNext <= 0 ? nullptr : cmdDef->pNext, pProcessing->szName, pProcessing->nNameLen);
    }
    return 1;
}

// @blizzard ProcessFlags (SCMD.CPP)
static BOOL __stdcall SCMD_ProcessFlags(char * szText, StormCmdProcessingStrc * pProcessing, pfnSCmdErrorCallback pfnErrorCallback) {
    char szLastFlag[256];
    szLastFlag[0] = '\0';
    while (*szText) {
      // Find the best matching flag, combining it with the leading characters of the token's last flag where possible.
      int nTextLen = SSTR::SStrLen(szText);
      int nFlagLen = D2_MAX(1, SSTR::SStrLen(szLastFlag));
      CMDDEF* pCmdDef = nullptr;
      while (nFlagLen--) {
        if (nTextLen + nFlagLen < (int)sizeof(szLastFlag)) {
          SSTR::SStrCopy(szLastFlag + nFlagLen, szText, sizeof(szLastFlag));
          pCmdDef = SCMD_FindFlagDef((CMDDEF*)STORMLIST_GetHead(&gStormCmdListHeadSlash), szLastFlag, 0);
          if (pCmdDef) {
            nFlagLen = pCmdDef->nTextLen;
            szLastFlag[nFlagLen] = '\0';
            break;
          }
        }
      }
      if (!pCmdDef) {
        if (pfnErrorCallback) {
          SCMD_GenerateError(0x85100065, pfnErrorCallback, szText);
        }

        return 0;
      }

      szText += nFlagLen;
      while (SSTR::SStrChr("=:", *szText)) {
        ++szText;
      }

      pProcessing->pCmdDef = pCmdDef;
      pProcessing->nNameLen = nFlagLen;
      SSTR::SStrCopy(pProcessing->szName, szLastFlag, 0x7fffffff);
      // A flag that takes data and has none here waits for the next token.
      if (!*szText && (pCmdDef->nArgTypeFlags & 0x30000)) {
        return 1;
      }

      int nConsumed;
      if (!SCMD_ProcessCurrentFlag(pProcessing, szText, &nConsumed)) {
        return 0;
      }

      szText += nConsumed;
    }

    return 1;
}

// @blizzard ProcessToken (SCMD.CPP)
static BOOL __fastcall SCMD_ProcessToken(char * str, int noFileExpand, StormCmdProcessingStrc * pProcessing, CMDDEF * * cmdDefPtr, pfnSCmdUnknownArgCallback unknownCb, pfnSCmdErrorCallback errorCb) {
    if (*str == '@' && !noFileExpand) {
      return SCMD_ProcessFile(str + 1, pProcessing, cmdDefPtr, unknownCb, errorCb);
    }

    if (SSTR::SStrChr("-/", *str) && !noFileExpand) {
      pProcessing->pCmdDef = 0;
      return SCMD_ProcessFlags(str + 1, pProcessing, errorCb);
    }

    if (pProcessing->pCmdDef) {
      int nDataChars;
      return SCMD_ProcessCurrentFlag(pProcessing, str, &nDataChars);
    }

    if (*cmdDefPtr) {
      int nDataChars;
      if (!SCMD_PerformConversion(str, *cmdDefPtr, &nDataChars)) {
        return 0;
      }
      *cmdDefPtr = (intptr_t)(*cmdDefPtr)->pNext <= 0 ? nullptr : (*cmdDefPtr)->pNext;
      return 1;
    }

    if (unknownCb) {
      return (*unknownCb)(str);
    }

    if (errorCb) {
      SCMD_GenerateError(0x85100065, errorCb, str);
    }
    return 0;
}

// Registers an array of dwCount command-argument definitions by calling SCmdRegisterArgument once per 16-byte record. NULL list -> SetLastError(0x57); stops and returns FALSE on the first failed registration.
// @oracle SCmdRegisterArgList
// @oracle-source Storm export vector SCmdRegisterArgList @100cbca4 -> code 10008550 in Mac PPC 1.10b Storm
// @rename-basis Instruction-for-instruction cross-architecture match, the strongest available here. PPC 10008550: null-check the list pointer, else SetLastError(0x57) and return 0; loop dwCount times over 0x10-byte records loading +0, +4, +8, +0xc into r3, r4, r5, r10 with r6=0, r7=0, r8=1, r9=-1, and calling .SCmdRegisterArgument; bail out returning 0 on any failure; return 1. This function is the same loop with the same constants: SCmdRegisterArgument(rec[0], rec[1], rec[2], 0, 0, 1, -1, rec[3]) over records advanced by 4 dwords.
// @former-name FOG_AppendToBuffer (invented, and in the wrong module - it is not Fog and it appends to nothing)
// @namespace-fix moved Global -> Storm::Source::SCMD
BOOL __stdcall SCmdRegisterArgList(ARGLIST * pArgList, uint32_t nCount) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pArgList);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    uint32_t nIndex = 0;
    if (nCount <= 0) {
      return 1;
    }

    do {
      BOOL bRegistered;
      bRegistered = SCmdRegisterArgument(pArgList->dwFlags, pArgList->dwId, pArgList->szName, nullptr, 0, 1, -1, pArgList->pfnCallback);
      if (!bRegistered) {
        return 0;
      }

      nIndex++;
      pArgList++;
    } while (nIndex < nCount);

    return 1;
}

// @blizzard ProcessString (SCMD.CPP)
BOOL __fastcall SCMD_ProcessString(char * * ppszCursor, StormCmdProcessingStrc * pProcessing, CMDDEF * * pCmdList, pfnSCmdUnknownArgCallback pfnUnknownCallback, pfnSCmdErrorCallback pfnErrorCallback) {
    while (**ppszCursor) {
      char* pszNext = *ppszCursor;
      char szTokenBuf[256];
      BOOL bQuoted = FALSE;
      SSTR::SStrTokenize(&pszNext, szTokenBuf, 0x100, " ,;\"\t\n\r\x1a", (uint32_t*)&bQuoted);
      if (szTokenBuf[0] && !SCMD_ProcessToken(szTokenBuf, bQuoted, pProcessing, pCmdList, pfnUnknownCallback, pfnErrorCallback)) {
        break;
      }
      *ppszCursor = pszNext;
    }
    return !**ppszCursor;
}

// Tokenises a command string and dispatches each token against the registered command list, optionally skipping the first token. Reports 0x8510006d through the error callback when a required argument was not supplied.
// @oracle SCmdProcess
// @oracle-source Storm export vector SCmdProcess @100cbc94 -> code 100086c0 = the traceback-named function .SCmdProcess, in Mac PPC 1.10b Storm
// @rename-basis Behaviour plus a cross-architecture body match. .SCmdProcess reads r3..r6, i.e. exactly four arguments, and is the target of the two-argument command-line wrapper at 10008640 which supplies its own second argument as the literal 1. This function has the same four arguments and is likewise the target of SCmdProcessCommandLine 006c50b0, which calls it as (GetCommandLineA(), 1, arg1, arg2) - the same literal 1 in the same slot, which is the skip-argv[0] flag.
// @former-name SCMD_ParseCommandLine (also resolves a duplicate-name collision: 006c4a00 carried the same name)
// 1.14d mac: 0000d532
int __stdcall SCmdProcess(char * szCommandLine, int bSkipFirstToken, pfnSCmdUnknownArgCallback pfnUnknownCallback, pfnSCmdErrorCallback pfnErrorCallback) {
    D2_CHECKS_BEGIN;
    D2_CHECK(szCommandLine);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (bSkipFirstToken) {
      SSTR::SStrTokenize(&szCommandLine, nullptr, 0, " ,;\"\t\n\r\x1a", nullptr);
    }

    StormCmdProcessingStrc sProcessing;
    SMem::SMemZero(&sProcessing, sizeof(sProcessing));
    CMDDEF* pNextArg = (CMDDEF*)(gStormCmdListHeadBackslash.head.pNext <= 0 ? 0 : gStormCmdListHeadBackslash.head.pNext);
    if (!SCMD_ProcessString(&szCommandLine, &sProcessing, &pNextArg, pfnUnknownCallback, pfnErrorCallback)) {
      return 0;
    }

    BOOL bAllFilled = TRUE;
    while (pNextArg && bAllFilled) {
      if ((pNextArg->nArgTypeFlags & 0x3000000) == 0x2000000) {
        bAllFilled = FALSE;
      } else {
        pNextArg = (intptr_t)pNextArg->pNext <= 0 ? nullptr : pNextArg->pNext;
      }
    }
    if (pfnErrorCallback && !bAllFilled) {
      SCMD_GenerateError(0x8510006d, pfnErrorCallback, "");
    }
    return bAllFilled;
}

void StaticInit_gStormCmdListBackslash() {
    gStormCmdListHeadBackslash.head.pNext = ~(uintptr_t)&gStormCmdListHeadBackslash.head;
    atexit(StaticFini_gStormCmdListBackslash);
}

void StaticInit_gStormCmdListSlash() {
    gStormCmdListHeadSlash.head.pNext = ~(uintptr_t)&gStormCmdListHeadSlash.head;
    atexit(StaticFini_gStormCmdListSlash);
}

// Runs at exit: removes every element from the Storm command-argument list gStormCmdListHeadBackslash, then unlinks the list head itself.
void StaticFini_gStormCmdListBackslash() {
    StormLinkStrc** pBackLink;
    ((TSList<CMDDEF, TSGetLink<CMDDEF>>*)&gStormCmdListHeadBackslash)->UnlinkAll();
    if (!gStormCmdListHeadBackslash.head.pPrevLink) {
      return;
    }

    pBackLink = (StormLinkStrc**)D2_StormNextLink(&gStormCmdListHeadBackslash.head, -1);
    *pBackLink = gStormCmdListHeadBackslash.head.pPrevLink;
    gStormCmdListHeadBackslash.head.pPrevLink->pNext = gStormCmdListHeadBackslash.head.pNext;
    gStormCmdListHeadBackslash.head.pPrevLink = 0;
    gStormCmdListHeadBackslash.head.pNext = 0;
}

// Runs at exit: removes every element from the Storm command-argument list gStormCmdListHeadSlash, then unlinks the list head itself.
void StaticFini_gStormCmdListSlash() {
    StormLinkStrc** pBackLink;
    ((TSList<CMDDEF, TSGetLink<CMDDEF>>*)&gStormCmdListHeadSlash)->UnlinkAll();
    if (!gStormCmdListHeadSlash.head.pPrevLink) {
      return;
    }

    pBackLink = (StormLinkStrc**)D2_StormNextLink(&gStormCmdListHeadSlash.head, -1);
    *pBackLink = gStormCmdListHeadSlash.head.pPrevLink;
    gStormCmdListHeadSlash.head.pPrevLink->pNext = gStormCmdListHeadSlash.head.pNext;
    gStormCmdListHeadSlash.head.pPrevLink = 0;
    gStormCmdListHeadSlash.head.pNext = 0;
}

} // namespace Storm::Source