#include "MpqReader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
#include "zlib.h"
#include "blast.h"
}

#define MPQ_ID 0x1A51504D
#define MPQ_FILE_IMPLODE 0x00000100
#define MPQ_FILE_COMPRESS 0x00000200
#define MPQ_FILE_ENCRYPTED 0x00010000
#define MPQ_FILE_FIX_KEY 0x00020000
#define MPQ_FILE_PATCH 0x00100000
#define MPQ_FILE_SINGLE_UNIT 0x01000000
#define MPQ_FILE_DELETE 0x02000000
#define MPQ_FILE_SECTOR_CRC 0x04000000
#define MPQ_FILE_EXISTS 0x80000000u
#define MPQ_HASH_EMPTY 0xFFFFFFFFu
#define MPQ_HASH_DELETED 0xFFFFFFFEu

struct D2MpqHashStrc {
    uint32_t dwNameA;
    uint32_t dwNameB;
    uint16_t wLocale;
    uint16_t wPlatform;
    uint32_t dwBlock;
};

struct D2MpqBlockStrc {
    uint32_t dwFilePos;
    uint32_t dwCSize;
    uint32_t dwFSize;
    uint32_t dwFlags;
};

struct D2MpqStrc {
    FILE* pFile;
    char szPath[520];
    uint64_t qwBase;
    uint32_t dwSectorSize;
    D2MpqHashStrc* pHash;
    uint32_t dwHashCount;
    D2MpqBlockStrc* pBlock;
    uint32_t dwBlockCount;
};

static uint32_t gdwCrypt[0x500];
static int gbCryptReady = 0;

static void MPQ_InitCrypt() {
    if (gbCryptReady) {
        return;
    }
    uint32_t dwSeed = 0x00100001;
    for (int i = 0; i < 0x100; i++) {
        uint32_t dwIndex = i;
        for (int k = 0; k < 5; k++, dwIndex += 0x100) {
            dwSeed = (dwSeed * 125 + 3) % 0x2AAAAB;
            uint32_t dwHigh = (dwSeed & 0xFFFF) << 16;
            dwSeed = (dwSeed * 125 + 3) % 0x2AAAAB;
            uint32_t dwLow = dwSeed & 0xFFFF;
            gdwCrypt[dwIndex] = dwHigh | dwLow;
        }
    }
    gbCryptReady = 1;
}

// type 0 = table offset, 1 and 2 = the two name hashes, 3 = file key
static uint32_t MPQ_HashString(const char* szName, int nType) {
    uint32_t dwSeed1 = 0x7FED7FED;
    uint32_t dwSeed2 = 0xEEEEEEEE;
    for (; *szName; szName++) {
        int nCh = (unsigned char)*szName;
        if (nCh >= 'a' && nCh <= 'z') {
            nCh -= 'a' - 'A';
        }
        if (nCh == '/') {
            nCh = '\\';
        }
        dwSeed1 = gdwCrypt[(nType << 8) + nCh] ^ (dwSeed1 + dwSeed2);
        dwSeed2 = nCh + dwSeed1 + dwSeed2 + (dwSeed2 << 5) + 3;
    }
    return dwSeed1;
}

static void MPQ_Decrypt(uint32_t* pdwData, uint32_t dwCount, uint32_t dwKey) {
    uint32_t dwSeed = 0xEEEEEEEE;
    for (uint32_t i = 0; i < dwCount; i++) {
        dwSeed += gdwCrypt[0x400 + (dwKey & 0xFF)];
        uint32_t dwCh = pdwData[i] ^ (dwKey + dwSeed);
        dwKey = ((~dwKey << 0x15) + 0x11111111) | (dwKey >> 0x0B);
        dwSeed = dwCh + dwSeed + (dwSeed << 5) + 3;
        pdwData[i] = dwCh;
    }
}

static int MPQ_ReadAt(FILE* pFile, uint64_t qwPos, void* pDst, uint32_t dwSize) {
    if (!dwSize) {
        return 1;
    }
#ifdef _WIN32
    if (_fseeki64(pFile, (long long)qwPos, SEEK_SET)) {
        return 0;
    }
#else
    if (fseeko(pFile, (off_t)qwPos, SEEK_SET)) {
        return 0;
    }
#endif
    return fread(pDst, 1, dwSize, pFile) == dwSize;
}

D2MpqStrc* D2MPQ_Open(const char* szPath) {
    MPQ_InitCrypt();
    FILE* pFile = fopen(szPath, "rb");
    if (!pFile) {
        return NULL;
    }

    // The header sits on a 512 byte boundary; a game archive has it at 0.
    uint32_t aHeader[8];
    uint64_t qwBase = 0;
    int bFound = 0;
    for (qwBase = 0; qwBase < 0x100000; qwBase += 0x200) {
        if (!MPQ_ReadAt(pFile, qwBase, aHeader, sizeof(aHeader))) {
            break;
        }
        if (aHeader[0] == MPQ_ID) {
            bFound = 1;
            break;
        }
    }
    if (!bFound) {
        fclose(pFile);
        return NULL;
    }

    D2MpqStrc* pMpq = (D2MpqStrc*)calloc(1, sizeof(D2MpqStrc));
    pMpq->pFile = pFile;
    strncpy(pMpq->szPath, szPath, sizeof(pMpq->szPath) - 1);
    pMpq->qwBase = qwBase;
    // aHeader: id, header size, archive size, (format version | block size shift), hash pos, block pos, hash count, block count
    uint32_t dwShift = aHeader[3] >> 16;
    pMpq->dwSectorSize = 0x200u << dwShift;
    uint64_t qwHashPos = aHeader[4];
    uint64_t qwBlockPos = aHeader[5];
    pMpq->dwHashCount = aHeader[6];
    pMpq->dwBlockCount = aHeader[7];
    if ((aHeader[3] & 0xFFFF) >= 1 && aHeader[1] >= 0x2C) {
        uint16_t aHigh[2];
        if (MPQ_ReadAt(pFile, qwBase + 0x20 + 8, aHigh, sizeof(aHigh))) {
            // the 64-bit extended block table is not used; only the high halves of the two positions
            qwHashPos |= (uint64_t)aHigh[0] << 32;
            qwBlockPos |= (uint64_t)aHigh[1] << 32;
        }
    }

    if (!pMpq->dwHashCount || !pMpq->dwBlockCount || (pMpq->dwHashCount & (pMpq->dwHashCount - 1)) || pMpq->dwHashCount > 0x1000000 || pMpq->dwBlockCount > 0x1000000) {
        D2MPQ_Close(pMpq);
        return NULL;
    }

    pMpq->pHash = (D2MpqHashStrc*)malloc(pMpq->dwHashCount * sizeof(D2MpqHashStrc));
    pMpq->pBlock = (D2MpqBlockStrc*)malloc(pMpq->dwBlockCount * sizeof(D2MpqBlockStrc));
    if (!MPQ_ReadAt(pFile, qwBase + qwHashPos, pMpq->pHash, pMpq->dwHashCount * sizeof(D2MpqHashStrc)) || !MPQ_ReadAt(pFile, qwBase + qwBlockPos, pMpq->pBlock, pMpq->dwBlockCount * sizeof(D2MpqBlockStrc))) {
        D2MPQ_Close(pMpq);
        return NULL;
    }
    MPQ_Decrypt((uint32_t*)pMpq->pHash, pMpq->dwHashCount * 4, MPQ_HashString("(hash table)", 3));
    MPQ_Decrypt((uint32_t*)pMpq->pBlock, pMpq->dwBlockCount * 4, MPQ_HashString("(block table)", 3));
    return pMpq;
}

void D2MPQ_Close(D2MpqStrc* pMpq) {
    if (!pMpq) {
        return;
    }
    if (pMpq->pFile) {
        fclose(pMpq->pFile);
    }
    free(pMpq->pHash);
    free(pMpq->pBlock);
    free(pMpq);
}

const char* D2MPQ_GetPath(const D2MpqStrc* pMpq) {
    return pMpq->szPath;
}

static int MPQ_FindBlock(const D2MpqStrc* pMpq, const char* szName) {
    uint32_t dwStart = MPQ_HashString(szName, 0) & (pMpq->dwHashCount - 1);
    uint32_t dwNameA = MPQ_HashString(szName, 1);
    uint32_t dwNameB = MPQ_HashString(szName, 2);
    uint32_t dwIndex = dwStart;
    do {
        const D2MpqHashStrc* pHash = &pMpq->pHash[dwIndex];
        if (pHash->dwBlock == MPQ_HASH_EMPTY) {
            return -1;
        }
        if (pHash->dwBlock != MPQ_HASH_DELETED && pHash->dwNameA == dwNameA && pHash->dwNameB == dwNameB && pHash->dwBlock < pMpq->dwBlockCount) {
            return (int)pHash->dwBlock;
        }
        dwIndex = (dwIndex + 1) & (pMpq->dwHashCount - 1);
    } while (dwIndex != dwStart);
    return -1;
}

int D2MPQ_Has(const D2MpqStrc* pMpq, const char* szName) {
    int nBlock = MPQ_FindBlock(pMpq, szName);
    if (nBlock < 0) {
        return 0;
    }
    uint32_t dwFlags = pMpq->pBlock[nBlock].dwFlags;
    return (dwFlags & MPQ_FILE_EXISTS) && !(dwFlags & MPQ_FILE_DELETE);
}

struct D2BlastStrc {
    const unsigned char* pIn;
    unsigned nIn;
    unsigned char* pOut;
    unsigned nOut;
    unsigned nOutPos;
};

static unsigned MPQ_BlastIn(void* pHow, unsigned char** ppBuf) {
    D2BlastStrc* pBlast = (D2BlastStrc*)pHow;
    *ppBuf = (unsigned char*)pBlast->pIn;
    unsigned nIn = pBlast->nIn;
    pBlast->nIn = 0;
    return nIn;
}

static int MPQ_BlastOut(void* pHow, unsigned char* pBuf, unsigned nLen) {
    D2BlastStrc* pBlast = (D2BlastStrc*)pHow;
    if (pBlast->nOutPos + nLen > pBlast->nOut) {
        return 1;
    }
    memcpy(pBlast->pOut + pBlast->nOutPos, pBuf, nLen);
    pBlast->nOutPos += nLen;
    return 0;
}

static int MPQ_Explode(const unsigned char* pSrc, uint32_t dwSrc, unsigned char* pDst, uint32_t dwDst) {
    D2BlastStrc sBlast;
    sBlast.pIn = pSrc;
    sBlast.nIn = dwSrc;
    sBlast.pOut = pDst;
    sBlast.nOut = dwDst;
    sBlast.nOutPos = 0;
    int nResult = blast(MPQ_BlastIn, &sBlast, MPQ_BlastOut, &sBlast);
    return nResult == 0 && sBlast.nOutPos == dwDst;
}

// Turns one stored sector into its dwUSize bytes. A sector whose stored size equals its real
// size is raw; otherwise it is compressed.
static int MPQ_DecodeSector(uint32_t dwFlags, const unsigned char* pSrc, uint32_t dwCSize, unsigned char* pDst, uint32_t dwUSize) {
    if (dwCSize >= dwUSize) {
        memcpy(pDst, pSrc, dwUSize);
        return 1;
    }
    if (dwFlags & MPQ_FILE_IMPLODE) {
        return MPQ_Explode(pSrc, dwCSize, pDst, dwUSize);
    }
    if (!(dwFlags & MPQ_FILE_COMPRESS) || !dwCSize) {
        return 0;
    }
    unsigned char nMask = pSrc[0];
    if (nMask == 0x02) {
        uLongf nOut = dwUSize;
        return uncompress(pDst, &nOut, pSrc + 1, dwCSize - 1) == Z_OK && nOut == dwUSize;
    }
    if (nMask == 0x08) {
        return MPQ_Explode(pSrc + 1, dwCSize - 1, pDst, dwUSize);
    }
    return 0;
}

unsigned char* D2MPQ_Read(const D2MpqStrc* pMpq, const char* szName, uint32_t* pdwSize) {
    int nBlock = MPQ_FindBlock(pMpq, szName);
    if (nBlock < 0) {
        return NULL;
    }
    const D2MpqBlockStrc* pBlock = &pMpq->pBlock[nBlock];
    uint32_t dwFlags = pBlock->dwFlags;
    if (!(dwFlags & MPQ_FILE_EXISTS) || (dwFlags & (MPQ_FILE_DELETE | MPQ_FILE_PATCH))) {
        return NULL;
    }

    uint32_t dwFSize = pBlock->dwFSize;
    uint32_t dwKey = 0;
    if (dwFlags & MPQ_FILE_ENCRYPTED) {
        const char* szBase = strrchr(szName, '\\');
        const char* szSlash = strrchr(szName, '/');
        if (szSlash > szBase) {
            szBase = szSlash;
        }
        dwKey = MPQ_HashString(szBase ? szBase + 1 : szName, 3);
        if (dwFlags & MPQ_FILE_FIX_KEY) {
            dwKey = (dwKey + pBlock->dwFilePos) ^ dwFSize;
        }
    }

    unsigned char* pOut = (unsigned char*)malloc((size_t)dwFSize + 1);
    if (!pOut) {
        return NULL;
    }
    pOut[dwFSize] = 0;
    uint64_t qwFilePos = pMpq->qwBase + pBlock->dwFilePos;
    int bOk = 1;

    if ((dwFlags & MPQ_FILE_SINGLE_UNIT) || !(dwFlags & (MPQ_FILE_IMPLODE | MPQ_FILE_COMPRESS))) {
        // one stored block: raw files have no sector table, a single unit is one sector
        uint32_t dwCSize = pBlock->dwCSize;
        if (!(dwFlags & MPQ_FILE_SINGLE_UNIT)) {
            dwCSize = dwFSize;
        }
        unsigned char* pRaw = (unsigned char*)malloc((size_t)dwCSize + 4);
        if (!pRaw || !MPQ_ReadAt(pMpq->pFile, qwFilePos, pRaw, dwCSize)) {
            bOk = 0;
        } else {
            if ((dwFlags & MPQ_FILE_ENCRYPTED) && (dwCSize & ~3u)) {
                MPQ_Decrypt((uint32_t*)pRaw, dwCSize / 4, dwKey);
            }
            bOk = MPQ_DecodeSector(dwFlags, pRaw, dwCSize, pOut, dwFSize);
        }
        free(pRaw);
    } else {
        uint32_t dwSector = pMpq->dwSectorSize;
        uint32_t dwNumSectors = (dwFSize + dwSector - 1) / dwSector;
        uint32_t dwTable = dwNumSectors + 1 + ((dwFlags & MPQ_FILE_SECTOR_CRC) ? 1 : 0);
        uint32_t* pdwTable = (uint32_t*)malloc(dwTable * sizeof(uint32_t));
        unsigned char* pRaw = (unsigned char*)malloc((size_t)dwSector + 4);
        if (!pdwTable || !pRaw || !MPQ_ReadAt(pMpq->pFile, qwFilePos, pdwTable, dwTable * sizeof(uint32_t))) {
            bOk = 0;
        } else {
            if (dwFlags & MPQ_FILE_ENCRYPTED) {
                MPQ_Decrypt(pdwTable, dwTable, dwKey - 1);
            }
            for (uint32_t i = 0; i < dwNumSectors && bOk; i++) {
                uint32_t dwStart = pdwTable[i];
                uint32_t dwEnd = pdwTable[i + 1];
                uint32_t dwUSize = dwFSize - i * dwSector;
                if (dwUSize > dwSector) {
                    dwUSize = dwSector;
                }
                if (dwEnd < dwStart || dwEnd - dwStart > dwSector || !MPQ_ReadAt(pMpq->pFile, qwFilePos + dwStart, pRaw, dwEnd - dwStart)) {
                    bOk = 0;
                    break;
                }
                if ((dwFlags & MPQ_FILE_ENCRYPTED) && ((dwEnd - dwStart) & ~3u)) {
                    MPQ_Decrypt((uint32_t*)pRaw, (dwEnd - dwStart) / 4, dwKey + i);
                }
                bOk = MPQ_DecodeSector(dwFlags, pRaw, dwEnd - dwStart, pOut + (size_t)i * dwSector, dwUSize);
            }
        }
        free(pdwTable);
        free(pRaw);
    }

    if (!bOk) {
        free(pOut);
        return NULL;
    }
    if (pdwSize) {
        *pdwSize = dwFSize;
    }
    return pOut;
}
