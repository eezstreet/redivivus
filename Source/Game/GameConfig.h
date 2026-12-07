// Game configuration glue: applies a parsed command line to D2IniConfigStrc and picks the renderer.
// Hand-written. The parsing itself is Redivivus/Config/d2_cmdline.*; the renderer list is
// D2gfx::Registry; the ini file is Storm's SIni. Used by Main.cpp.
#pragma once

#include "Source/D2Headers/d2_platform.h"
#include "Redivivus/Config/d2_cmdline.h"

struct D2IniConfigStrc;
struct D2IniConfigValuesStrc;

namespace Game::Config {

// The options the ini file and the command line share (58 entries): section, key, flag, type,
// field offset in D2IniConfigStrc, default. Defined in GameConfig.cpp.
extern D2IniConfigValuesStrc D2IniConfigValues[58];

// Reads every option from the settings ini (Storm's SIni, [VIDEO] RENDERER included) into *pIni,
// which the caller has zeroed. A key that is missing or empty leaves the option's default. This is
// the first layer of the configuration; ApplyArgs puts the command line over it.
void LoadIni(D2IniConfigStrc* pIni);

// Splits a command line given as one string (no program name) into arguments, with szArg0 as
// argv[0]; a line that is too long is cut and the log says so. Every start that has only a string
// (WinMain, the server host, the Mac shell) comes through here.
void SplitLine(const char* szLine, const char* szArg0, D2Config::ArgList* pOut);

// The whole configuration from one place, in order of precedence: the defaults (*pIni is zeroed
// first), the settings ini (LoadIni), the command line (ApplyArgs, argv[1..]), and then the one
// renderer decision (ResolveRenderer). *pMode is changed only when an application-mode word is
// present. Every process entry calls this and nothing else to configure the game.
void LoadFromCommandLine(D2IniConfigStrc* pIni, int argc, char** argv, eD2ApplicationMode* pMode);

// Applies argv[nFirst..argc-1] over what the ini file already put in *pIni:
//   * every option in D2IniConfigValues (-w, -3dfx, -d3d, -opengl, -s, -name ...), exact names;
//   * -renderer=<name> (gdi, software, ddraw, glide, opengl, d3d, auto), -fullscreen;
//   * the application mode words -server -multiplayer -launcher -expand (the last wins).
// Problems (unknown option, missing value) are written to the log and skipped.
// *pMode is changed only when a mode word is present; it may be null.
void ApplyArgs(D2IniConfigStrc* pIni, int argc, char** argv, int nFirst, eD2ApplicationMode* pMode);

// The renderer asked for by [VIDEO] RENDERER in D2.ini (called with the ini value, before ApplyArgs).
void SetRendererName(const char* szName);

// Chooses the renderer once, from -renderer, then the legacy flags in their old order of
// precedence (-opengl, -3dfx, -w, -d3d), then the platform's preference (Platform::PreferOpenGL),
// then the default for the build, skipping any renderer
// this build does not link. The legacy flags (b3DFX, bOPENGL, bD3D) are inputs only;
// nothing reads them afterwards (ask D2gfx). bWINDOW is rewritten to whether the run is windowed.
// Returns the eD2RendererMode, or eD2RendererMode::None when nothing is available (the server).
eD2RendererMode ResolveRenderer(D2IniConfigStrc* pIni);

// What ResolveRenderer chose; None before it has run.
eD2RendererMode GetResolvedRenderer();

}  // namespace Game::Config
