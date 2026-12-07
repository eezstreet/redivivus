#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Game)
#error "Game header included by a module that may not use Game (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Game) && !defined(D2_LOADS_Game)
#error "internal Game header included from another module; include Game's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2IniConfigStrc;
enum class eD2RendererMode : int32_t;

// Data types
#ifndef _WIN32  // provided by the Win32 SDK / CRT on Windows

#if !D2_BACKEND_POSIX  // Win32Posix.h
typedef long LSTATUS;
#endif

typedef struct SC_HANDLE__ * SC_HANDLE;

typedef struct _SERVICE_TABLE_ENTRYA SERVICE_TABLE_ENTRYA;

#endif // _WIN32

namespace Game::Main {

// Function declarations
void * MISC_OperatorNewShim(uint32_t nSize);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Game)
void __stdcall CloseDiablo();
void __thiscall MISC_ParseCommandLineAndPutIntoD2IniData(char * szText, struct D2IniConfigStrc * pD2IniData);
void __fastcall MISC_InitD2IniAndIgnorelist(struct D2IniConfigStrc * D2IniData, char * szCommandLine);
// Dispatch current app mode via ApplicationBootstrapArray: init -> run -> shutdown for selected mode.
int32_t __stdcall ApplicationRunCurrentMode(struct D2IniConfigStrc * pD2IniData);
// Main app init. Client path loads MPQ data/media, sets renderer/window, optional keyhook, sound/gamma/vsync, then loops ApplicationRunCurrentMode until exit. On exit unloads MPQs and cleans up.
int __fastcall ApplicationMain(HINSTANCE hInstance, struct D2IniConfigStrc * pD2IniData, eD2ApplicationMode eAppMode);
BOOL __stdcall ReturnTrue();
void MISC_InitD2IniBase(struct D2IniConfigStrc * pD2IniData);
// Early app bootstrap: set log path, parse cmdline/registry for app mode, init INI, then ApplicationMain.
void __fastcall PreInitApplication(int32_t argc, char * * argv);
#endif // D2_MODULE_Game

} // namespace Game::Main