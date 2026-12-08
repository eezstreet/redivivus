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

struct UnicodeChar;

// Data types
#include "Source/D2Lang/D2Lang.h"
namespace D2Lang {

// Function declarations
void __stdcall UI_FormatNumberWithCommas(uint16_t * wszText, int32_t nNumber, int32_t nMaxLen);
// Counts UTF-8 characters in string. Iterates via GetNextCharWidth, handles variable-width encoding. Returns character count (not byte count).
int32_t __fastcall UTF8_GetStringLength(char * szUtf8, int32_t nMaxBytes);
uint16_t * __fastcall UTF8_ConvertToWideChar(uint16_t * wszText, char * szText, int32_t nMaxWideChars);
// Converts a wide character (UTF-16) string to UTF-8. Returns pointer to destination buffer.
char * __fastcall WideCharToUTF8(char * pDest, const UnicodeChar * pSrc, int nMaxBytes);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Lang)
#endif // D2_MODULE_D2Lang
// 3 internal functions (defined in .cpp)

} // namespace D2Lang