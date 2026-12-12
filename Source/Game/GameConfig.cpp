// Game configuration glue. See GameConfig.h. Hand-written.

#include "Source/Game/GameConfig.h"
#if defined(D2_RENDERER_GL3) && D2_RENDERER_GL3
#include "Source/D2GL3/D2GL3.h"
#endif
#include "Source/Game/Platform.h"
#include "Source/Game/Main.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/globals/globals.h"
#include "Source/Fog/Fog.h"
#include "Redivivus/Config/d2_cmdline.h"
#include "Redivivus/Config/d2_settings_path.h"
#include "Source/Storm/Storm.h"
#if D2_TARGET_CLIENT
#include "Source/D2gfx/D2gfx.public.h"
// D2Common keeps its DRLG headers private to it: the one setting this file needs is declared here.
namespace D2Common::Drlg::DrlgRoom { void SetNearRoomsScreenSize(int nWidth, int nHeight); }
#endif

#include <string.h>
#include <stdlib.h>

namespace Game::Config {

// The options the ini file and the command line share: [section] key, the flag that sets it, its
// type (0 switch, 1 number, 2 text), where it lives in D2IniConfigStrc and its default.
D2IniConfigValuesStrc D2IniConfigValues[67] = {
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "CRASHAPP",
        /* .szCmdLineArg = */ "crash",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x4,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "WINDOW",
        /* .szCmdLineArg = */ "w",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x8,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "WINDOW",
        /* .szCmdLineArg = */ "window",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x8,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "WINDOW",
        /* .szCmdLineArg = */ "windowed",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x8,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "ASPECT",
        /* .szCmdLineArg = */ "nofixaspect",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x9,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "3DFX",
        /* .szCmdLineArg = */ "3dfx",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0xa,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "OPENGL",
        /* .szCmdLineArg = */ "opengl",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0xb,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "D3D",
        /* .szCmdLineArg = */ "d3d",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0xd,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "RAVE",
        /* .szCmdLineArg = */ "rave",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0xc,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "PERSPECTIVE",
        /* .szCmdLineArg = */ "per",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0xe,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "QUALITY",
        /* .szCmdLineArg = */ "lq",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0xf,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "GAMMA",
        /* .szCmdLineArg = */ "gamma",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x10,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "VSYNC",
        /* .szCmdLineArg = */ "vsync",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x14,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "FRAMERATE",
        /* .szCmdLineArg = */ "fr",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x15,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "UNLOCKFPS",
        /* .szCmdLineArg = */ "unlockfps",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x7f,
        /* .nDefaultValue = */ 0x1
    },
    {
        /* .szAppName = */ "VIDEO",
        /* .szKeyName = */ "FRAMEINTERP",
        /* .szCmdLineArg = */ "frameinterp",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x80,
        /* .nDefaultValue = */ 0x1
    },
    {
        /* .szAppName = */ "GAMEPLAY",
        /* .szKeyName = */ "AUTOGOLD",
        /* .szCmdLineArg = */ "autogold",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x81,
        /* .nDefaultValue = */ 0x1
    },
    {
        /* .szAppName = */ "GAMEPLAY",
        /* .szKeyName = */ "GOLDPOPUP",
        /* .szCmdLineArg = */ "goldpopup",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x82,
        /* .nDefaultValue = */ 0x1
    },
    {
        /* .szAppName = */ "GAMEPLAY",
        /* .szKeyName = */ "GOLDSOUND",
        /* .szCmdLineArg = */ "goldsound",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1fd,
        /* .nDefaultValue = */ 0x1
    },
    {
        /* .szAppName = */ "GAMEPLAY",
        /* .szKeyName = */ "SHIFTCOMPARE",
        /* .szCmdLineArg = */ "shiftcompare",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1fe,
        /* .nDefaultValue = */ 0x1
    },
    {
        /* .szAppName = */ "GAMEPLAY",
        /* .szKeyName = */ "SHOWILVL",
        /* .szCmdLineArg = */ "showilvl",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x3cd,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "GAMEPLAY",
        /* .szKeyName = */ "SHOWSOCKETS",
        /* .szCmdLineArg = */ "showsockets",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x3ce,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "GAMEPLAY",
        /* .szKeyName = */ "ALWAYSHPMP",
        /* .szCmdLineArg = */ "alwayshpmp",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x3cf,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "SERVERIP",
        /* .szCmdLineArg = */ "s",
        /* .nType = */ 0x2,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x37,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "GAMETYPE",
        /* .szCmdLineArg = */ "gametype",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x19,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "ARENA",
        /* .szCmdLineArg = */ "arena",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x207,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "JOINID",
        /* .szCmdLineArg = */ "joinid",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1d,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "GAMENAME",
        /* .szCmdLineArg = */ "gamename",
        /* .nType = */ 0x2,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1f,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "BATTLENETIP",
        /* .szCmdLineArg = */ "bn",
        /* .nType = */ 0x2,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x4f,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "MCPIP",
        /* .szCmdLineArg = */ "mcpip",
        /* .nType = */ 0x2,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x67,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "CHARACTER",
        /* .szKeyName = */ "AMAZON",
        /* .szCmdLineArg = */ "ama",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x85,
        /* .nDefaultValue = */ 0x1
    },
    {
        /* .szAppName = */ "CHARACTER",
        /* .szKeyName = */ "PALADIN",
        /* .szCmdLineArg = */ "pal",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x86,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "CHARACTER",
        /* .szKeyName = */ "SORCERESS",
        /* .szCmdLineArg = */ "sor",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x87,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "CHARACTER",
        /* .szKeyName = */ "NECROMANCER",
        /* .szCmdLineArg = */ "nec",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x88,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "CHARACTER",
        /* .szKeyName = */ "BARBARIAN",
        /* .szCmdLineArg = */ "bar",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x89,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "CHARACTER",
        /* .szKeyName = */ "INVINCIBLE",
        /* .szCmdLineArg = */ "i",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x8c,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "CHARACTER",
        /* .szKeyName = */ "NAME",
        /* .szCmdLineArg = */ "name",
        /* .nType = */ 0x2,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0xbd,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "CHARACTER",
        /* .szKeyName = */ "REALM",
        /* .szCmdLineArg = */ "realm",
        /* .nType = */ 0x2,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0xd5,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "CHARACTER",
        /* .szKeyName = */ "CTEMP",
        /* .szCmdLineArg = */ "ctemp",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1ed,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "MONSTER",
        /* .szKeyName = */ "NOMONSTERS",
        /* .szCmdLineArg = */ "nm",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1f1,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "MONSTER",
        /* .szKeyName = */ "MONSTERCLASS",
        /* .szCmdLineArg = */ "m",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1f2,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "MONSTER",
        /* .szKeyName = */ "MONSTERINFO",
        /* .szCmdLineArg = */ "minfo",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1f6,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "MONSTER",
        /* .szKeyName = */ "MONSTERDEBUG",
        /* .szCmdLineArg = */ "md",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1f7,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "ITEM",
        /* .szKeyName = */ "RARE",
        /* .szCmdLineArg = */ "rare",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1fb,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "ITEM",
        /* .szKeyName = */ "UNIQUE",
        /* .szCmdLineArg = */ "unique",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1fc,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "INTERFACE",
        /* .szKeyName = */ "ACT",
        /* .szCmdLineArg = */ "act",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x1ff,
        /* .nDefaultValue = */ 0x1
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "LOG",
        /* .szCmdLineArg = */ "log",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x216,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "MSGLOG",
        /* .szCmdLineArg = */ "msglog",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x217,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "SAFEMODE",
        /* .szCmdLineArg = */ "safe",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x218,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "NOSAVE",
        /* .szCmdLineArg = */ "nosave",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x219,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "SEED",
        /* .szCmdLineArg = */ "seed",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x21a,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "NOPK",
        /* .szCmdLineArg = */ "nopk",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x83,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "CHEATS",
        /* .szCmdLineArg = */ "cheats",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x21e,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "TEEN",
        /* .szCmdLineArg = */ "teen",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x21f,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "NOSOUND",
        /* .szCmdLineArg = */ "ns",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x220,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "FILEIO",
        /* .szKeyName = */ "NOPREDLOAD",
        /* .szCmdLineArg = */ "npl",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x203,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "FILEIO",
        /* .szKeyName = */ "DIRECT",
        /* .szCmdLineArg = */ "direct",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x204,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "FILEIO",
        /* .szKeyName = */ "LOWEND",
        /* .szCmdLineArg = */ "lem",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x205,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "QuEsTs",
        /* .szCmdLineArg = */ "questall",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x221,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "COMINT",
        /* .szCmdLineArg = */ "comint",
        /* .nType = */ 0x1,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x225,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "SKIPTOBNET",
        /* .szCmdLineArg = */ "skiptobnet",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x35d,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "NETWORK",
        /* .szKeyName = */ "OPENC",
        /* .szCmdLineArg = */ "openc",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x84,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "FILEIO",
        /* .szKeyName = */ "NOCOMPRESS",
        /* .szCmdLineArg = */ "nocompress",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x206,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "TXT",
        /* .szKeyName = */ "TXT",
        /* .szCmdLineArg = */ "txt",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x215,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "BUILD",
        /* .szKeyName = */ "BUILD",
        /* .szCmdLineArg = */ "build",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x223,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "NOSOUND",
        /* .szCmdLineArg = */ "nosound",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x220,
        /* .nDefaultValue = */ 0x0
    },
    {
        /* .szAppName = */ "DEBUG",
        /* .szKeyName = */ "SOUNDBKG",
        /* .szCmdLineArg = */ "sndbkg",
        /* .nType = */ 0x0,
        /* .field4_0x52 = */ 0x0,
        /* .field5_0x53 = */ 0x0,
        /* .nOffset = */ 0x224,
        /* .nDefaultValue = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2IniConfigValues, "Game::Config::D2IniConfigValues");

namespace {

char gszRendererName[32] = "";
bool gbFullscreen = false;
int gnCfgWidth = 0;   // [VIDEO] WIDTH / -res: the in-game screen size, 0 = the stock 800x600
int gnCfgHeight = 0;
eD2RendererMode gnResolvedRenderer = eD2RendererMode::None;

struct ModeWord {
    const char* szName;
    eD2ApplicationMode eMode;
};
const ModeWord kModeWords[] = {
    {"server", eD2ApplicationMode::Server},
    {"multiplayer", eD2ApplicationMode::Multiplayer},
    {"launcher", eD2ApplicationMode::Launcher},
    {"expand", eD2ApplicationMode::Expand},
};

struct Ctx {
    D2IniConfigStrc* pIni;
    eD2ApplicationMode* pMode;
};

const ModeWord* FindModeWord(const char* szName) {
    for (const ModeWord& w : kModeWords) {
        if (!strcmp(w.szName, szName)) {
            return &w;
        }
    }
    return nullptr;
}

int FindTableIndex(const char* szName) {
    char szCopy[64];
    strncpy(szCopy, szName, sizeof(szCopy) - 1);
    szCopy[sizeof(szCopy) - 1] = '\0';
    for (int i = 0; i < (int)_countof(D2IniConfigValues); i++) {
        if (!strcmp(D2IniConfigValues[i].szCmdLineArg, szCopy)) {
            return i;
        }
    }
    return -1;
}

// Size of the string field at nOffset: the room up to the next field the table knows about, at most 24.
int StringFieldSize(int nOffset) {
    int nNext = nOffset + 24;
    for (int i = 0; i < (int)_countof(D2IniConfigValues); i++) {
        const int nOther = D2IniConfigValues[i].nOffset;
        if (nOther > nOffset && nOther < nNext) {
            nNext = nOther;
        }
    }
    return nNext - nOffset;
}

// Stores a value, given as text, into the field option nIdx names. The one place that knows how a
// switch, a number and a string sit in D2IniConfigStrc; the command line and the ini both come here.
void StoreOption(D2IniConfigStrc* pIni, int nIdx, const char* szValue) {
    const int nOffset = D2IniConfigValues[nIdx].nOffset;
    // The table holds the 32-bit offsets. On a 64-bit build the two pointer members of the packed struct (pTrueFunction at 0x211,
    // pBNetClientCallbacks at 0x225) are 4 bytes wider each, which moves every field behind them.
    int nRealOffset = nOffset;
    if (sizeof(void*) == 8) {
        if (nOffset == 0x225) {
            // -comint: the table says 0x225, the struct puts nCOMINT behind pBNetClientCallbacks.
            nRealOffset = (int)offsetof(D2IniConfigStrc, nCOMINT);
        } else if (nOffset >= 0x229) {
            nRealOffset += 8;
        } else if (nOffset >= 0x215) {
            nRealOffset += 4;
        }
    }
    char* pField = pIni->bD2ExpMpqExistsOrLanugageCode + nRealOffset;
    switch (D2IniConfigValues[nIdx].nType) {
      case D2Config::OPT_BOOL:
        *pField = D2Config::ParseBool(szValue) ? 1 : 0;
        break;
      case D2Config::OPT_INT: {
        const int32_t nValue = (int32_t)strtol(szValue, nullptr, 0);
        memcpy(pField, &nValue, sizeof(nValue));  // the struct is packed: the field may be unaligned
        break;
      }
      case D2Config::OPT_STRING: {
        const int nCap = StringFieldSize(nOffset);
        strncpy(pField, szValue, (size_t)nCap - 1);
        pField[nCap - 1] = '\0';
        break;
      }
    }
}

int TypeOf(const char* szName, void*) {
    if (FindModeWord(szName) || !strcmp(szName, "fullscreen")) {
        return D2Config::OPT_BOOL;
    }
    if (!strcmp(szName, "renderer") || !strcmp(szName, "mod") || !strcmp(szName, "res")
#if defined(D2_RENDERER_GL3) && D2_RENDERER_GL3
        || !strcmp(szName, "lut") || !strcmp(szName, "hdfont") || !strcmp(szName, "hdtitlefont")
#endif
        ) {
        return D2Config::OPT_STRING;
    }
#if defined(D2_RENDERER_GL3) && D2_RENDERER_GL3
    if (!strcmp(szName, "lutstrength") || !strcmp(szName, "hdtext") || !strcmp(szName, "hdtextsize") || !strcmp(szName, "hdtexty")) {
        return D2Config::OPT_INT;
    }
#endif
    const int nIdx = FindTableIndex(szName);
    return nIdx < 0 ? (int)D2Config::OPT_UNKNOWN : (int)D2IniConfigValues[nIdx].nType;
}

void OnOption(const char* szName, const char* szValue, void* pCtx) {
    Ctx* pC = (Ctx*)pCtx;
    if (const ModeWord* pMode = FindModeWord(szName)) {
        if (D2Config::ParseBool(szValue) && pC->pMode) {
            *pC->pMode = pMode->eMode;
        }
        return;
    }
    if (!strcmp(szName, "fullscreen")) {
        gbFullscreen = D2Config::ParseBool(szValue);
        return;
    }
    if (!strcmp(szName, "renderer")) {
        D2Config::ToLowerAscii(szValue, gszRendererName, sizeof(gszRendererName));
        return;
    }
    if (!strcmp(szName, "res")) {
        // -res <width>x<height>: the size of the in-game screen (resolution mode 2).
        int nW = 0;
        int nH = 0;
        if (sscanf(szValue, "%dx%d", &nW, &nH) == 2) {
            gnCfgWidth = nW;
            gnCfgHeight = nH;
        } else {
            Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Command line: -res '%s' is not <width>x<height>", szValue);
        }
        return;
    }
#if defined(D2_RENDERER_GL3) && D2_RENDERER_GL3
    if (!strcmp(szName, "lut")) {
        strncpy(D2GL3::GetSettings().szLut, szValue, sizeof(D2GL3::GetSettings().szLut) - 1);
        return;
    }
    if (!strcmp(szName, "hdfont")) {
        strncpy(D2GL3::GetSettings().szFont, szValue, sizeof(D2GL3::GetSettings().szFont) - 1);
        return;
    }
    if (!strcmp(szName, "hdtitlefont")) {
        strncpy(D2GL3::GetSettings().szTitleFont, szValue, sizeof(D2GL3::GetSettings().szTitleFont) - 1);
        return;
    }
    if (!strcmp(szName, "hdtextsize")) {
        D2GL3::GetSettings().nHdSize = (int)strtol(szValue, nullptr, 0);
        return;
    }
    if (!strcmp(szName, "hdtexty")) {
        D2GL3::GetSettings().nHdY = (int)strtol(szValue, nullptr, 0);
        return;
    }
    if (!strcmp(szName, "hdtext")) {
        D2GL3::GetSettings().nHdText = (int)strtol(szValue, nullptr, 0);
        return;
    }
    if (!strcmp(szName, "lutstrength")) {
        D2GL3::GetSettings().nLutStrength = (int)strtol(szValue, nullptr, 0);
        return;
    }
#endif
    if (!strcmp(szName, "mod")) {
        // -mod <folder>: its archives and, with -direct, its loose files come before the install's.
        // The archives are opened with the stock ones (MPQ_LoadAllDataMpqFiles).
        Fog::Src::ArchiveFile::ARCHIVE_SetModDir(szValue);
        return;
    }
    const int nIdx = FindTableIndex(szName);
    if (nIdx >= 0) {
        StoreOption(pC->pIni, nIdx, szValue);
    }
}

void OnProblem(const char* szArg, const char* szReason, void*) {
    Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Command line: ignored '%s' (%s)", szArg, szReason);
}

#if D2_TARGET_CLIENT
bool Available(eD2RendererMode eId) {
    return D2gfx::Registry::IsAvailable(eId);
}
#endif

}  // namespace

void LoadIni(D2IniConfigStrc* pIni) {
    for (int i = 0; i < (int)_countof(D2IniConfigValues); i++) {
        const D2IniConfigValuesStrc& tOpt = D2IniConfigValues[i];
        char* szText = Storm::Source::SIni::GetAlloc(tOpt.szAppName, tOpt.szKeyName);
        if (szText && szText[0]) {
            StoreOption(pIni, i, szText);
        } else if (tOpt.nType != D2Config::OPT_STRING && tOpt.nDefaultValue) {
            char szDefault[16];
            snprintf(szDefault, sizeof(szDefault), "%d", tOpt.nDefaultValue);
            StoreOption(pIni, i, szDefault);
        }
        free(szText);
    }

#if defined(D2_RENDERER_GL3) && D2_RENDERER_GL3
    // [VIDEO] LUT and LUTSTRENGTH: the colour grading of the OpenGL renderer (docs/config.md).
    Storm::Source::SIni::GetString("VIDEO", "LUT", "", D2GL3::GetSettings().szLut, sizeof(D2GL3::GetSettings().szLut));
    Storm::Source::SIni::GetString("VIDEO", "HDFONT", "", D2GL3::GetSettings().szFont, sizeof(D2GL3::GetSettings().szFont));
    Storm::Source::SIni::GetString("VIDEO", "HDTITLEFONT", "", D2GL3::GetSettings().szTitleFont, sizeof(D2GL3::GetSettings().szTitleFont));
    char szHdNum[16];
    Storm::Source::SIni::GetString("VIDEO", "HDTEXTSIZE", "100", szHdNum, sizeof(szHdNum));
    D2GL3::GetSettings().nHdSize = (int)strtol(szHdNum, nullptr, 0);
    Storm::Source::SIni::GetString("VIDEO", "HDTEXTY", "0", szHdNum, sizeof(szHdNum));
    D2GL3::GetSettings().nHdY = (int)strtol(szHdNum, nullptr, 0);
    char szHd[16];
    Storm::Source::SIni::GetString("VIDEO", "HDTEXT", "1", szHd, sizeof(szHd));
    D2GL3::GetSettings().nHdText = (int)strtol(szHd, nullptr, 0);
    char szStrength[16];
    Storm::Source::SIni::GetString("VIDEO", "LUTSTRENGTH", "100", szStrength, sizeof(szStrength));
    D2GL3::GetSettings().nLutStrength = (int)strtol(szStrength, nullptr, 0);
#endif

    // [VIDEO] WIDTH and HEIGHT: the size of the in-game screen (docs/config.md); -res overrides them.
    char szSize[16];
    Storm::Source::SIni::GetString("VIDEO", "WIDTH", "0", szSize, sizeof(szSize));
    gnCfgWidth = (int)strtol(szSize, nullptr, 0);
    Storm::Source::SIni::GetString("VIDEO", "HEIGHT", "0", szSize, sizeof(szSize));
    gnCfgHeight = (int)strtol(szSize, nullptr, 0);

    // [VIDEO] RENDERER=<name>, the ini spelling of -renderer.
    char szRenderer[32];
    Storm::Source::SIni::GetString("VIDEO", "RENDERER", "", szRenderer, sizeof(szRenderer));
    SetRendererName(szRenderer);
}

void SplitLine(const char* szLine, const char* szArg0, D2Config::ArgList* pOut) {
    if (!D2Config::SplitCommandLine(szLine, szArg0, pOut)) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Command line too long; the rest is ignored");
    }
}

void LoadFromCommandLine(D2IniConfigStrc* pIni, int argc, char** argv, eD2ApplicationMode* pMode) {
    memset(pIni, 0, sizeof(*pIni));
    LoadIni(pIni);
    ApplyArgs(pIni, argc, argv, 1, pMode);
    ResolveRenderer(pIni);
}

void SetRendererName(const char* szName) {
    D2Config::ToLowerAscii(szName ? szName : "", gszRendererName, sizeof(gszRendererName));
}

void ApplyArgs(D2IniConfigStrc* pIni, int argc, char** argv, int nFirst, eD2ApplicationMode* pMode) {
    Ctx ctx = {pIni, pMode};
    D2Config::Handler handler = {TypeOf, OnOption, OnProblem, &ctx};
    D2Config::ParseArgs(argc, argv, nFirst, handler);
}

eD2RendererMode GetResolvedRenderer() {
    return gnResolvedRenderer;
}

#if D2_TARGET_CLIENT
eD2RendererMode ResolveRenderer(D2IniConfigStrc* pIni) {
    using namespace D2gfx::Registry;
    eD2RendererMode eWant = eD2RendererMode::None;

    // 1. -renderer= / [VIDEO] RENDERER=
    if (gszRendererName[0] && strcmp(gszRendererName, "auto")) {
        const Descriptor* pDesc = FindByName(gszRendererName);
        if (!pDesc) {
            Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Renderer '%s' is not a renderer name; choosing one", gszRendererName);
        } else if (!pDesc->fns) {
            Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Renderer '%s' is not in this build; choosing another", gszRendererName);
        } else {
            eWant = pDesc->id;
        }
    }

    // Redivivus: on Windows the OpenGL 3.3 renderer is the default, in a window or full screen, when the machine
    // can open its context; without that the software renderer (GDI, windowed) takes over.
    bool bPreferGl3 = false;
#if defined(D2_RENDERER_GL3) && D2_RENDERER_GL3
    if (eWant == eD2RendererMode::None && Available(eD2RendererMode::OpenGL)) {
      char szGlError[256] = {};
      bPreferGl3 = D2GL3::Probe(szGlError, sizeof(szGlError));
      if (!bPreferGl3) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"OpenGL 3.3 is not available (%s); using the software renderer", szGlError);
      }
    }
#endif

    // 2. the legacy flags, in the order the old selector tested them
    if (eWant == eD2RendererMode::None) {
        if (pIni->bOPENGL && Available(eD2RendererMode::OpenGL)) {
            eWant = eD2RendererMode::OpenGL;
        } else if (pIni->bWINDOW && !bPreferGl3 && Available(eD2RendererMode::Gdi)) {
            eWant = eD2RendererMode::Gdi;
        }
    }

    // 3. the default: OpenGL 3.3 where it opens, else a window if one was asked for, else what is left
    if (eWant == eD2RendererMode::None && bPreferGl3) {
        eWant = eD2RendererMode::OpenGL;
    }
    if (eWant == eD2RendererMode::None) {
        static const eD2RendererMode kWindowed[] = {eD2RendererMode::Gdi, eD2RendererMode::Software, eD2RendererMode::OpenGL};
        static const eD2RendererMode kFullscreen[] = {eD2RendererMode::Software, eD2RendererMode::OpenGL, eD2RendererMode::Gdi};
        const eD2RendererMode* pList = pIni->bWINDOW ? kWindowed : kFullscreen;
        const int nCount = pIni->bWINDOW ? (int)_countof(kWindowed) : (int)_countof(kFullscreen);
        for (int i = 0; i < nCount && eWant == eD2RendererMode::None; i++) {
            if (Available(pList[i])) {
                eWant = pList[i];
            }
        }
    }

    // Windowed or full screen: what was asked, unless the driver cannot do it.
    bool bWindowed = pIni->bWINDOW && !gbFullscreen;
    if (eWant == eD2RendererMode::Gdi) {
        bWindowed = true;  // the software renderer has no full screen
    }
    if (eWant != eD2RendererMode::None && bWindowed && !HasCap(eWant, CAP_WINDOWED)) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Renderer '%s' cannot run in a window; using full screen", Find(eWant)->name);
        bWindowed = false;
    }

    pIni->bWINDOW = bWindowed;
    gnResolvedRenderer = eWant;

    // A custom in-game screen size needs a renderer that takes its size from D2gfx (OpenGL 3.3 and GDI).
    if (gnCfgWidth || gnCfgHeight) {
        if (eWant == eD2RendererMode::OpenGL || eWant == eD2RendererMode::Gdi) {
            D2gfx::D2GFX::D2GFX_SetCustomResolution(gnCfgWidth, gnCfgHeight);
            int nW = 0;
            int nH = 0;
            D2gfx::D2GFX::D2GFX_GetWindowSizeByResolutionMode(2, &nW, &nH);
            D2Common::Drlg::DrlgRoom::SetNearRoomsScreenSize(nW, nH);
            Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"In-game screen: %dx%d", nW, nH);
        } else {
            Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"The in-game screen size needs the OpenGL renderer; using 800x600");
        }
    }
    if (eWant != eD2RendererMode::None) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"Renderer: %s (%s)", Find(eWant)->name, bWindowed ? "windowed" : "full screen");
    }
    return eWant;
}
#else
eD2RendererMode ResolveRenderer(D2IniConfigStrc*) {
    // The server renders nothing.
    gnResolvedRenderer = eD2RendererMode::None;
    return eD2RendererMode::None;
}
#endif

}  // namespace Game::Config
