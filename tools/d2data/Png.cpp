// Pictures for the data tools: an RGB image, a tiny digit font and a PNG writer.

#include "Png.h"

#include "zlib.h"

#include <stdlib.h>
#include <string.h>

#define PNG_MAX_PATH 520

#ifdef _WIN32
#include <direct.h>
#define PNG_MKDIR(szDir) _mkdir(szDir)
#else
#include <sys/stat.h>
#define PNG_MKDIR(szDir) mkdir(szDir, 0755)
#endif

// 3 x 5 digits, one row per 3 bits
static const unsigned char gabDigit[10][5] = {
    {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7}, {7, 1, 7, 1, 7}, {5, 5, 7, 1, 1},
    {7, 4, 7, 1, 7}, {7, 4, 7, 5, 7}, {7, 1, 1, 1, 1}, {7, 5, 7, 5, 7}, {7, 5, 7, 1, 7}};

void D2TOOL_ImgInit(D2ToolImgStrc* pImg, int nW, int nH, const unsigned char* pbBackground) {
    pImg->nW = nW > 0 ? nW : 1;
    pImg->nH = nH > 0 ? nH : 1;
    pImg->pbRgb = (unsigned char*)malloc((size_t)pImg->nW * pImg->nH * 3);
    for (size_t i = 0; i < (size_t)pImg->nW * pImg->nH; i++) {
        memcpy(pImg->pbRgb + i * 3, pbBackground, 3);
    }
}

void D2TOOL_ImgFree(D2ToolImgStrc* pImg) {
    free(pImg->pbRgb);
    memset(pImg, 0, sizeof(*pImg));
}

void D2TOOL_ImgPixel(D2ToolImgStrc* pImg, int nX, int nY, const unsigned char* pbColor) {
    if (nX >= 0 && nY >= 0 && nX < pImg->nW && nY < pImg->nH) {
        memcpy(pImg->pbRgb + ((size_t)nY * pImg->nW + nX) * 3, pbColor, 3);
    }
}

int D2TOOL_ImgNumberWidth(int nValue) {
    char szText[16];
    return (int)snprintf(szText, sizeof(szText), "%d", nValue) * 4;
}

int D2TOOL_ImgDrawNumber(D2ToolImgStrc* pImg, int nX, int nY, int nValue, const unsigned char* pbColor) {
    char szText[16];
    int nLen = snprintf(szText, sizeof(szText), "%d", nValue);
    for (int c = 0; c < nLen; c++) {
        if (szText[c] == '-') {
            for (int nCol = 0; nCol < 3; nCol++) {
                D2TOOL_ImgPixel(pImg, nX + nCol, nY + 2, pbColor);
            }
        } else {
            const unsigned char* pbGlyph = gabDigit[szText[c] - '0'];
            for (int nRow = 0; nRow < 5; nRow++) {
                for (int nCol = 0; nCol < 3; nCol++) {
                    if (pbGlyph[nRow] & (4 >> nCol)) {
                        D2TOOL_ImgPixel(pImg, nX + nCol, nY + nRow, pbColor);
                    }
                }
            }
        }
        nX += 4;
    }
    return nX;
}

// ---------------------------------------------------------------------------
// PNG (truecolor, deflate with the fixed codes and a one-candidate match finder)
// ---------------------------------------------------------------------------
typedef struct {
    unsigned char* pbBuf;
    size_t nLen;
    size_t nCap;
    unsigned int dwBits;
    int nBits;
} D2PngBitsStrc;

static void PNG_ByteOut(D2PngBitsStrc* pOut, unsigned char bValue) {
    if (pOut->nLen == pOut->nCap) {
        pOut->nCap = pOut->nCap ? pOut->nCap * 2 : 65536;
        pOut->pbBuf = (unsigned char*)realloc(pOut->pbBuf, pOut->nCap);
    }
    pOut->pbBuf[pOut->nLen++] = bValue;
}

// bits go in least significant first
static void PNG_Bits(D2PngBitsStrc* pOut, unsigned int dwValue, int nCount) {
    pOut->dwBits |= dwValue << pOut->nBits;
    pOut->nBits += nCount;
    while (pOut->nBits >= 8) {
        PNG_ByteOut(pOut, (unsigned char)(pOut->dwBits & 255));
        pOut->dwBits >>= 8;
        pOut->nBits -= 8;
    }
}

// a Huffman code goes in most significant first
static void PNG_Code(D2PngBitsStrc* pOut, unsigned int dwCode, int nLen) {
    unsigned int dwRev = 0;
    for (int i = 0; i < nLen; i++) {
        dwRev = (dwRev << 1) | ((dwCode >> i) & 1);
    }
    PNG_Bits(pOut, dwRev, nLen);
}

static void PNG_Symbol(D2PngBitsStrc* pOut, int nSym) {
    if (nSym < 144) PNG_Code(pOut, 0x30 + nSym, 8);
    else if (nSym < 256) PNG_Code(pOut, 0x190 + nSym - 144, 9);
    else if (nSym < 280) PNG_Code(pOut, nSym - 256, 7);
    else PNG_Code(pOut, 0xC0 + nSym - 280, 8);
}

static void PNG_Match(D2PngBitsStrc* pOut, int nLen, int nDist) {
    static const int anLenBase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const int anLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const int anDistBase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const int anDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
    int nCode = 28;
    while (anLenBase[nCode] > nLen) nCode--;
    PNG_Symbol(pOut, 257 + nCode);
    PNG_Bits(pOut, nLen - anLenBase[nCode], anLenExtra[nCode]);
    int nDCode = 29;
    while (anDistBase[nDCode] > nDist) nDCode--;
    PNG_Code(pOut, nDCode, 5);
    PNG_Bits(pOut, nDist - anDistBase[nDCode], anDistExtra[nDCode]);
}

// One zlib stream holding the whole input as a single fixed-code block.
static void PNG_Deflate(const unsigned char* pbIn, size_t nIn, D2PngBitsStrc* pOut) {
    PNG_ByteOut(pOut, 0x78);
    PNG_ByteOut(pOut, 0x01);
    PNG_Bits(pOut, 1, 1); // final block
    PNG_Bits(pOut, 1, 2); // fixed codes
    const int nHashSize = 1 << 16;
    int* pnHead = (int*)malloc(sizeof(int) * nHashSize);
    for (int i = 0; i < nHashSize; i++) {
        pnHead[i] = -1;
    }
    size_t i = 0;
    while (i < nIn) {
        int nBestLen = 0;
        int nBestDist = 0;
        if (i + 3 <= nIn) {
            unsigned int dwHash = ((pbIn[i] << 8) ^ (pbIn[i + 1] << 4) ^ pbIn[i + 2] ^ (pbIn[i + 2] << 11)) & (nHashSize - 1);
            int nCand = pnHead[dwHash];
            if (nCand >= 0 && i - (size_t)nCand <= 32768) {
                int nMax = (int)(nIn - i < 258 ? nIn - i : 258);
                int nLen = 0;
                while (nLen < nMax && pbIn[nCand + nLen] == pbIn[i + nLen]) {
                    nLen++;
                }
                if (nLen >= 3) {
                    nBestLen = nLen;
                    nBestDist = (int)(i - (size_t)nCand);
                }
            }
        }
        size_t nStep = nBestLen ? (size_t)nBestLen : 1;
        if (nBestLen) {
            PNG_Match(pOut, nBestLen, nBestDist);
        } else {
            PNG_Symbol(pOut, pbIn[i]);
        }
        for (size_t k = 0; k < nStep; k++, i++) {
            if (i + 3 <= nIn) {
                unsigned int dwHash = ((pbIn[i] << 8) ^ (pbIn[i + 1] << 4) ^ pbIn[i + 2] ^ (pbIn[i + 2] << 11)) & (nHashSize - 1);
                pnHead[dwHash] = (int)i;
            }
        }
    }
    free(pnHead);
    PNG_Symbol(pOut, 256);
    if (pOut->nBits) {
        PNG_Bits(pOut, 0, 8 - pOut->nBits);
    }
    unsigned long ulAdler = adler32(0L, Z_NULL, 0);
    ulAdler = adler32(ulAdler, pbIn, (uInt)nIn);
    PNG_ByteOut(pOut, (unsigned char)(ulAdler >> 24));
    PNG_ByteOut(pOut, (unsigned char)(ulAdler >> 16));
    PNG_ByteOut(pOut, (unsigned char)(ulAdler >> 8));
    PNG_ByteOut(pOut, (unsigned char)ulAdler);
}

static void PNG_BigEndian(unsigned char* pb, uint32_t dwValue) {
    pb[0] = (unsigned char)(dwValue >> 24);
    pb[1] = (unsigned char)(dwValue >> 16);
    pb[2] = (unsigned char)(dwValue >> 8);
    pb[3] = (unsigned char)dwValue;
}

static void PNG_Chunk(FILE* pFile, const char* szType, const unsigned char* pbData, uint32_t dwLen) {
    unsigned char abWord[4];
    PNG_BigEndian(abWord, dwLen);
    fwrite(abWord, 1, 4, pFile);
    fwrite(szType, 1, 4, pFile);
    if (dwLen) {
        fwrite(pbData, 1, dwLen, pFile);
    }
    unsigned long ulCrc = crc32(0L, Z_NULL, 0);
    ulCrc = crc32(ulCrc, (const unsigned char*)szType, 4);
    if (dwLen) {
        ulCrc = crc32(ulCrc, pbData, dwLen);
    }
    PNG_BigEndian(abWord, (uint32_t)ulCrc);
    fwrite(abWord, 1, 4, pFile);
}

int D2TOOL_PngWrite(const char* szPath, const D2ToolImgStrc* pImg) {
    size_t nStride = (size_t)pImg->nW * 3;
    unsigned char* pbRaw = (unsigned char*)malloc((nStride + 1) * pImg->nH);
    for (int nY = 0; nY < pImg->nH; nY++) {
        pbRaw[(nStride + 1) * nY] = 0; // filter: none
        memcpy(pbRaw + (nStride + 1) * nY + 1, pImg->pbRgb + nStride * nY, nStride);
    }
    D2PngBitsStrc sOut;
    memset(&sOut, 0, sizeof(sOut));
    PNG_Deflate(pbRaw, (nStride + 1) * pImg->nH, &sOut);
    free(pbRaw);

    FILE* pFile = fopen(szPath, "wb");
    if (!pFile) {
        free(sOut.pbBuf);
        return 0;
    }
    static const unsigned char abSignature[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    fwrite(abSignature, 1, 8, pFile);
    unsigned char abHeader[13];
    PNG_BigEndian(abHeader, (uint32_t)pImg->nW);
    PNG_BigEndian(abHeader + 4, (uint32_t)pImg->nH);
    abHeader[8] = 8;  // bits per channel
    abHeader[9] = 2;  // truecolor
    abHeader[10] = 0;
    abHeader[11] = 0;
    abHeader[12] = 0;
    PNG_Chunk(pFile, "IHDR", abHeader, 13);
    PNG_Chunk(pFile, "IDAT", sOut.pbBuf, (uint32_t)sOut.nLen);
    PNG_Chunk(pFile, "IEND", NULL, 0);
    fclose(pFile);
    free(sOut.pbBuf);
    return 1;
}

// Creates every folder of a file path.
void D2TOOL_MakeDirs(const char* szFile) {
    char szDir[PNG_MAX_PATH];
    snprintf(szDir, sizeof(szDir), "%s", szFile);
    for (char* p = szDir + 1; *p; p++) {
        if (*p == '\\' || *p == '/') {
            char c = *p;
            *p = 0;
            PNG_MKDIR(szDir);
            *p = c;
        }
    }
}

