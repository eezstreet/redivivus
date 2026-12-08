// Small helpers: VirtualAlloc wrappers, row copy and byte compare (D2MEM_*), CRC32, string length and
// the "field=value" parser. Formerly the D2Hell module. Hand-written.
#pragma once

#include <cstdint>
#include "Source/D2Headers/d2_platform.h"

namespace Fog::Src::MiscUtil {

LPVOID __fastcall D2MEM_VirtualAlloc(SIZE_T nSize);
void __fastcall D2MEM_VirtualFree(LPVOID pAddress);
int32_t D2MEM_FindLowestSetBit(uint32_t dwMask);
uint32_t __fastcall CRC32_Calculate(uint8_t * pbData, int nLen);
int __fastcall SSTR_StringLength(char * szText);

}  // namespace Fog::Src::MiscUtil
