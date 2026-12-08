#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Storm)
#error "Storm header included by a module that may not use Storm (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Storm) && !defined(D2_LOADS_Storm)
#error "internal Storm header included from another module; include Storm's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

namespace Storm::Source::SSTR {

// Function declarations
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrChr(const char *, char)
// @oracle-basis CONTRADICTION. The old name claimed the function cuts a string; it does nothing of the kind. Body is
// strchr with Storm's house NULL guard: on NULL set last error 0x57 and return NULL, otherwise scan
// forward and return a pointer to the FIRST occurrence of the char, or NULL. Two parameters. The only
// other forward/reverse scanner in the module is the reverse one. Corroborated by its own callers:
// SStrTokenize calls it three times to test a character against a delimiter set.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_CutStringBeginingTillFoundString
char * __stdcall SStrChr(char * szText, char cTarget);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrChrR(const char *, char)
// @oracle-basis Same guard, but records the LAST match while scanning to the terminator and returns that. Two
// parameters. SStrChr and SStrChrR are the only two single-character search functions in the module and
// they differ exactly as the two API names do.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_FindLastChar
char * __stdcall SStrChrR(char * szText, char cTarget);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrCmp(const char *, const char *, unsigned long)
// @oracle-basis Three parameters; NULL guard sets error 0x57 and returns the pointer difference; otherwise a straight
// call to the CRT strncmp. The case-sensitive half of the only Cmp/CmpI pair in the module.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_CompareTwoStringCaseSensitive
int32_t __stdcall SStrCmp(char * str_1, char * str_2, uint32_t nMaxCount);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrCmpI(const char *, const char *, unsigned long)
// @oracle-basis Identical to SStrCmp except it calls _strnicmp. The case-insensitive half of the pair.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_CompareTwoStringNoCaseSensitive
int32_t __stdcall SStrCmpI(char * str_1, char * str_2, uint32_t nMaxCount);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrCopy(char *, const char *, unsigned long)
// @oracle-basis Three parameters (dst, src, dstsize). Bounded copy with the word-at-a-time zero-byte trick, always
// NUL-terminates at dst[dstsize-1], returns the number of characters written. The only bounded copy in
// the module; the append variant (SStrPack) is distinguished by first walking dst to its terminator.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_CopyStringWithSetLength
uint32_t __stdcall SStrCopy(char * szBufferOutput, char * szBufferInput, int32_t nBufferOutputLength);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrLen(const char *)
// @oracle-basis One parameter. NULL guard then the word-at-a-time strlen. The only length function in the module.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed GetStringLength
uint32_t __stdcall SStrLen(char * szText);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrPack(char *, const char *, unsigned long)
// @oracle-basis Three parameters (dst, src, dstsize). Walks dst to its terminator with the same word-at-a-time scan
// SStrLen uses, then runs SStrCopy's bounded-copy loop from there. That is bounded strcat, which is what
// SStrPack is. Distinguished from SStrCopy purely by the leading end-of-destination scan.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_AppendStringOptimized
uint32_t __stdcall SStrPack(LPSTR szText, char * szSource, uint32_t nBufferLength);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrPrintf(char *, unsigned long, const char *, ...)
// @oracle-basis The only __cdecl varargs formatter in the module: (out, size, format, ...), NULL guard on out and
// format, then hands &stack varargs to the shared internal worker. Its sibling takes an explicit
// va_list and is SStrVPrintf.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed STRING_printfToPointer
uint32_t SStrPrintf(char * szOutput, uint32_t nSize, char * Format, ...);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrVPrintf(char *, unsigned long, const char *, char *)
// @oracle-basis Four parameters, the fourth an explicit va_list; same NULL guard and same internal worker as
// SStrPrintf. The va_list/varargs split is exactly what separates the two API names.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_Vsnprintf
uint32_t SStrVPrintf(char * szOutput, uint32_t nSize, char * szFormatString, va_list vaArgs);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrTokenize(const char **, char *, unsigned long, const char *, int *)
// @oracle-basis Parameter-for-parameter with the API signature: (char **cursor, char *tokenOut, unsigned long maxLen,
// const char *delimiters, int *pbWasQuoted). Advances *cursor past the token, honours quoting when the
// delimiter set contains '\"', writes the bounded token, and reports through the fifth argument whether
// the token was quoted. Five parameters and there is no other tokenizer in the module.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_ExtractQuotedToken
void __stdcall SStrTokenize(char * * ppszCursor, char * szTokenOut, uint32_t nMaxLen, char * szDelimiters, uint32_t * pbWasQuoted);
// @blizzard SStrHash (SSTR.CPP)
uint32_t __stdcall SStrHash(char * pszText, uint8_t bCaseSensitive, uint32_t nSeed);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrHashHT(const char *)
// @oracle-basis One parameter, and the only one-argument hash in the module (SStrHash takes three, SStrHash64 four).
// It normalises into a 1024-byte scratch buffer first: lower-case to upper-case, and '/' to '\\'. That
// normalisation is hash-table key folding for MPQ-style lookups, which is what the HT suffix denotes.
// Then it defers to the module's Jenkins hash with seed 0.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_HashStringCaseInsensitive
int __stdcall SStrHashHT(uint8_t * pszText);
// @renamed-from thunk___strupr (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC export vector SStrUpper__FPc -> 10047a10 is a 28-byte thunk whose only bl is ._strupr: no NULL guard, no SErrSetLastError, none of SSTR's house style. 1.14d 004141e0 is the same 19-byte bare thunk to __strupr. The shape that made passes 2 and 3 withhold is the shape the real export has.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SStrUpper(char * szText);
// @renamed-from thunk___strlwr (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC export vector SStrLower__FPc -> 100479c0 is a 28-byte thunk whose only bl is ._strlwr. 1.14d 00414200 is the same 19-byte bare thunk to __strlwr.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SStrLower(char * szText);
// @oracle PPC Mac Storm 1.10b export table (337 named TVector symbols), the authoritative Storm API.
// @oracle-signature SStrDup(const char *)
// @oracle-basis One parameter. NULL guard, SStrLen, SMemAlloc(len+1, ".\\SOURCE\\SSTR.CPP", 0x1f2, 0), memcpy, return
// the new buffer. The allocation site's own __FILE__ literal is what proves this module is SSTR.CPP.
// @sourcefile-storm .\SOURCE\SSTR.CPP  (first-party: SStrDup's own SMemAlloc call site names it)
// @wasnamed SSTR_Strdup
char * __stdcall SStrDup(char * szText);
int __stdcall SUniConvertUTF16to8(uint8_t * pbUTF8, int nOutMaxChars, uint16_t * pszUTF16Out, int nInBytes, int * pnCharsWritten, int * pnBytesRead);
// The source length and consumption count UTF-8 bytes. Output capacity and written length count WCHAR units. Success writes and counts the terminating NUL and leaves the source cursor at it. Returns zero after writing NUL, one when the output lacks room, or a negative value for an input failure.
int __stdcall UTF8_ToUTF16(WCHAR * pszUTF16Out, int nOutMaxCodeUnits, uint8_t * pbUTF8In, int nInBytes, int * pnCodeUnitsWritten, int * pnBytesRead);
int __stdcall TRANSTBL_Latin1ToUnicode(uint16_t * dest, uint8_t * src, int count);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
// Bob Jenkins hash over a byte buffer.
// Name from the PowerPC 1.13c Storm traceback table (bjhash @10047b40).
uint32_t __fastcall SSTR_bjhash(uint8_t * pData, uint32_t nLength, uint32_t nInitVal);
void __stdcall SSTR_InitializeFloatDigits();
void __stdcall SStrInitialize();
uint32_t __stdcall UTF8_DecodeNextChar(uint8_t * pbText, int * pnBytesRead);
#endif // D2_MODULE_Storm
// 4 internal functions (defined in .cpp)

} // namespace Storm::Source::SSTR
