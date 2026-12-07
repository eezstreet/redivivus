// See SIni.h.

#include "Source/Storm/Source/SIni.h"

#include "Redivivus/Config/d2_settings_path.h"
#include "Source/D2Headers/d2_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace Storm::Source::SIni {

namespace {

const char kHexPrefix[] = "hex:";
const size_t kHexPrefixLen = sizeof(kHexPrefix) - 1;
// Never a value anyone stores: tells "missing" from "empty".
const char kMissing[] = "\x01<missing>\x01";

const char* FileOrDefault(const char* szFile) {
    return szFile ? szFile : D2Settings_FilePath();
}

int HexNibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

}  // namespace

const char* File() {
    return D2Settings_FilePath();
}

char* GetAlloc(const char* szSection, const char* szKey, const char* szFile) {
    const char* szPath = FileOrDefault(szFile);
    size_t cb = 512;
    for (;;) {
        char* pBuf = (char*)malloc(cb);
        if (!pBuf) {
            return nullptr;
        }
        const DWORD nLen = GetPrivateProfileStringA(szSection, szKey, kMissing, pBuf, (DWORD)cb, szPath);
        if (nLen + 1 < cb) {
            if (!strcmp(pBuf, kMissing)) {
                free(pBuf);
                return nullptr;
            }
            return pBuf;
        }
        free(pBuf);
        if (cb >= 0x100000) {
            return nullptr;
        }
        cb *= 4;
    }
}

bool Has(const char* szSection, const char* szKey, const char* szFile) {
    char* p = GetAlloc(szSection, szKey, szFile);
    const bool bHas = p != nullptr;
    free(p);
    return bHas;
}

bool GetString(const char* szSection, const char* szKey, const char* szDefault, char* szOut, size_t cbOut,
               const char* szFile) {
    if (!szOut || cbOut == 0) {
        return false;
    }
    char* p = GetAlloc(szSection, szKey, szFile);
    const bool bFits = p && strlen(p) < cbOut;
    strncpy(szOut, bFits ? p : (szDefault ? szDefault : ""), cbOut - 1);
    szOut[cbOut - 1] = '\0';
    free(p);
    return bFits;
}

int32_t GetInt(const char* szSection, const char* szKey, int32_t nDefault, const char* szFile) {
    char* p = GetAlloc(szSection, szKey, szFile);
    if (!p) {
        return nDefault;
    }
    char* pEnd = nullptr;
    const long nValue = strtol(p, &pEnd, 0);
    const bool bNumber = pEnd != p;
    free(p);
    return bNumber ? (int32_t)nValue : nDefault;
}

bool GetBool(const char* szSection, const char* szKey, bool bDefault, const char* szFile) {
    return GetInt(szSection, szKey, bDefault ? 1 : 0, szFile) != 0;
}

bool SetString(const char* szSection, const char* szKey, const char* szValue, const char* szFile) {
    return WritePrivateProfileStringA(szSection, szKey, szValue ? szValue : "", FileOrDefault(szFile)) != 0;
}

bool SetInt(const char* szSection, const char* szKey, int32_t nValue, const char* szFile) {
    char szNumber[16];
    snprintf(szNumber, sizeof(szNumber), "%d", nValue);
    return SetString(szSection, szKey, szNumber, szFile);
}

bool SetBool(const char* szSection, const char* szKey, bool bValue, const char* szFile) {
    return SetInt(szSection, szKey, bValue ? 1 : 0, szFile);
}

bool Remove(const char* szSection, const char* szKey, const char* szFile) {
    if (!Has(szSection, szKey, szFile)) {
        return false;
    }
    return WritePrivateProfileStringA(szSection, szKey, nullptr, FileOrDefault(szFile)) != 0;
}

bool SetBlob(const char* szSection, const char* szKey, const void* pData, size_t cbData, const char* szFile) {
    char* pText = (char*)malloc(kHexPrefixLen + cbData * 2 + 1);
    if (!pText) {
        return false;
    }
    memcpy(pText, kHexPrefix, kHexPrefixLen);
    char* pDst = pText + kHexPrefixLen;
    static const char kDigits[] = "0123456789abcdef";
    for (size_t i = 0; i < cbData; i++) {
        const uint8_t b = ((const uint8_t*)pData)[i];
        *pDst++ = kDigits[b >> 4];
        *pDst++ = kDigits[b & 15];
    }
    *pDst = '\0';
    const bool bOk = SetString(szSection, szKey, pText, szFile);
    free(pText);
    return bOk;
}

bool IsBlobText(const char* szText) {
    return szText && !strncmp(szText, kHexPrefix, kHexPrefixLen);
}

size_t DecodeBlob(const char* szText, void* pOut, size_t cbOut) {
    if (!IsBlobText(szText)) {
        return 0;
    }
    const char* pHex = szText + kHexPrefixLen;
    const size_t nBytes = strlen(pHex) / 2;
    for (size_t i = 0; pOut && i < nBytes && i < cbOut; i++) {
        const int nHi = HexNibble(pHex[i * 2]);
        const int nLo = HexNibble(pHex[i * 2 + 1]);
        ((uint8_t*)pOut)[i] = (uint8_t)(((nHi < 0 ? 0 : nHi) << 4) | (nLo < 0 ? 0 : nLo));
    }
    return nBytes;
}

}  // namespace Storm::Source::SIni
