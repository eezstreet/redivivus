// Small helpers: VirtualAlloc wrappers, row copy and byte compare (D2MEM_*), CRC32, string length and
// the "field=value" parser. Formerly the D2Hell module. Hand-written.
#pragma once

#include <cstdint>
#include "Source/D2Headers/d2_platform.h"

namespace Fog::Src::MiscUtil {

LPVOID __fastcall D2MEM_VirtualAlloc(SIZE_T nSize);
void __fastcall D2MEM_VirtualFree(LPVOID pAddress);
void __fastcall D2MEM_CopyRows(char * pCharSelComp, uint8_t * pSrc, int32_t nDstStride, int32_t nSrcStride, int32_t nRows, uint32_t nBytesPerRow);
BOOL __fastcall D2MEM_CompareBytes(uint8_t * pBuf1, uint8_t * pBuf2, uint32_t nByteCount);
int32_t D2MEM_FindLowestSetBit(uint32_t dwMask);
uint32_t __fastcall CRC32_Calculate(uint8_t * pbData, int nLen);
int __fastcall SSTR_StringLength(char * szText);
uint32_t __fastcall FOG_ParseFieldValue(char * szText, char * * ppszCursor, int * pnOut);
char * __fastcall FOG_FindCharInString(char * szText, char cSearchChar);

}  // namespace Fog::Src::MiscUtil
