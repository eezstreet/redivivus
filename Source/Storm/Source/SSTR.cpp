#include "Source/Storm/Source/SSTR.h"
#include "Source/Storm/Source/SErr.h"
#include "Source/Storm/Source/SMem.h"
#include "Source/globals/globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/Storm/Source/SSTR.data.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


static int gdwUTF8ConversionTab[6] = { 0x0, 0x3080, 0xe2080, 0x3c82080, -0x5f7df80, -0x7df7df80 }; D2_STATIC_GUARD(gdwUTF8ConversionTab, "gdwUTF8ConversionTab");
static uint8_t gaUTF8ByteCountTable[256] = {
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x1,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x2,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x3,
    0x4,
    0x4,
    0x4,
    0x4,
    0x5,
    0x5,
    0x5,
    0x5
}; D2_STATIC_GUARD(gaUTF8ByteCountTable, "gaUTF8ByteCountTable");
int gaUTF8LeadByteMarks[8] = { 0x0, 0x0, 0xc0, 0xe0, 0xf0, 0xf8, 0xfc, 0x0 }; D2_GLOBAL_GUARD(gaUTF8LeadByteMarks, "gaUTF8LeadByteMarks");
static uint16_t gszUnicodeLatin1_1[256] = {
    0x0,
    0x1,
    0x2,
    0x3,
    0x4,
    0x5,
    0x6,
    0x7,
    0x8,
    0x9,
    0xa,
    0xb,
    0xc,
    0xd,
    0xe,
    0xf,
    0x10,
    0x11,
    0x12,
    0x13,
    0x14,
    0x15,
    0x16,
    0x17,
    0x18,
    0x19,
    0x1a,
    0x1b,
    0x1c,
    0x1d,
    0x1e,
    0x1f,
    0x20,
    0x21,
    0x22,
    0x23,
    0x24,
    0x25,
    0x26,
    0x27,
    0x28,
    0x29,
    0x2a,
    0x2b,
    0x2c,
    0x2d,
    0x2e,
    0x2f,
    0x30,
    0x31,
    0x32,
    0x33,
    0x34,
    0x35,
    0x36,
    0x37,
    0x38,
    0x39,
    0x3a,
    0x3b,
    0x3c,
    0x3d,
    0x3e,
    0x3f,
    0x40,
    0x41,
    0x42,
    0x43,
    0x44,
    0x45,
    0x46,
    0x47,
    0x48,
    0x49,
    0x4a,
    0x4b,
    0x4c,
    0x4d,
    0x4e,
    0x4f,
    0x50,
    0x51,
    0x52,
    0x53,
    0x54,
    0x55,
    0x56,
    0x57,
    0x58,
    0x59,
    0x5a,
    0x5b,
    0x5c,
    0x5d,
    0x5e,
    0x5f,
    0x60,
    0x61,
    0x62,
    0x63,
    0x64,
    0x65,
    0x66,
    0x67,
    0x68,
    0x69,
    0x6a,
    0x6b,
    0x6c,
    0x6d,
    0x6e,
    0x6f,
    0x70,
    0x71,
    0x72,
    0x73,
    0x74,
    0x75,
    0x76,
    0x77,
    0x78,
    0x79,
    0x7a,
    0x7b,
    0x7c,
    0x7d,
    0x7e,
    0x7f,
    0x20ac,
    0xffff,
    0x201a,
    0x192,
    0x201e,
    0x2026,
    0x2020,
    0x2021,
    0x2c6,
    0x2030,
    0x160,
    0x2039,
    0x152,
    0xffff,
    0x17d,
    0xffff,
    0xffff,
    0x2018,
    0x2019,
    0x201c,
    0x201d,
    0x2022,
    0x2013,
    0x2014,
    0x2dc,
    0x2122,
    0x161,
    0x203a,
    0x153,
    0xffff,
    0x17e,
    0x178,
    0xa0,
    0xa1,
    0xa2,
    0xa3,
    0xa4,
    0xa5,
    0xa6,
    0xa7,
    0xa8,
    0xa9,
    0xaa,
    0xab,
    0xac,
    0xad,
    0xae,
    0xaf,
    0xb0,
    0xb1,
    0xb2,
    0xb3,
    0xb4,
    0xb5,
    0xb6,
    0xb7,
    0xb8,
    0xb9,
    0xba,
    0xbb,
    0xbc,
    0xbd,
    0xbe,
    0xbf,
    0xc0,
    0xc1,
    0xc2,
    0xc3,
    0xc4,
    0xc5,
    0xc6,
    0xc7,
    0xc8,
    0xc9,
    0xca,
    0xcb,
    0xcc,
    0xcd,
    0xce,
    0xcf,
    0xd0,
    0xd1,
    0xd2,
    0xd3,
    0xd4,
    0xd5,
    0xd6,
    0xd7,
    0xd8,
    0xd9,
    0xda,
    0xdb,
    0xdc,
    0xdd,
    0xde,
    0xdf,
    0xe0,
    0xe1,
    0xe2,
    0xe3,
    0xe4,
    0xe5,
    0xe6,
    0xe7,
    0xe8,
    0xe9,
    0xea,
    0xeb,
    0xec,
    0xed,
    0xee,
    0xef,
    0xf0,
    0xf1,
    0xf2,
    0xf3,
    0xf4,
    0xf5,
    0xf6,
    0xf7,
    0xf8,
    0xf9,
    0xfa,
    0xfb,
    0xfc,
    0xfd,
    0xfe,
    0xff
}; D2_STATIC_GUARD(gszUnicodeLatin1_1, "gszUnicodeLatin1_1");
static unsigned int guStringAlignmentTemp = {}; D2_STATIC_GUARD(guStringAlignmentTemp, "guStringAlignmentTemp");
static uint32_t gbSStrConversionTablesInitialized = 0; D2_STATIC_GUARD(gbSStrConversionTablesInitialized, "gbSStrConversionTablesInitialized");
static double gdPow10Table[200] = {}; D2_STATIC_GUARD(gdPow10Table, "gdPow10Table");

namespace Storm::Source::SSTR {

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrChr(const char *, char)
// @oracle-basis CONTRADICTION. The old name claimed the function cuts a string; it does nothing of the kind. Body is
// strchr with Storm's house NULL guard: on NULL set last error 0x57 and return NULL, otherwise scan
// forward and return a pointer to the FIRST occurrence of the char, or NULL. Two parameters. The only
// other forward/reverse scanner in the module is the reverse one. Corroborated by its own callers:
// SStrTokenize calls it three times to test a character against a delimiter set.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_CutStringBeginingTillFoundString
char * __stdcall SStrChr(char * szText, char cTarget) {
    D2_CHECKS_BEGIN;
    D2_CHECK(szText);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), nullptr);
    char cCur = *szText;
    while (true) {
      if (cCur == '\0') {
        return nullptr;
      }
      if (cCur == cTarget) {
        break;
      }

      cCur = szText[1];
      szText++;
    }

    return szText;
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrChrR(const char *, char)
// @oracle-basis Same guard, but records the LAST match while scanning to the terminator and returns that. Two
// parameters. SStrChr and SStrChrR are the only two single-character search functions in the module and
// they differ exactly as the two API names do.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_FindLastChar
char * __stdcall SStrChrR(char * szText, char cTarget) {
    D2_CHECKS_BEGIN;
    D2_CHECK(szText);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), nullptr);
    char* pLastMatch = 0;
    char cCur = *szText;
    while (cCur != '\0') {
      char* pNext;
      if (cCur == cTarget) {
        pLastMatch = szText;
      }

      pNext = szText + 1;
      cCur = *pNext;
      szText++;
    }

    return pLastMatch;
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrCmp(const char *, const char *, unsigned long)
// @oracle-basis Three parameters; NULL guard sets error 0x57 and returns the pointer difference; otherwise a straight
// call to the CRT strncmp. The case-sensitive half of the only Cmp/CmpI pair in the module.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_CompareTwoStringCaseSensitive
int32_t __stdcall SStrCmp(char * str_1, char * str_2, uint32_t nMaxCount) {
    D2_CHECKS_BEGIN;
    D2_CHECK(str_1);
    D2_CHECK(str_2);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), (int32_t)(str_1 - str_2));
    int nResult = strncmp(str_1, str_2, nMaxCount);
    return nResult;
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrCmpI(const char *, const char *, unsigned long)
// @oracle-basis Identical to SStrCmp except it calls _strnicmp. The case-insensitive half of the pair.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_CompareTwoStringNoCaseSensitive
int32_t __stdcall SStrCmpI(char * str_1, char * str_2, uint32_t nMaxCount) {
    D2_CHECKS_BEGIN;
    D2_CHECK(str_1);
    D2_CHECK(str_2);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), (int32_t)(str_1 - str_2));
    int nResult = _strnicmp(str_1, str_2, nMaxCount);
    return nResult;
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrCopy(char *, const char *, unsigned long)
// @oracle-basis Three parameters (dst, src, dstsize). Bounded copy with the word-at-a-time zero-byte trick, always
// NUL-terminates at dst[dstsize-1], returns the number of characters written. The only bounded copy in
// the module; the append variant (SStrPack) is distinguished by first walking dst to its terminator.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_CopyStringWithSetLength
uint32_t __stdcall SStrCopy(char * szBufferOutput, char * szBufferInput, int32_t nBufferOutputLength) {
    int nOffset;
    char cByte;
    uint32_t dwMask1;
    uint32_t dwMask2;
    uint32_t dwWord;
    int nOffsetPrev;
    char* pDstLast;
    D2_CHECKS_BEGIN;
    D2_CHECK(szBufferOutput);
    D2_CHECK(szBufferInput);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (nBufferOutputLength) {
      pDstLast = szBufferOutput + (nBufferOutputLength - 1);
      for (nOffset = (int)(szBufferOutput - pDstLast); (uintptr_t)szBufferInput & 3 && nOffset; nOffset++) {
        dwWord = *(uint32_t*)szBufferInput;
        szBufferInput = (char*)((char*)szBufferInput + 1);
        pDstLast[nOffset] = (char)dwWord;
        if ((char)dwWord == '\0') {
          return (uint32_t)(pDstLast - szBufferOutput + nOffset);
        }
      }

      nOffset += 3;
      if (nOffset < 0) {
        dwWord = *(uint32_t*)szBufferInput;
        dwMask2 = dwWord + 0x7efefeff ^ -dwWord - 1;
        dwMask1 = -dwWord - 1 | dwWord;
        nOffsetPrev = nOffset;
        while (true) {
          dwMask2 &= 0x81010101;
          szBufferInput = (char*)((char*)szBufferInput + 4);
          if (dwMask2) {
            break;
          }

          nOffset = nOffsetPrev + 4;
          *(uint32_t*)(pDstLast + (nOffsetPrev - 3)) = dwWord;
          if (nOffset >= 0) {
            goto copy_tail_bytes;
          }

          dwWord = *(uint32_t*)szBufferInput;
          dwMask2 = dwWord + 0x7efefeff ^ dwMask1 - dwWord;
          dwMask1 = dwMask1 - dwWord | dwWord;
          nOffsetPrev = nOffset;
        }

        cByte = (char)dwWord;
        nOffset = nOffsetPrev;
        while (true) {
          if (cByte == '\0') {
            pDstLast[nOffset - 3] = (char)dwWord;
            return (uint32_t)(pDstLast - szBufferOutput + nOffset - 3);
          }
          if ((char)(dwWord >> 8) == '\0') {
            *(short int*)(pDstLast + (nOffset - 3)) = (short int)dwWord;
            return (uint32_t)(pDstLast - szBufferOutput + nOffset - 2);
          }
          if (!(dwWord & 0xff0000)) {
            *(short int*)(pDstLast + (nOffset - 3)) = (short int)dwWord;
            pDstLast[nOffset - 1] = '\0';
            return (uint32_t)(pDstLast - szBufferOutput + nOffset - 1);
          }

          *(uint32_t*)(pDstLast + (nOffset - 3)) = dwWord;
          if (!(dwWord & -16777216)) {
            return (uint32_t)(pDstLast - szBufferOutput + nOffset);
          }

          nOffset += 4;
          guStringAlignmentTemp = dwMask2;
          if (nOffset >= 0) {
            break;
          }

          dwWord = *(uint32_t*)szBufferInput;
          szBufferInput = (char*)((char*)szBufferInput + 4);
          cByte = (char)dwWord;
        }
      }

      copy_tail_bytes:
      for (nOffset += -3; nOffset; nOffset++) {
        dwWord = *(uint32_t*)szBufferInput;
        szBufferInput = (char*)((char*)szBufferInput + 1);
        pDstLast[nOffset] = (char)dwWord;
        if ((char)dwWord == '\0') {
          return (uint32_t)(pDstLast - szBufferOutput + nOffset);
        }
      }
      *pDstLast = '\0';
      return (uint32_t)(pDstLast - szBufferOutput + nOffset);
    }

    return 0;
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrLen(const char *)
// @oracle-basis One parameter. NULL guard then the word-at-a-time strlen. The only length function in the module.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed GetStringLength
uint32_t __stdcall SStrLen(char * szText) {
    D2_CHECKS_BEGIN;
    D2_CHECK(szText);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    uint32_t dwCarry = -1;
    char* pScan;
    for (pScan = szText; (uintptr_t)pScan & 3; pScan++) {
      if (*pScan == '\0') {
        return (uint32_t)(pScan - szText);
      }
    }

    while (true) {
      uint32_t dwWord = *(uint32_t*)pScan;
      dwCarry -= dwWord;
      uint32_t dwZeroMask = dwWord + 0x7efefeff ^ dwCarry;
      pScan += sizeof(dwWord);
      dwCarry |= dwWord;
      dwZeroMask &= 0x81010101;
      if (dwZeroMask) {
        if ((char)dwWord == '\0') {
          pScan -= sizeof(dwWord);
          break;
        }
        if ((char)(dwWord >> 8) == '\0') {
          pScan -= sizeof(dwWord) - 1;
          break;
        }
        if (!(dwWord & 0xff0000)) {
          pScan -= sizeof(dwWord) - 2;
          break;
        }
        if (!(dwWord & 0xff000000)) {
          pScan -= 1;
          break;
        }

        guStringAlignmentTemp = dwZeroMask;
      }
    }

    return (uint32_t)(pScan - szText);
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrPack(char *, const char *, unsigned long)
// @oracle-basis Three parameters (dst, src, dstsize). Walks dst to its terminator with the same word-at-a-time scan
// SStrLen uses, then runs SStrCopy's bounded-copy loop from there. That is bounded strcat, which is what
// SStrPack is. Distinguished from SStrCopy purely by the leading end-of-destination scan.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_AppendStringOptimized
uint32_t __stdcall SStrPack(LPSTR szText, char * szSource, uint32_t nBufferLength) {
    char* pScan;
    int nOffset;
    char cByte;
    uint32_t dwZeroMask;
    uint32_t dwCarry;
    uint32_t dwWord;
    uint32_t dwWord2;
    int nOffsetPrev;
    LPSTR pDstLast;
    uint32_t* pScanNext;
    D2_CHECKS_BEGIN;
    D2_CHECK(szText);
    D2_CHECK(szSource);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (nBufferLength) {
      dwCarry = -1;
      pDstLast = szText + (nBufferLength - 1);
      pScan = szText;
      if (nBufferLength != 0x7fffffff) {
        *pDstLast = '\0';
      }

      for (; pScanNext = (uint32_t*)pScan , dwWord = guStringAlignmentTemp , ((uintptr_t)pScan & 3) != 0; pScan = (char*)((char*)pScan + 1)) {
        if ((char)*(uint32_t*)pScan == '\0') {
          goto append_source;
        }
      }

      do {
        do {
          guStringAlignmentTemp = dwWord;
          pScan = (char*)pScanNext;
          dwWord2 = *(uint32_t*)pScan;
          dwWord = dwCarry - dwWord2;
          dwCarry = dwWord | dwWord2;
          dwZeroMask = (dwWord2 + 0x7efefeff ^ dwWord) & 0x81010101;
          pScanNext = (uint32_t*)pScan + 1;
          dwWord = guStringAlignmentTemp;
        } while (!dwZeroMask);

        if ((char)dwWord2 == '\0') {
          goto append_source;
        }
        if ((char)(dwWord2 >> 8) == '\0') {
          pScan = (char*)((char*)pScan + 1);
          goto append_source;
        }
        if (!(dwWord2 & 0xff0000)) {
          pScan = (char*)((char*)pScan + 2);
          goto append_source;
        }

        dwWord = dwZeroMask;
      } while (dwWord2 & -16777216);

      pScan = (char*)((char*)pScan + 3);
      append_source:
      for (nOffset = (int)(pScan - pDstLast); (uintptr_t)szSource & 3 && nOffset; nOffset++) {
        dwWord = *(uint32_t*)szSource;
        szSource = (char*)((char*)szSource + 1);
        pDstLast[nOffset] = (char)dwWord;
        if ((char)dwWord == '\0') {
          return (uint32_t)(pDstLast - szText + nOffset);
        }
      }
      nOffset += 3;
      if (nOffset < 0) {
        dwWord = *(uint32_t*)szSource;
        dwWord2 = dwWord + 0x7efefeff ^ dwCarry - dwWord;
        dwCarry = dwCarry - dwWord | dwWord;
        nOffsetPrev = nOffset;
        while (true) {
          dwWord2 &= 0x81010101;
          szSource = (char*)((char*)szSource + 4);
          if (dwWord2) {
            break;
          }

          nOffset = nOffsetPrev + 4;
          *(uint32_t*)(pDstLast + (nOffsetPrev - 3)) = dwWord;
          if (nOffset >= 0) {
            goto copy_tail_bytes;
          }

          dwWord = *(uint32_t*)szSource;
          dwWord2 = dwWord + 0x7efefeff ^ dwCarry - dwWord;
          dwCarry = dwCarry - dwWord | dwWord;
          nOffsetPrev = nOffset;
        }

        cByte = (char)dwWord;
        nOffset = nOffsetPrev;
        while (true) {
          if (cByte == '\0') {
            pDstLast[nOffset - 3] = (char)dwWord;
            return (uint32_t)(pDstLast - szText + nOffset - 3);
          }
          if ((char)(dwWord >> 8) == '\0') {
            *(short int*)(pDstLast + (nOffset - 3)) = (short int)dwWord;
            return (uint32_t)(pDstLast - szText + nOffset - 2);
          }
          if (!(dwWord & 0xff0000)) {
            *(short int*)(pDstLast + (nOffset - 3)) = (short int)dwWord;
            pDstLast[nOffset - 1] = '\0';
            return (uint32_t)(pDstLast - szText + nOffset - 1);
          }

          *(uint32_t*)(pDstLast + (nOffset - 3)) = dwWord;
          if (!(dwWord & -16777216)) {
            return (uint32_t)(pDstLast - szText + nOffset);
          }

          nOffset += 4;
          guStringAlignmentTemp = dwWord2;
          if (nOffset >= 0) {
            break;
          }

          dwWord = *(uint32_t*)szSource;
          szSource = (char*)((char*)szSource + 4);
          cByte = (char)dwWord;
        }
      }

      copy_tail_bytes:
      for (nOffset += -3; nOffset; nOffset++) {
        dwCarry = *(uint32_t*)szSource;
        szSource = (char*)((char*)szSource + 1);
        pDstLast[nOffset] = (char)dwCarry;
        if ((char)dwCarry == '\0') {
          return (uint32_t)(pDstLast - szText + nOffset);
        }
      }
      *pDstLast = '\0';
      return (uint32_t)(pDstLast - szText + nOffset);
    }

    return 0;
}

static uint32_t SSTR_ISStrVPrintf(char * szFormat, size_t nSize, char * pBuffer, va_list pArgs) {
    if (nSize) {
      if (nSize != 0x7fffffff) {
        uint32_t nWritten = vsnprintf(pBuffer, nSize, szFormat, pArgs);
        if (nWritten >= nSize) {
          const size_t nLast = nSize - 1;
          pBuffer[nLast] = '\0';
          return (uint32_t)nLast;
        }
        return nWritten;
      }
      return vsprintf(pBuffer, szFormat, pArgs);
    }
    return 0;
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrPrintf(char *, unsigned long, const char *, ...)
// @oracle-basis The only __cdecl varargs formatter in the module: (out, size, format, ...), NULL guard on out and
// format, then hands &stack varargs to the shared internal worker. Its sibling takes an explicit
// va_list and is SStrVPrintf.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_printfToPointer
uint32_t SStrPrintf(char * szOutput, uint32_t nSize, char * Format, ...) {
    va_list __va;
    va_start(__va, Format);
    D2_CHECKS_BEGIN;
    D2_CHECK(szOutput);
    D2_CHECK(Format);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    uint32_t nWritten = SSTR_ISStrVPrintf(Format, nSize, szOutput, __va);
    return nWritten;
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrVPrintf(char *, unsigned long, const char *, char *)
// @oracle-basis Four parameters, the fourth an explicit va_list; same NULL guard and same internal worker as
// SStrPrintf. The va_list/varargs split is exactly what separates the two API names.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_Vsnprintf
uint32_t SStrVPrintf(char * szOutput, uint32_t nSize, char * szFormatString, va_list vaArgs) {
    D2_CHECKS_BEGIN;
    D2_CHECK(szOutput);
    D2_CHECK(szFormatString);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    uint32_t nWritten = SSTR_ISStrVPrintf(szFormatString, nSize, szOutput, vaArgs);
    return nWritten;
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrTokenize(const char **, char *, unsigned long, const char *, int *)
// @oracle-basis Parameter-for-parameter with the API signature: (char **cursor, char *tokenOut, unsigned long maxLen,
// const char *delimiters, int *pbWasQuoted). Advances *cursor past the token, honours quoting when the
// delimiter set contains '\"', writes the bounded token, and reports through the fifth argument whether
// the token was quoted. Five parameters and there is no other tokenizer in the module.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_ExtractQuotedToken
void __stdcall SStrTokenize(char * * ppszCursor, char * szTokenOut, uint32_t nMaxLen, char * szDelimiters, uint32_t * pbWasQuoted) {
    D2_CHECKS_BEGIN;
    D2_CHECK(ppszCursor);
    D2_CHECKS_ASSUME_(ppszCursor);
    D2_CHECK(*ppszCursor);
    D2_CHECKS_ASSUME_(*ppszCursor);
    D2_CHECK(szTokenOut || !nMaxLen);
    D2_CHECK(szDelimiters);
    D2_CHECKS_END_VOID(SErr::SErrSetLastError(0x57));

    BOOL bHasQuoteDelim = SStrChr(szDelimiters, '\"') != nullptr;
    char* pRead = *ppszCursor;
    BOOL bInQuote = FALSE;
    uint32_t bWasQuoted = 0;

    while (*pRead && SStrChr(szDelimiters, *pRead)) {
      if (bHasQuoteDelim && *pRead == '\"') {
        bWasQuoted = 1;
        bInQuote = TRUE;
        pRead++;
        break;
      }
      pRead++;
    }

    uint32_t nWritten = 0;
    char cCur;
    while ((cCur = *pRead) != '\0') {
      if (bHasQuoteDelim && cCur == '\"') {
        if (nWritten && !bInQuote) {
          break;
        }
        bInQuote = !bInQuote;
        pRead++;
        bWasQuoted = 1;
        if (!bInQuote) {
          break;
        }
        continue;
      }

      if (!bInQuote && SStrChr(szDelimiters, cCur)) {
        pRead++;
        break;
      }
      if (nWritten + 1 < nMaxLen) {
        szTokenOut[nWritten++] = cCur;
      }
      pRead++;
    }

    if (nWritten < nMaxLen) {
      szTokenOut[nWritten] = '\0';
    }

    *ppszCursor = pRead;
    if (pbWasQuoted) {
      *pbWasQuoted = bWasQuoted;
    }
}

// @blizzard SStrHash (SSTR.CPP)
uint32_t __stdcall SStrHash(char * pszText, uint8_t bCaseSensitive, uint32_t nSeed) {
    // Static local variables (originally global data)
    static uint32_t gnHashLowTable[16] = {
    0x486e26ee,
    0xdcaa16b3,
    0xe1918eef,
    0x202dafdb,
    0x341c7dc7,
    0x1c365303,
    0x40ef2d37,
    0x65fd5e49,
    0xd6057177,
    0x904ece93,
    0x1c38024f,
    0x98fd323b,
    0xe3061ae7,
    0xa39b0fa1,
    0x9797f25f,
    0xe4444563
}; D2_STATIC_GUARD(gnHashLowTable, "Storm::Source::SSTR::SStrHash::gnHashLowTable");

    D2_CHECKS_BEGIN;
    D2_CHECK(pszText);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (!nSeed) {
      nSeed = 0x7fed7fed;
    }

    int nAccum = -0x11111112;
    if (bCaseSensitive & 1) {
      for (uint32_t nChar = (uint8_t)*pszText; nChar; nChar = (uint8_t)*pszText) {
        pszText++;
        nSeed = nSeed + nAccum ^ gnHashLowTable[nChar >> 4] - gnHashLowTable[nChar & 0xf];
        nAccum = nAccum * 0x21 + nChar + 3 + nSeed;
      }
    } else {
      for (uint32_t nChar = (uint8_t)*pszText; nChar; nChar = (uint8_t)*pszText) {
        pszText++;
        if (nChar >= 'a' && nChar <= 'z') {
          nChar -= 0x20;
        }
        if (nChar == '/') {
          nChar = '\\';
        }

        nSeed = nSeed + nAccum ^ gnHashLowTable[nChar >> 4] - gnHashLowTable[nChar & 0xf];
        nAccum = nAccum * 0x21 + nChar + 3 + nSeed;
      }
    }
    if (nSeed) {
      return nSeed;
    }

    nSeed = 1;
    return nSeed;
}

// Bob Jenkins hash over a byte buffer.
// Name from the PowerPC 1.13c Storm traceback table (bjhash @10047b40).
uint32_t __fastcall SSTR_bjhash(uint8_t * pData, uint32_t nLength, uint32_t nInitVal) {
    uint32_t nA, nB, nC, nLen;
    nLen = nLength;
    nA = nB = 0x9e3779b9;
    nC = nInitVal;
    while (nLen >= 12) {
      nA += (pData[0] + ((uint32_t)pData[1] << 8) + ((uint32_t)pData[2] << 16) + ((uint32_t)pData[3] << 24));
      nB += (pData[4] + ((uint32_t)pData[5] << 8) + ((uint32_t)pData[6] << 16) + ((uint32_t)pData[7] << 24));
      nC += (pData[8] + ((uint32_t)pData[9] << 8) + ((uint32_t)pData[10] << 16) + ((uint32_t)pData[11] << 24));
      nA -= nB; nA -= nC; nA ^= (nC >> 13);
      nB -= nC; nB -= nA; nB ^= (nA << 8);
      nC -= nA; nC -= nB; nC ^= (nB >> 13);
      nA -= nB; nA -= nC; nA ^= (nC >> 12);
      nB -= nC; nB -= nA; nB ^= (nA << 16);
      nC -= nA; nC -= nB; nC ^= (nB >> 5);
      nA -= nB; nA -= nC; nA ^= (nC >> 3);
      nB -= nC; nB -= nA; nB ^= (nA << 10);
      nC -= nA; nC -= nB; nC ^= (nB >> 15);
      pData += 12;
      nLen -= 12;
    }

    nC += nLength;
    switch (nLen) {
      case 11: nC += ((uint32_t)pData[10] << 24);
      case 10: nC += ((uint32_t)pData[9] << 16);
      case 9: nC += ((uint32_t)pData[8] << 8);
      case 8: nB += ((uint32_t)pData[7] << 24);
      case 7: nB += ((uint32_t)pData[6] << 16);
      case 6: nB += ((uint32_t)pData[5] << 8);
      case 5: nB += pData[4];
      case 4: nA += ((uint32_t)pData[3] << 24);
      case 3: nA += ((uint32_t)pData[2] << 16);
      case 2: nA += ((uint32_t)pData[1] << 8);
      case 1: nA += pData[0];
    }

    {
      nA -= nB; nA -= nC; nA ^= (nC >> 13);
      nB -= nC; nB -= nA; nB ^= (nA << 8);
      nC -= nA; nC -= nB; nC ^= (nB >> 13);
      nA -= nB; nA -= nC; nA ^= (nC >> 12);
      nB -= nC; nB -= nA; nB ^= (nA << 16);
      nC -= nA; nC -= nB; nC ^= (nB >> 5);
      nA -= nB; nA -= nC; nA ^= (nC >> 3);
      nB -= nC; nB -= nA; nB ^= (nA << 10);
      nC -= nA; nC -= nB; nC ^= (nB >> 15);
    }
    return nC;
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrHashHT(const char *)
// @oracle-basis One parameter, and the only one-argument hash in the module (SStrHash takes three, SStrHash64 four).
// It normalises into a 1024-byte scratch buffer first: lower-case to upper-case, and '/' to '\\'. That
// normalisation is hash-table key folding for MPQ-style lookups, which is what the HT suffix denotes.
// Then it defers to the module's Jenkins hash with seed 0.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_HashStringCaseInsensitive
int __stdcall SStrHashHT(uint8_t * pszText) {
    uint8_t szUpper[1024];
    uint8_t* pWrite = szUpper;
    uint32_t nLen;
    uint32_t nChar;
    for (nLen = 0; (nChar = *pszText++) != 0 && nLen < 0x3ff; nLen++) {
      if (nChar >= 'a' && nChar <= 'z') {
        nChar -= 0x20;
      } else if (nChar == '/') {
        nChar = '\\';
      }

      *pWrite++ = (uint8_t)nChar;
    }

    *pWrite = 0;
    return SSTR_bjhash(szUpper, nLen, 0);
}

// @renamed-from thunk___strupr (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC export vector SStrUpper__FPc -> 10047a10 is a 28-byte thunk whose only bl is ._strupr: no NULL guard, no SErrSetLastError, none of SSTR's house style. 1.14d 004141e0 is the same 19-byte bare thunk to __strupr. The shape that made passes 2 and 3 withhold is the shape the real export has.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SStrUpper(char * szText) {
    _strupr(szText);
}

// @renamed-from thunk___strlwr (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC export vector SStrLower__FPc -> 100479c0 is a 28-byte thunk whose only bl is ._strlwr. 1.14d 00414200 is the same 19-byte bare thunk to __strlwr.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SStrLower(char * szText) {
    _strlwr(szText);
}

void __stdcall SSTR_InitializeFloatDigits() {
    for (int nExp = 0; nExp < 20; nExp++) {
      for (int nDigit = 0; nDigit < 10; nDigit++) {
        gdPow10Table[nExp * 10 + nDigit] = pow(10.0, -(nExp + 1)) * nDigit;
      }
    }
}

// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrDup(const char *)
// @oracle-basis One parameter. NULL guard, SStrLen, SMemAlloc(len+1, ".\\SOURCE\\SSTR.CPP", 0x1f2, 0), memcpy, return
// the new buffer. The allocation site's own __FILE__ literal is what proves this module is SSTR.CPP.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_Strdup
char * __stdcall SStrDup(char * szText) {
    D2_CHECKS_BEGIN;
    D2_CHECK(szText);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), nullptr);
    uint32_t nSize = SStrLen(szText) + 1;
    char* pCopy = (char*)SMem::SMemAlloc(nSize, ".\\SOURCE\\SSTR.CPP", 0x1f2, 0);
    SMem::SMemCopy(pCopy, szText, nSize);
    return pCopy;
}

void __stdcall SStrInitialize() {
    SSTR_InitializeFloatDigits();
    gbSStrConversionTablesInitialized = 1;
}

// 1.14d mac: 0001d9b5
int __stdcall SUniConvertUTF16to8(uint8_t * pbUTF8, int nOutMaxChars, uint16_t * pszUTF16Out, int nInBytes, int * pnCharsWritten, int * pnBytesRead) {
    uint16_t* pSrcStart = pszUTF16Out;
    uint8_t* pDestStart = pbUTF8;
    uint16_t* pSrcEnd = nInBytes == 0x7fffffff ? (uint16_t*)-1 : pszUTF16Out + nInBytes;
    int iResult = 0;
    uint8_t* pDestEnd = pbUTF8 + nOutMaxChars;

    for (;;) {
      if (pszUTF16Out >= pSrcEnd) {
        iResult = -1;
        break;
      }

      uint32_t uCodepoint = *pszUTF16Out;
      int nUnits = 1;
      if (uCodepoint - 0xd800 <= 0x3ff) {
        if (pszUTF16Out + 1 >= pSrcEnd) {
          iResult = -1;
          break;
        }

        uint32_t uLowSurrogate = pszUTF16Out[1];
        if (uLowSurrogate - 0xdc00 <= 0x3ff) {
          uCodepoint = ((uCodepoint - 0xd800) << 10) + (uLowSurrogate - 0xdc00) + 0x10000;
          nUnits = 2;
        }
      }

      int nBytes;
      if (uCodepoint < 0x80) {
        nBytes = 1;
        if (!uCodepoint) {
          if (pbUTF8 >= pDestEnd) {
            iResult = nBytes;
            break;
          }

          *pbUTF8 = (uint8_t)uCodepoint;
          pbUTF8 += nBytes;
          break;
        }
      } else if (uCodepoint < 0x800) {
        nBytes = 2;
      } else if (uCodepoint < 0x10000) {
        nBytes = 3;
      } else if (uCodepoint < 0x200000) {
        nBytes = 4;
      } else if (uCodepoint < 0x4000000) {
        nBytes = 5;
      } else if (uCodepoint <= 0x7fffffff) {
        nBytes = 6;
      } else {
        uCodepoint = 0xfffd;
        nBytes = 2;
      }

      if (pbUTF8 + nBytes > pDestEnd) {
        iResult = nBytes;
        break;
      }

      pbUTF8 += nBytes;
      switch (nBytes) {
        case 6:
          *--pbUTF8 = (uint8_t)((uCodepoint & 0x3f) | 0x80);
          uCodepoint >>= 6;
        case 5:
          *--pbUTF8 = (uint8_t)((uCodepoint & 0x3f) | 0x80);
          uCodepoint >>= 6;
        case 4:
          *--pbUTF8 = (uint8_t)((uCodepoint & 0x3f) | 0x80);
          uCodepoint >>= 6;
        case 3:
          *--pbUTF8 = (uint8_t)((uCodepoint & 0x3f) | 0x80);
          uCodepoint >>= 6;
        case 2:
          *--pbUTF8 = (uint8_t)((uCodepoint & 0x3f) | 0x80);
          uCodepoint >>= 6;
        case 1:
          *--pbUTF8 = (uint8_t)(gaUTF8LeadByteMarks[nBytes] | uCodepoint);
      }

      pszUTF16Out += nUnits;
      pbUTF8 += nBytes;
    }

    if (pnBytesRead) {
      *pnBytesRead = (int)(pszUTF16Out - pSrcStart);
    }
    if (pnCharsWritten) {
      *pnCharsWritten = (int)(pbUTF8 - pDestStart);
    }

    return iResult;
}

// The source length and consumption count UTF-8 bytes. Output capacity and written length count WCHAR units. Success writes and counts the terminating NUL and leaves the source cursor at it. Returns zero after writing NUL, one when the output lacks room, or a negative value for an input failure.
int __stdcall UTF8_ToUTF16(WCHAR * pszUTF16Out, int nOutMaxCodeUnits, uint8_t * pbUTF8In, int nInBytes, int * pnCodeUnitsWritten, int * pnBytesRead) {
    uint8_t* pInStart = pbUTF8In;
    WCHAR* pOutStart = pszUTF16Out;
    uint8_t* pInEnd = (nInBytes == 0x7fffffff) ? (uint8_t*)-1 : (pbUTF8In + nInBytes);
    WCHAR* pOutEnd = pszUTF16Out + nOutMaxCodeUnits;
    int nResult = 0;

    while (pbUTF8In < pInEnd) {
      uint32_t nExtra = gaUTF8ByteCountTable[*pbUTF8In];
      if (pbUTF8In + nExtra >= pInEnd) {
        nResult = -1 - nExtra;
        goto report_counts;
      }

      uint32_t nRead = 0;
      uint32_t ch = 0;
      switch (nExtra) {
        case 5: ch += pbUTF8In[nRead++]; ch <<= 6;
        case 4: ch += pbUTF8In[nRead++]; ch <<= 6;
        case 3: ch += pbUTF8In[nRead++]; ch <<= 6;
        case 2: ch += pbUTF8In[nRead++]; ch <<= 6;
        case 1: ch += pbUTF8In[nRead++]; ch <<= 6;
        case 0: ch += pbUTF8In[nRead++];
      }

      ch -= gdwUTF8ConversionTab[nExtra];
      if (pszUTF16Out >= pOutEnd) {
        nResult = 1;
        goto report_counts;
      }

      if (ch <= 0xffff) {
        *pszUTF16Out++ = (WCHAR)ch;
        if (!ch) {
          goto report_counts;
        }
      } else if (ch > 0x10ffff) {
        *pszUTF16Out++ = 0xfffd;
      } else {
        if (pszUTF16Out + 1 >= pOutEnd) {
          nResult = 1;
          goto report_counts;
        }
        ch -= 0x10000;
        *pszUTF16Out++ = (WCHAR)((ch >> 10) + 0xd800);
        *pszUTF16Out++ = (WCHAR)((ch & 0x3ff) + 0xdc00);
      }

      pbUTF8In += nRead;
    }

    nResult = -1;

report_counts:
    if (pnBytesRead) {
      *pnBytesRead = (int)(pbUTF8In - pInStart);
    }
    if (pnCodeUnitsWritten) {
      *pnCodeUnitsWritten = (int)(pszUTF16Out - pOutStart);
    }

    return nResult;
}

uint32_t __stdcall UTF8_DecodeNextChar(uint8_t * pbText, int * pnBytesRead) {
    if (pnBytesRead) {
      *pnBytesRead = 0;
    }
    if (!pbText) {
      return -1;
    }

    uint32_t dwCodepoint = *pbText++;
    if (!dwCodepoint) {
      return -1;
    }
    if (pnBytesRead) {
      (*pnBytesRead)++;
    }

    int nContinuationBytes;
    if ((dwCodepoint & 0xfe) == 0xfc) {
      dwCodepoint &= 1;
      nContinuationBytes = 5;
    } else if ((dwCodepoint & 0xfc) == 0xf8) {
      dwCodepoint &= 3;
      nContinuationBytes = 4;
    } else if ((dwCodepoint & 0xf8) == 0xf0) {
      dwCodepoint &= 7;
      nContinuationBytes = 3;
    } else if ((dwCodepoint & 0xf0) == 0xe0) {
      dwCodepoint &= 0xf;
      nContinuationBytes = 2;
    } else if ((dwCodepoint & 0xe0) == 0xc0) {
      dwCodepoint &= 0x1f;
      nContinuationBytes = 1;
    } else {
      if (!(dwCodepoint & 0x80)) {
        return dwCodepoint;
      }

      return 0x80000000;
    }

    for (int i = 0; i < nContinuationBytes; i++) {
      uint8_t bByte = *pbText++;
      if (!bByte) {
        return -1;
      }
      if (pnBytesRead) {
        (*pnBytesRead)++;
      }
      if ((bByte & 0xc0) != 0x80) {
        return 0x80000000;
      }

      dwCodepoint = dwCodepoint << 6 | bByte & 0x3f;
    }

    return dwCodepoint;
}

// 1.14d mac: 0001de00
static int __fastcall TRANSTBL_SingleByteToUnicode(uint8_t * pbSrc, int nCount, uint16_t * pDest, uint16_t * pXlatTbl) {
    if (!nCount) {
      return 0;
    }

    uint8_t byCur = *pbSrc;
    uint16_t* puVar1 = pDest;
    while (byCur) {
      if (!nCount) {
        return (int)(puVar1 - pDest);
      }

      pbSrc++;
      *puVar1 = pXlatTbl[byCur];
      puVar1++;
      nCount--;
      byCur = *pbSrc;
    }

    if (nCount) {
      *puVar1 = 0;
      puVar1++;
    }

    return (int)(puVar1 - pDest);
}

// 1.14d mac: 0001ddd4
int __stdcall TRANSTBL_Latin1ToUnicode(uint16_t * dest, uint8_t * src, int count) {
    int nCharsWritten = TRANSTBL_SingleByteToUnicode(src, count, dest, gszUnicodeLatin1_1);
    return nCharsWritten;
}

} // namespace Storm::Source::SSTR