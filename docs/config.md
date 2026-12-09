# Configuration

How the game is configured: the command line, the settings ini file, and how the renderer is
chosen. The game does not read or write the Windows registry.

## Where settings live

One ini file holds everything the game keeps between runs: the options read at start-up
(`[VIDEO]`, `[DEBUG]` ...) and the values the game saves itself (volume, gamma, the Battle.net
gateway list, the install path ...).

| Platform | File |
|-|-|
| Windows | `D2.ini` beside the executable, if that folder can be written. Otherwise `Documents\My Games\Diablo II\D2.ini`. |
| macOS | `~/Library/Application Support/Diablo II/Win32Posix.ini` |
| Linux | `$XDG_DATA_HOME/Diablo II/Win32Posix.ini` (`~/.local/share/Diablo II/Win32Posix.ini`) |

`D2_INSTALL_DIR` names another folder on macOS and Linux.

On Windows the choice is made at each start: the folder beside the executable if a file can be
opened for writing there, else the player's folder. When the fallback is used for the first time and
a `D2.ini` sits beside the executable, it is copied across, so options set by hand carry over. After
that the copy in `My Games` is the one that counts.

Values the game saves are stored one section per old registry key path, one key per value:

```ini
[Diablo II]
InstallPath=C:\Games\Diablo II\
Gamma=154

[Diablo II\VideoConfig]
DeviceName=...
dwFlags=...
GUID=hex:00112233445566778899aabbccddeeff

[Battle.net\Configuration]
...
```

Text and numbers are stored as plain text, binary data as `hex:` followed by the bytes. Delete a
line to put that setting back to its default, or the whole file to start afresh.

Settings stored by an earlier build in the registry are not imported.

## Command line

```
d2 [options]
```

An option is `-name`, `--name`, `-name=value`, `-name:value` or `-name value`.

- Names match exactly, ignoring case. `-wfoo` is not `-w`; an unknown option, a stray word or a
  missing value is written to the log and skipped.
- A value that contains a space is quoted: `-name="Mr Bones"`. A value may contain `-`. A number may
  be negative: `-seed -5`.
- A switch takes no value, but `-w=0` turns it off.
- Options override the ini file, which overrides the defaults.

After a patch the launcher restarts the game with no arguments, and the arguments of the previous
run are used again, plus `-skiptobnet`.

### Application mode

`-server`, `-multiplayer`, `-launcher` and `-expand`. The last one given wins; the default is the
launcher. (`-client` is not accepted: the client always starts from the launcher.)

### Video

| Option | Ini key | Meaning |
|-|-|-|
| `-renderer=<name>` | `[VIDEO] RENDERER` | Pick the renderer: `gdi`, `software`, `ddraw`, `glide`, `opengl`, `d3d`, or `auto`. |
| `-w`, `-window`, `-windowed` | `[VIDEO] WINDOW` | Run in a window. |
| `-fullscreen` | | Run full screen, over `WINDOW=1` in the ini. |
| `-3dfx` | `[VIDEO] 3DFX` | Same as `-renderer=glide`. |
| `-opengl` | `[VIDEO] OPENGL` | Same as `-renderer=opengl`. |
| `-d3d` | `[VIDEO] D3D` | Same as `-renderer=d3d`. |
| `-nofixaspect` | `[VIDEO] ASPECT` | Do not correct the aspect ratio. |
| `-per` | `[VIDEO] PERSPECTIVE` | Perspective, on a 3D renderer. |
| `-lq` | `[VIDEO] QUALITY` | Low quality. |
| `-gamma <n>` | `[VIDEO] GAMMA` | Gamma. |
| `-vsync` | `[VIDEO] VSYNC` | Wait for the vertical blank. |
| `-fr <n>` | `[VIDEO] FRAMERATE` | Frame rate cap. |
| `-unlockfps <0/1>` | `[VIDEO] UNLOCKFPS` | Draw at 60 Hz instead of once per 25 Hz game tick. The game itself still runs at 25 Hz. On by default. With `VSYNC` on, the display refresh also limits the rate. |
| `-frameinterp <0/1>` | `[VIDEO] FRAMEINTERP` | With `UNLOCKFPS`, glide the camera and the player between game ticks so movement is smooth. On by default. |

### Gameplay

| Option | Ini key | Meaning |
|-|-|-|
| `-autogold <0/1>` | `[GAMEPLAY] AUTOGOLD` | Pick up gold piles you walk next to, without clicking. It sends the same pick-up request as a click, so the server still checks the distance. Does nothing while your gold is at the limit. On by default. |
| `-goldpopup <0/1>` | `[GAMEPLAY] GOLDPOPUP` | Show `+X Gold` rising from where each pile lay when it is picked up, one per pile. Not shown while a shop, stash or trade window is open. On by default. |
| `-goldsound <0/1>` | `[GAMEPLAY] GOLDSOUND` | Play a coin sound when gold is picked up. On by default. |
| `-shiftcompare <0/1>` | `[GAMEPLAY] SHIFTCOMPARE` | Hold Shift (whatever key is bound to the click modifier) over an item in your inventory, stash, cube, trade or a shop to see the item you have equipped in that slot beside it. Rings compare against the right ring; the second weapon set and the mercenary's gear are not compared. On by default. |

### Choosing the renderer

The renderer is decided once, at start-up, in this order:

1. `-renderer=<name>` or `[VIDEO] RENDERER`, unless it is `auto` or empty.
2. The older flags, in their old order: `-opengl`, `-3dfx`, `-w`, `-d3d`.
3. A default: a window (`gdi`, then `software`, then `opengl`) when one was asked for, otherwise
   `d3d`, then `ddraw`, then `software`, then `opengl`.

A renderer this build does not contain is skipped, with a line in the log. The result then sets
`bWINDOW`, `b3DFX`, `bOPENGL` and `bD3D` to match, so the code that still reads those flags agrees.

| Name | Id | What it is | Window |
|-|-|-|-|
| `gdi` | 1 | Windows software renderer | yes |
| `software` | 2 | D2Uni, software on SDL3 (macOS, Linux) | yes |
| `ddraw` | 3 | DirectDraw | no |
| `glide` | 4 | 3dfx Glide | no |
| `opengl` | 5 | D2OpenGL | yes |
| `d3d` | 6 | Direct3D | no |

A renderer marked "no" under Window runs full screen: with `-w` the game says so in the log and goes
full screen. Ask for `gdi` to get a window on Windows.

The list is in `Source/D2gfx/Src/RendererRegistry.cpp`; the decision is
`Game::Config::ResolveRenderer` in `Source/Game/GameConfig.cpp`.

### Other options

Each option has an ini section and key as well (`[NETWORK] SERVERIP=...`). A switch is on or off;
the others take a value, a number or text (text is cut at 23 characters).

| Section | Options (ini key) |
|-|-|
| `[NETWORK]` | `-s <ip>` (SERVERIP), `-bn <ip>` (BATTLENETIP), `-mcpip <ip>` (MCPIP), `-gametype <n>` (GAMETYPE), `-arena <n>` (ARENA), `-joinid <n>` (JOINID), `-gamename <text>` (GAMENAME), `-comint <n>` (COMINT), `-skiptobnet` (SKIPTOBNET), `-openc` (OPENC), `-nopk` (NOPK) |
| `[CHARACTER]` | `-name <text>` (NAME), `-realm <text>` (REALM), `-ctemp <n>` (CTEMP), `-i` (INVINCIBLE), `-ama` (AMAZON), `-pal` (PALADIN), `-sor` (SORCERESS), `-nec` (NECROMANCER), `-bar` (BARBARIAN) |
| `[MONSTER]` | `-nm` (NOMONSTERS), `-m <n>` (MONSTERCLASS), `-minfo` (MONSTERINFO), `-md <n>` (MONSTERDEBUG) |
| `[ITEM]` | `-rare` (RARE), `-unique` (UNIQUE) |
| `[INTERFACE]` | `-act <n>` (ACT) |
| `[FILEIO]` | `-npl` (NOPREDLOAD), `-direct` (DIRECT), `-lem` (LOWEND), `-nocompress` (NOCOMPRESS) |
| `[DEBUG]` | `-crash` (CRASHAPP), `-log` (LOG), `-msglog` (MSGLOG), `-safe` (SAFEMODE), `-nosave` (NOSAVE), `-seed <n>` (SEED), `-cheats` (CHEATS), `-teen` (TEEN), `-ns` and `-nosound` (NOSOUND), `-sndbkg` (SOUNDBKG), `-questall` (QuEsTs) |
| `[TXT]`, `[BUILD]` | `-txt` (TXT), `-build` (BUILD) |

The authoritative list is `D2IniConfigValues` in `Source/Game/GameConfig.cpp`. Two options are read from
the process's own command line by the renderers, not by this parser: `-nogl` (D2Uni instead of
OpenGL, Linux) and `-scale` (picture scaling, macOS and Linux).

## In the source

| What | Where |
|-|-|
| Split, join and walk arguments (no game code) | `Redivivus/Config/d2_cmdline.*`, tested by `cmdline_test` |
| The option table, ini load, apply options to the config struct, choose the renderer | `Source/Game/GameConfig.*` |
| Renderer list and capabilities (the one place; `D2GFX_GetRendererMode()` is the one mode) | `Source/D2gfx/Src/RendererRegistry.*` |
| Process entry and what each platform does before the config is read | `Source/Game/Platform.h`; `Source/Game/Platform/Win32/Win32Entry.cpp`, `Platform/Posix/PosixEntry.cpp` |
| Where the settings file is | `Redivivus/Config/d2_settings_path_win32.cpp`, `_posix.cpp` |
| Reading and writing any .ini file (typed get/set, hex blobs), for every module | `Source/Storm/Source/SIni.*` |
| The settings store behind the old registry calls | `Source/Storm/Source/SReg.cpp`, on SIni |

`cmdline_test` is built with `cmake --build <build> --target cmdline_test`; run it, and exit status 0
means every check passed.
