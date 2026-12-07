// What the game asks of the platform it starts on. One implementation per platform, chosen by the
// build, not by #if: Platform/Win32/Win32Entry.cpp (WinMain, the DIABLO2SRV service) and
// Platform/Posix/PosixEntry.cpp (main). Hand-written.
#pragma once

#include "Source/D2Headers/d2_platform.h"
#include "Redivivus/Config/d2_cmdline.h"
#include <cstdio>

struct D2IniConfigStrc;

namespace Game::Platform {

// Called first in PreInitApplication, before any configuration is read. Windows signals the
// launcher's "ready" event, swaps in the arguments remembered for a relaunch after a patch (the
// replacement is stored in *pStore, and *pArgc and *pArgv then point into it), and moves a service
// into the game folder. Other platforms do nothing.
void BeforeConfig(int32_t * pArgc, char *** pArgv, D2Config::ArgList * pStore);

// Starts the game as the process entry does, from one command line without the program name.
// What the server host runs the engine with. Returns the engine's result.
int RunFromLine(const char * szLine);

// Whether OpenGL is the renderer to use when nothing asked for one. Linux probes for a usable GL 2.1
// context (and honours -nogl); the other platforms say no and fall through to the usual defaults.
bool PreferOpenGL();

// The rest are the steps of ApplicationMain that differ on the Carbon Mac shell. Everything else
// uses Platform/Desktop.cpp; the Carbon shell has Source/MacSpecific/Source/MacShell/MacPlatform.cpp.

// Where the Blizzard per-user data lives (the System Survey locale file goes under it).
bool AppDataPath(char * szOut, int nSize);

// fopen(szPath, "w"); Carbon resolves the classic Mac path first.
FILE * OpenForWrite(const char * szPath);

// Starts the SystemSurvey helper next to the game when its signature checks out.
void StartSystemSurvey();

// Loads the data and media archives. On failure tells the user, unloads and returns false.
bool LoadArchives(D2IniConfigStrc * pIni);

// The renderer the platform forces, or -1 to let Config::ResolveRenderer choose. Carbon always
// OpenGL (the Mac 1.14d only has that row).
int32_t FixedRenderer();

// Around window creation: before it (display settings), after a failed start (Carbon forgets the
// video settings and quits), and once the window exists (menus).
void BeforeWindow();
void OnVideoFailed();
void AfterWindow();

}  // namespace Game::Platform
