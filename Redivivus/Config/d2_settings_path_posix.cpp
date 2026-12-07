// Settings file on the Win32Posix builds (the modern Mac and Linux): the layer's own ini, which
// already holds [Paths], [Window] and [Video]. The game's values go in their own sections.

#include "Redivivus/Config/d2_settings_path.h"
#include "Source/StormMac/Win32Posix/Win32PosixShell.h"

const char* D2Settings_FilePath() {
    return POSIX_SettingsFile();
}
