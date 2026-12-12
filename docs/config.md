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
| `-renderer=<name>` | `[VIDEO] RENDERER` | Pick the renderer: `gdi`, `software`, `opengl`, or `auto`. |
| `-w`, `-window`, `-windowed` | `[VIDEO] WINDOW` | Run in a window. |
| `-fullscreen` | | Run full screen, over `WINDOW=1` in the ini. |
| `-opengl` | `[VIDEO] OPENGL` | Same as `-renderer=opengl`. |
| `-nofixaspect` | `[VIDEO] ASPECT` | Do not correct the aspect ratio. |
| `-per` | `[VIDEO] PERSPECTIVE` | Perspective, on a 3D renderer. |
| `-lq` | `[VIDEO] QUALITY` | Low quality. |
| `-gamma <n>` | `[VIDEO] GAMMA` | Gamma. |
| `-vsync` | `[VIDEO] VSYNC` | Wait for the vertical blank. |
| `-fr <n>` | `[VIDEO] FRAMERATE` | Frame rate cap. |
| `-hdtext <0/1>` | `[VIDEO] HDTEXT` | Draw text as smooth font glyphs instead of the original bitmap font (the layout stays the original's). Windows OpenGL renderer only. Default 1. |
| `-hdfont <file>` | `[VIDEO] HDFONT` | The font of body text (item descriptions, chat, small labels): a `.ttf`/`.otf` file read like any game file, as `data\global\fonts\<file>` from the MPQs, or from the game folder with `-direct`. Empty uses `formal436.ttf`. A font that is not found leaves that text to the original bitmap fonts. Formal436 BT and Exocet are not shipped with the game; supply your own copies. |
| `-hdtitlefont <file>` | `[VIDEO] HDTITLEFONT` | The same for titles and buttons (the larger text). Empty uses `exocet.ttf`. |
| `-res <width>x<height>` | `[VIDEO] WIDTH`, `[VIDEO] HEIGHT` | The size of the in-game screen (resolution mode 2, expansion). 800x600 or larger, any aspect ratio; unset keeps 800x600. Menus stay 800x600 and the classic 640x480 mode is unchanged. OpenGL renderer (and the GDI fallback) only. **Work in progress:** the world uses the whole screen, but the HUD is not yet re-anchored for sizes other than 800x600. |
| `-hdtextsize <percent>` | `[VIDEO] HDTEXTSIZE` | Glyph size, as a percentage of the default. Default 100. |
| `-hdtexty <pixels>` | `[VIDEO] HDTEXTY` | Moves the HD glyphs down (negative: up) against the original text line. Default 0. |
| `-lut <name>` | `[VIDEO] LUT` | Colour grading of the game world (not the UI, text or menus) by a 3D LUT in Adobe `.cube` format, read like any game file: `-lut warm` loads `data\global\lut\warm.cube` (subfolders work: `-lut colorslide/lut`) from the MPQs, or from the game folder with `-direct`. A LUT that is not found is logged and there is no grading. Sample LUTs are in `Source/D2GL3/lut`; the build copies them to `data\global\lut` beside `d2.exe`. |
| `-lutstrength <0-100>` | `[VIDEO] LUTSTRENGTH` | How far the picture moves toward the graded one; 100 is the LUT as it is. Default 100. |
| `-unlockfps <0/1>` | `[VIDEO] UNLOCKFPS` | Draw at 60 Hz instead of once per 25 Hz game tick. The game itself still runs at 25 Hz. On by default. With `VSYNC` on, the display refresh also limits the rate. |
| `-frameinterp <0/1>` | `[VIDEO] FRAMEINTERP` | With `UNLOCKFPS`, glide the camera and the player between game ticks so movement is smooth. On by default. |

### Gameplay

| Option | Ini key | Meaning |
|-|-|-|
| `-autogold <0/1>` | `[GAMEPLAY] AUTOGOLD` | Pick up gold piles you walk next to, without clicking. It sends the same pick-up request as a click, so the server still checks the distance. Does nothing while your gold is at the limit. On by default. |
| `-goldpopup <0/1>` | `[GAMEPLAY] GOLDPOPUP` | Show `+X Gold` rising from where each pile lay when it is picked up, one per pile. Not shown while a shop, stash or trade window is open. On by default. |
| `-goldsound <0/1>` | `[GAMEPLAY] GOLDSOUND` | Play a coin sound when gold is picked up. On by default. |
| `-shiftcompare <0/1>` | `[GAMEPLAY] SHIFTCOMPARE` | Hold Shift (whatever key is bound to the click modifier) over an item in your inventory, stash, cube, trade or a shop to see the item you have equipped in that slot beside it. Rings compare against the right ring; the second weapon set and the mercenary's gear are not compared. On by default. |
| `-showilvl <0/1>` | `[GAMEPLAY] SHOWILVL` | Show the item level under the name in item tooltips (the text is the `ItemLevel` key of `redivivus.tbl`). Off by default. |
| `-showsockets <0/1>` | `[GAMEPLAY] SHOWSOCKETS` | Add `[sockets/maximum]` to the name of a socketed item (for example `Short Sword [1/1]`), including the name shown on the ground. Off by default. |
| `-alwayshpmp <0/1>` | `[GAMEPLAY] ALWAYSHPMP` | Show the life and mana numbers over the orbs all the time, not only when the mouse is over them. Off by default. |

**In-game settings.** The ESC menu (Options) changes Video and Gameplay settings while playing and saves them to this ini file: Resolution (640x480, 800x600 or Custom, with typed Width and Height), Color Grading (the `gritty` LUT), VSync, Interpolate Frames (`UNLOCKFPS` and `FRAMEINTERP` together) Auto Gold Pickup, Show Item Level, Show Item Sockets and Always Show Life/Mana. Color Grading and VSync show only on the OpenGL renderer. All menu text comes from `data\local\lng\<lang>\redivivus.tbl` (keys `EscMenu*`, including `EscMenuWidth` and `EscMenuHeight`); a key missing from the table shows as its name.

### Choosing the renderer

The renderer is decided once, at start-up, in this order:

1. `-renderer=<name>` or `[VIDEO] RENDERER`, unless it is `auto` or empty.
2. The older flags: `-opengl`, and `-w` (GDI, except where OpenGL 3.3 is the default).
3. A default. On Windows that is `opengl` (the OpenGL 3.3 renderer), in a window with `-w` and otherwise in a
   borderless full-screen window, when the machine can open an OpenGL 3.3 context; if it cannot, `gdi` in a
   window. Elsewhere: `software`, then `opengl`.

A renderer this build does not contain is skipped, with a line in the log. The result then sets
`bWINDOW` and `bOPENGL` to match, so the code that still reads those flags agrees. DirectDraw, Glide and
Direct3D (ids 3, 4 and 6) were removed; asking for one of them is logged and ignored.

| Name | Id | What it is | Window |
|-|-|-|-|
| `gdi` | 1 | Windows software renderer | yes |
| `software` | 2 | D2Uni, software on SDL3 (macOS, Linux) | yes |
| `opengl` | 5 | On Windows, the Redivivus OpenGL 3.3 renderer (`Source/D2GL3`, CMake `REDIVIVUS_GL3`, on by default) | yes |

The Windows OpenGL renderer draws sprites, tiles, perspective and coloured light, HD text, an optional
world-only colour grade (`-lut`), the brightness slider and Bink cutscenes. It needs OpenGL 3.3 and reports a
missing driver in the log; `gdi` is the fallback. Full screen is a borderless window over the monitor: the game's
frame is scaled into it with its aspect kept (nearest-neighbour when it grows), and the mouse follows. The same
scaling applies to a resized `-w` window.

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
