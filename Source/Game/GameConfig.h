// Game configuration glue: applies a parsed command line to D2IniConfigStrc and picks the renderer.
// Hand-written. The parsing itself is Redivivus/Config/d2_cmdline.*; the renderer list is
// D2gfx::Registry. Used by Main.cpp's PreInitApplication and ApplicationMain.
#pragma once

#include "Source/D2Headers/d2_platform.h"

struct D2IniConfigStrc;

namespace Game::Config {

// Applies argv[nFirst..argc-1] over what the ini file already put in *pIni:
//   * every option in D2IniConfigValues (-w, -3dfx, -d3d, -opengl, -s, -name ...), exact names;
//   * -renderer=<name> (gdi, software, ddraw, glide, opengl, d3d, rave, auto), -fullscreen;
//   * the application mode words -server -multiplayer -launcher -expand (the last wins).
// Problems (unknown option, missing value) are written to the log and skipped.
// *pMode is changed only when a mode word is present; it may be null.
void ApplyArgs(D2IniConfigStrc* pIni, int argc, char** argv, int nFirst, eD2ApplicationMode* pMode);

// The renderer asked for by [VIDEO] RENDERER in D2.ini (called with the ini value, before ApplyArgs).
void SetRendererName(const char* szName);

// Chooses the renderer once, from -renderer, then the legacy flags in their old order of
// precedence (-opengl, -3dfx, -w, -d3d), then the default for the build, skipping any renderer
// this build does not link. Rewrites the legacy flags in *pIni (bWINDOW, b3DFX, bOPENGL, bD3D,
// bRAVE) so the code that still reads them agrees with the choice. Returns the eD2RendererMode,
// or -1 when nothing is available (the server).
int32_t ResolveRenderer(D2IniConfigStrc* pIni);

// What ResolveRenderer chose; -1 before it has run.
int32_t GetResolvedRenderer();

}  // namespace Game::Config
