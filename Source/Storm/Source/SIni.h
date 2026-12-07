// Reading and writing .ini files, for any module of the game. A thin layer over the Win32
// private-profile calls, which every build has (Windows' own, the Win32Posix layer's elsewhere),
// so the file format is the one Windows reads: [section], key=value, ; comments.
//
// Every function takes the file as its last argument; null means the settings file (File(),
// D2.ini or Win32Posix.ini, see Redivivus/Config/d2_settings_path.h). Names are matched without case. Nothing here
// knows about the game: Storm's SReg, the option table and a future module's own file all sit on
// it.
//
// Values are plain text. Binary data is kept as "hex:" and the bytes in hex (SetBlob/DecodeBlob).
#pragma once
// Public like Storm.h: hand-written, so any module that sees Storm may include it directly.
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Storm)
#error "Storm header included by a module that may not use Storm (original DLL import graph; see module-gates.tsv)"
#endif

#include <stddef.h>
#include <stdint.h>


namespace Storm::Source::SIni {

// The settings file: D2Settings_FilePath().
const char* File();

// True when the key is there, even with an empty value.
bool Has(const char* szSection, const char* szKey, const char* szFile = nullptr);

// Reads a value as text. False, with szDefault copied out, when it is missing or does not fit.
// The result is always terminated when cbOut is at least 1.
bool GetString(const char* szSection, const char* szKey, const char* szDefault, char* szOut, size_t cbOut,
               const char* szFile = nullptr);

// The value as a malloc'd string of any length (free() it); null when it is missing.
char* GetAlloc(const char* szSection, const char* szKey, const char* szFile = nullptr);

// A whole number, decimal or 0x hex; the default when the key is missing or not a number.
int32_t GetInt(const char* szSection, const char* szKey, int32_t nDefault, const char* szFile = nullptr);
bool GetBool(const char* szSection, const char* szKey, bool bDefault, const char* szFile = nullptr);

// False when the file cannot be written.
bool SetString(const char* szSection, const char* szKey, const char* szValue, const char* szFile = nullptr);
bool SetInt(const char* szSection, const char* szKey, int32_t nValue, const char* szFile = nullptr);
bool SetBool(const char* szSection, const char* szKey, bool bValue, const char* szFile = nullptr);
// Removes the key; true when it was there.
bool Remove(const char* szSection, const char* szKey, const char* szFile = nullptr);

// Binary data, kept as hex text.
bool SetBlob(const char* szSection, const char* szKey, const void* pData, size_t cbData, const char* szFile = nullptr);
// Whether a stored text value is hex data, and the bytes it holds: at most cbOut are copied (pOut
// may be null), and the full length is returned. 0 for text that is not hex data.
bool IsBlobText(const char* szText);
size_t DecodeBlob(const char* szText, void* pOut, size_t cbOut);

}  // namespace Storm::Source::SIni
