#include "Source/Storm/Source/SReg.h"
#include "Source/Storm/Source/SErr.h"
#include "Source/Storm/Source/SSTR.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/Storm/Source/SIni.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


namespace Storm::Source::SReg {

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SRegGetBaseKey"
// @wasnamed SSTR_GetRegistryBasePath
// @basis behaviour-confirmed. (flags, buf, size); writes "Software\\Battle.net\\" when flag bit 1 set, else "Software\\Blizzard Entertainment\\". Every other SReg entry point calls it to build the key path.
// @namespace-fix moved from Storm::Source::SSTR to Storm::Source::SReg. SReg is a separate
// Storm module with its own nine exported symbols; nothing in this family belongs to the string module.
// The SReg block occupies 00414930-0041513f, contiguous, between SStr and SFile.
BOOL __stdcall SRegGetBaseKey(uint8_t byFlags, char * szText, int32_t nBufSize) {
    D2_CHECKS_BEGIN;
    D2_CHECK(szText);
    D2_CHECKS_ASSUME_(szText);
    D2_CHECK(nBufSize);
    D2_CHECKS_ASSUME_(nBufSize);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (byFlags & 2) {
      SSTR::SStrCopy(szText, "Software\\Battle.net\\", nBufSize);
    } else {
      SSTR::SStrCopy(szText, "Software\\Blizzard Entertainment\\", nBufSize);
    }

    return 1;
}

// The registry is gone. What SReg stored there is kept in the settings ini (SIni::File),
// one section per old key path, one key per old value:
//     [Diablo II]            was  ...\Blizzard Entertainment\Diablo II
//     [Battle.net\Configuration]   was  ...\Battle.net\Configuration  (flag 2: the Battle.net base)
// HKCU and HKLM are one store now, so the flags that pick between them do nothing. A string is
// stored as text and a number in decimal (the loaders read either); binary data as "hex:" and
// the bytes in hex.
namespace {

void SectionName(uint32_t dwFlags, char * pszSubKey, char * szSection, size_t cbSection) {
    szSection[0] = '\0';
    if (!(dwFlags & 0x10) && (dwFlags & 2)) {
      SSTR::SStrCopy(szSection, "Battle.net\\", (int32_t)cbSection);
    }
    SSTR::SStrPack(szSection, pszSubKey, (int32_t)cbSection);
}


}  // namespace

// @wasnamed SSTR_RegistryDeleteValue
// Worker for SRegDeleteValue: deletes one stored value.
BOOL __fastcall SREG_InternalDeleteEntry(DWORD byFlags, char * pszSubKey, LPCSTR szValueName) {
    char szSection[MAX_PATH];
    SectionName(byFlags, pszSubKey, szSection, sizeof(szSection));
    if (!SIni::Remove(szSection, szValueName)) {
      SetLastError(2);  // ERROR_FILE_NOT_FOUND
      return FALSE;
    }
    return TRUE;
}

// @wasnamed SSTR_RegistryReadValue
// @blizzard InternalLoadEntry (SREG.CPP)
// Worker shared by SRegLoadValue, SRegLoadString and SRegLoadData. Reports the value as REG_SZ
// (1) text, or REG_BINARY (3) when it was saved as hex. With pbData null it only reports the size.
static BOOL __stdcall SREG_InternalLoadEntry(char * pszSubKey, LPCSTR szValueName, uint8_t byFlags, LPDWORD pdwType, LPBYTE pbData, DWORD dwBufSize, LPDWORD pdwDataLen) {
    char szSection[MAX_PATH];
    *pdwDataLen = 0;
    SectionName(byFlags, pszSubKey, szSection, sizeof(szSection));
    char * pRaw = SIni::GetAlloc(szSection, szValueName);
    if (!pRaw) {
      SetLastError(2);  // ERROR_FILE_NOT_FOUND
      return 0;
    }

    BOOL bOk = 1;
    if (SIni::IsBlobText(pRaw)) {
      const size_t nBytes = SIni::DecodeBlob(pRaw, nullptr, 0);
      *pdwType = 3;
      *pdwDataLen = (DWORD)nBytes;
      if (pbData) {
        if (nBytes > dwBufSize) {
          SetLastError(234);  // ERROR_MORE_DATA
          bOk = 0;
        } else {
          SIni::DecodeBlob(pRaw, pbData, dwBufSize);
        }
      }
    } else {
      const size_t nBytes = strlen(pRaw) + 1;
      *pdwType = 1;
      *pdwDataLen = (DWORD)nBytes;
      if (pbData) {
        if (nBytes > dwBufSize) {
          SetLastError(234);  // ERROR_MORE_DATA
          bOk = 0;
        } else {
          memcpy(pbData, pRaw, nBytes);
        }
      }
    }
    free(pRaw);
    return bOk;
}

// @wasnamed SSTR_RegistryWriteValue
// @blizzard InternalSaveEntry (SREG.CPP)
// Worker shared by SRegSaveValue, SRegSaveString and SRegSaveData: dwType 1 is text, 4 a number,
// anything else (binary, multi-string) is kept as hex.
static int __stdcall SREG_InternalSaveEntry(char * pszSubKey, LPCSTR szValueName, uint32_t dwType, uint8_t * pbData, uint32_t dwDataLen, uint32_t dwFlags) {
    char szSection[MAX_PATH];
    SectionName(dwFlags, pszSubKey, szSection, sizeof(szSection));

    if (dwType == 4 && dwDataLen >= 4) {
      uint32_t nValue;
      memcpy(&nValue, pbData, sizeof(nValue));
      char szNumber[16];
      sprintf(szNumber, "%u", nValue);
      return SIni::SetString(szSection, szValueName, szNumber) ? 1 : 0;
    }
    if (dwType == 1) {
      return SIni::SetString(szSection, szValueName, (const char *)pbData) ? 1 : 0;
    }
    if (!SIni::SetBlob(szSection, szValueName, pbData, dwDataLen)) {
      SetLastError(8);  // ERROR_NOT_ENOUGH_MEMORY, or the file is not writable
      return 0;
    }
    return 1;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SRegDeleteValue"
// @wasnamed SSTR_RegistryDeleteKey
// @basis behaviour-confirmed. Public 3-arg entry (keyname, valuename, flags): validates args, SetLastError(0x57), then calls the internal worker at 00414990 which does RegDeleteValueA on HKCU and/or HKLM. It deletes a VALUE, not a key. SRegDeleteKey is in the real API but is not linked into 1.14d: no RegDeleteKeyA call site exists.
// @namespace-fix moved from Storm::Source::SSTR to Storm::Source::SReg. SReg is a separate
// Storm module with its own nine exported symbols; nothing in this family belongs to the string module.
// The SReg block occupies 00414930-0041513f, contiguous, between SStr and SFile.
BOOL __stdcall SRegDeleteValue(char * pszSubKey, LPCSTR szValueName, DWORD byFlags) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pszSubKey);
    D2_CHECKS_ASSUME_(pszSubKey);
    D2_CHECK(*pszSubKey != '\0');
    D2_CHECKS_ASSUME_(*pszSubKey != '\0');
    D2_CHECK(szValueName);
    D2_CHECKS_ASSUME_(szValueName);
    D2_CHECK(*szValueName != '\0');
    D2_CHECKS_ASSUME_(*szValueName != '\0');
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    int nResult = SREG_InternalDeleteEntry(byFlags, pszSubKey, szValueName);
    return nResult;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SRegLoadData"
// @wasnamed SSTR_RegistryReadValueEx
// @basis behaviour-confirmed. 6 params (keyname, valuename, flags, void *buffer, DWORD datalen, DWORD *bytesread) - the only 6-param shape in the SReg family, and the only one that passes a raw byte buffer plus an out-length straight through to the RegQueryValueExA worker at 00414b00 with no type interpretation. SRegLoadValue and SRegLoadString both interpret the REG type; this does not.
// @namespace-fix moved from Storm::Source::SSTR to Storm::Source::SReg. SReg is a separate
// Storm module with its own nine exported symbols; nothing in this family belongs to the string module.
// The SReg block occupies 00414930-0041513f, contiguous, between SStr and SFile.
int32_t __stdcall SRegLoadData(char * pszSubKey, char * szValueName, int32_t nFlags, LPBYTE pbData, DWORD dwBufSize, LPDWORD pdwDataLen) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pszSubKey);
    D2_CHECKS_ASSUME_(pszSubKey);
    D2_CHECK(*pszSubKey != '\0');
    D2_CHECKS_ASSUME_(*pszSubKey != '\0');
    D2_CHECK(szValueName);
    D2_CHECKS_ASSUME_(szValueName);
    D2_CHECK(*szValueName != '\0');
    D2_CHECKS_ASSUME_(*szValueName != '\0');
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    LPDWORD pdwDataLenActual = pdwDataLen;
    if (!pdwDataLen) {
      pdwDataLenActual = (LPDWORD)&pszSubKey;
    }

    BOOL nResult = SREG_InternalLoadEntry(pszSubKey, szValueName, (uint8_t)nFlags, (LPDWORD)&szValueName, pbData, dwBufSize, pdwDataLenActual);
    return nResult;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SRegLoadString"
// @wasnamed REGISTRY_ReadStringKeyToAndSeveItToPointer
// @basis behaviour-confirmed. 5 params (keyname, valuename, flags, char *buffer, DWORD buffersize). After the worker read it branches on the returned REG type: type 1 (REG_SZ) NUL-terminates at min(len, size-1); type 4 (REG_DWORD) wsprintfA's the integer into the caller's char buffer. Producing a string from either stored type is the defining behaviour of SRegLoadString.
// @namespace-fix moved from Storm::Source::SSTR to Storm::Source::SReg. SReg is a separate
// Storm module with its own nine exported symbols; nothing in this family belongs to the string module.
// The SReg block occupies 00414930-0041513f, contiguous, between SStr and SFile.
BOOL __stdcall SRegLoadString(char * szSubKey, char * szValueName, int32_t nFlags, LPSTR szOutBuf, DWORD dwOutBufSize) {
    DWORD dwType;
    DWORD dwDataLen;
    D2_CHECKS_BEGIN;
    D2_CHECK(szSubKey);
    D2_CHECKS_ASSUME_(szSubKey);
    D2_CHECK(*szSubKey != '\0');
    D2_CHECKS_ASSUME_(*szSubKey != '\0');
    D2_CHECK(szValueName);
    D2_CHECKS_ASSUME_(szValueName);
    D2_CHECK(*szValueName != '\0');
    D2_CHECKS_ASSUME_(*szValueName != '\0');
    D2_CHECK(szOutBuf);
    D2_CHECKS_ASSUME_(szOutBuf);
    D2_CHECK(dwOutBufSize);
    D2_CHECKS_ASSUME_(dwOutBufSize);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (!SREG_InternalLoadEntry(szSubKey, szValueName, (uint8_t)nFlags, &dwType, (LPBYTE)szOutBuf, dwOutBufSize, &dwDataLen)) {
      return 0;
    }

    switch (dwType) {
      case 4: // REG_DWORD
        {
          DWORD dwValue = *(LPDWORD)szOutBuf;
          wsprintfA(szOutBuf, "%u", dwValue);
        }
        break;

      case 1: // REG_SZ
        szOutBuf[dwOutBufSize - 1 < dwDataLen ? dwOutBufSize - 1 : dwDataLen] = '\0';
        break;
    }

    return 1;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SRegLoadValue". Also one of the SReg names the PPC Diablo_II binary imports by name.
// @wasnamed REGISTRY_ReadIntKeyToAndSaveItToPointer
// @basis behaviour-confirmed. 4 params (keyname, valuename, flags, int *value). Reads into a local 0x100 buffer, then branches on REG type: type 1 (REG_SZ) strtoul into *value; type 4 (REG_DWORD) stores the dword. Producing an integer from either stored type is the defining behaviour of SRegLoadValue.
// @namespace-fix moved from Storm::Source::SSTR to Storm::Source::SReg. SReg is a separate
// Storm module with its own nine exported symbols; nothing in this family belongs to the string module.
// The SReg block occupies 00414930-0041513f, contiguous, between SStr and SFile.
BOOL __stdcall SRegLoadValue(char * pTree, char * pKey, uint8_t byFlags, int32_t * pnOut) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pTree);
    D2_CHECKS_ASSUME_(pTree);
    D2_CHECK(*pTree != '\0');
    D2_CHECKS_ASSUME_(*pTree != '\0');
    D2_CHECK(pKey);
    D2_CHECKS_ASSUME_(pKey);
    D2_CHECK(*pKey != '\0');
    D2_CHECKS_ASSUME_(*pKey != '\0');
    D2_CHECK(pnOut);
    D2_CHECKS_ASSUME_(pnOut);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    DWORD dwType;
    char szBuffer[256];
    DWORD dwDataLen;
    szBuffer[0] = '\0';
    if (!SREG_InternalLoadEntry(pTree, pKey, byFlags, &dwType, (LPBYTE)szBuffer, 0x100, &dwDataLen)) {
      return 0;
    }

    switch (dwType) {
      case 4: // REG_DWORD
        *pnOut = *(int32_t*)szBuffer;
        break;

      case 1: // REG_SZ
        *pnOut = strtoul(szBuffer, nullptr, 0);
        break;
    }

    return 1;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SRegSaveData"
// @wasnamed RegStoringKeysConfiguration
// @basis behaviour-confirmed. 5 params (keyname, valuename, flags, void *data, DWORD datalen); passes the caller's raw buffer and length through to the RegSetValueExA worker at 00414c70, deriving the REG type from the flags word ((flags & 0x80 | 0x60) >> 5) rather than fixing it. The two fixed-type siblings are SRegSaveString (REG_SZ) and SRegSaveValue (REG_DWORD).
// @namespace-fix moved from Storm::Source::SSTR to Storm::Source::SReg. SReg is a separate
// Storm module with its own nine exported symbols; nothing in this family belongs to the string module.
// The SReg block occupies 00414930-0041513f, contiguous, between SStr and SFile.
BOOL __stdcall SRegSaveData(char * pszSubKey, LPCSTR szValueName, uint32_t nFlags, BYTE * pbData, DWORD dwDataLen) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pszSubKey);
    D2_CHECKS_ASSUME_(pszSubKey);
    D2_CHECK(*pszSubKey != '\0');
    D2_CHECKS_ASSUME_(*pszSubKey != '\0');
    D2_CHECK(szValueName);
    D2_CHECKS_ASSUME_(szValueName);
    D2_CHECK(*szValueName != '\0');
    D2_CHECKS_ASSUME_(*szValueName != '\0');
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (!pbData) {
      pbData = (uint8_t*)"";
    }

    int nResult = SREG_InternalSaveEntry(pszSubKey, szValueName, (nFlags & 0x80 | 0x60) >> 5, pbData, dwDataLen, nFlags);
    return nResult;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SRegSaveString"
// @wasnamed REGISTRY_SaveStringKey
// @basis behaviour-confirmed. 4 params (keyname, valuename, flags, const char *string); calls the RegSetValueExA worker at 00414c70 with a hardcoded REG type 1 (REG_SZ) and a length of strlen(string)+1.
// @namespace-fix moved from Storm::Source::SSTR to Storm::Source::SReg. SReg is a separate
// Storm module with its own nine exported symbols; nothing in this family belongs to the string module.
// The SReg block occupies 00414930-0041513f, contiguous, between SStr and SFile.
BOOL __stdcall SRegSaveString(char * pszSubKey, LPCSTR szValueName, int32_t nFlags, char * pszValue) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pszSubKey);
    D2_CHECKS_ASSUME_(pszSubKey);
    D2_CHECK(*pszSubKey != '\0');
    D2_CHECKS_ASSUME_(*pszSubKey != '\0');
    D2_CHECK(szValueName);
    D2_CHECKS_ASSUME_(szValueName);
    D2_CHECK(*szValueName != '\0');
    D2_CHECKS_ASSUME_(*szValueName != '\0');
    D2_CHECK(pszValue);
    D2_CHECKS_ASSUME_(pszValue);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    return SREG_InternalSaveEntry(pszSubKey, szValueName, 1, (uint8_t*)pszValue, SSTR::SStrLen(pszValue) + 1, nFlags);
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SRegSaveValue"
// @wasnamed REGISTRY_SaveIntKey
// @basis behaviour-confirmed. 4 params (keyname, valuename, flags, DWORD value); calls the RegSetValueExA worker at 00414c70 with a hardcoded REG type 4 (REG_DWORD) and a length of 4, taking the address of its own by-value argument.
// @namespace-fix moved from Storm::Source::SSTR to Storm::Source::SReg. SReg is a separate
// Storm module with its own nine exported symbols; nothing in this family belongs to the string module.
// The SReg block occupies 00414930-0041513f, contiguous, between SStr and SFile.
BOOL __stdcall SRegSaveValue(char * szRegistry, LPCSTR szRegistryKey, int32_t nFlags, int32_t nValue) {
    D2_CHECKS_BEGIN;
    D2_CHECK(szRegistry);
    D2_CHECKS_ASSUME_(szRegistry);
    D2_CHECK(*szRegistry != '\0');
    D2_CHECKS_ASSUME_(*szRegistry != '\0');
    D2_CHECK(szRegistryKey);
    D2_CHECKS_ASSUME_(szRegistryKey);
    D2_CHECK(*szRegistryKey != '\0');
    D2_CHECKS_ASSUME_(*szRegistryKey != '\0');
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    int nResult = SREG_InternalSaveEntry(szRegistry, szRegistryKey, 4, (uint8_t*)&nValue, 4, nFlags);
    return nResult;
}

} // namespace Storm::Source::SReg