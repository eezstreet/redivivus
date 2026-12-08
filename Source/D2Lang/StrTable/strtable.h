#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Lang)
#error "D2Lang header included by a module that may not use D2Lang (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Lang) && !defined(D2_LOADS_D2Lang)
#error "internal D2Lang header included from another module; include D2Lang's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2PoolManagerStrc;

// Data types
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Lang/D2Lang.h"
namespace D2Lang::StrTable::strtable {

// Function declarations
uint16_t * __fastcall GetLocaleString(uint16_t nStringIndex);
uint16_t __stdcall STRTABLE_LookupString(uint8_t * pbKey, uint16_t * * ppwszText);
uint16_t * __fastcall STRTABLE_GetStringByKey(uint8_t * szKey);
// @sourcefile .\StrTable\strtable.cpp
void __stdcall STRINGTABLE_FreeStringTables();
// @sourcefile .\StrTable\strtable.cpp
int32_t __stdcall MISC_GetLanguageCode();
uint32_t __stdcall STRTABLE_GetRegistryLanguage();
void __stdcall TABLES_GetLangAbbreviation(char * szOutAbbrev, int32_t nFormat);
void __stdcall STRTABLE_FormatNumber(uint16_t * wszText, uint32_t nValue, int32_t nMaxLen);
void __stdcall STRTABLE_FormatUInt64WithAbbrev(uint16_t * wszText, uint64_t nValue, int32_t nMaxLen);
// @sourcefile .\StrTable\strtable.cpp
int __fastcall TABLES_LoadStrings(struct D2PoolManagerStrc * pPoolManager, char * szText, int32_t isXpac);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Lang)
uint32_t __stdcall STRTABLE_HashString(char * szText, uint32_t nBucketCount);
// @sourcefile .\StrTable\strtable.cpp
uint16_t * __fastcall STRTABLE_GetTranslatedString(uint8_t * pbKey);
void __stdcall STRTABLE_CalculateCRC(uint16_t * pwCRC, uint8_t * pBuffer, uint32_t nOffset, uint32_t nEndOffset);
uint32_t __fastcall STRTABLE_GetLanguageId(char * szText);
#endif // D2_MODULE_D2Lang
// 4 internal functions (defined in .cpp)

} // namespace D2Lang::StrTable::strtable