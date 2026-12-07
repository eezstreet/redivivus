# D2Uni

The software renderer of the modern Mac and Linux builds (`D2_BACKEND_POSIX`), originally
reconstructed from the classic Mac PowerPC LoD 1.10b renderer. D2gfx picks it from the registry as
`software` (mode 2). One renderer table with one back end, `sdlCore.cpp` (SDL3). The classic
PowerPC DrawSprocket and QuickDraw back ends have been removed.

## The SDL3 back end (Win32Posix build)

`sdlCore.cpp` is ours: no Mac build had an SDL back end. `uniCore.cpp` dispatches to it as gnUniMode
4 (`UNIMODE_SDL`), the way the Carbon builds added CoreGraphics as 3; SetOption(8) always picks it,
since Win32Posix makes the one window full screen or not. It keeps QuickDraw's shape (the 640x480
and 800x600 buffers, the surface teardown, the 32-bit cutscene surface, the palette compare) and
presents by converting the 8-bit back buffer through the palette into an ARGB8888 streaming
texture, scaled into the client area `Win32Posix_GetViewport` gives (aspect kept, nearest), with
vsync when the settings ask. D2gfx picks it as mode 2 on the modern Mac (`D2GFX.cpp`,
`Main.cpp`); D2OpenGL takes mode 5 once it is linked in (`D2_RENDERER_OPENGL`), with `-opengl` on
the Mac and by default on Linux, where D2Uni is `-nogl` and the fallback when no OpenGL 2.1
context opens.

Every POSIX difference in the shared files is an `#if D2_BACKEND_POSIX` branch, so the PowerPC
preprocessed output is unchanged byte for byte:

|where|PowerPC|Win32Posix|
|-|-|-|
|`uniInternal.h`|the classic stub headers|`Src/uniPosix.h`: the Toolbox and RAD records the slots read, natively laid out, and the Memory Manager and block calls as inlines|
|`UniGetCel`|the 1.10 `D2GfxDataStrc`, cel in the first word|the 1.14d record's `pDC6Block`|
|the Bink player|refNum open, Sound Manager, OSEventAvail, dirty rectangles|HANDLE open, DirectSound, `SdlInputPending`, the whole frame (the 64-bit Bink keeps only the head: Width, Height, Frames, FrameNum)|
|`UniDecodeSmacker`|SmackOpen on an FSSpec|SmackOpen on the path, as Windows|
|`UniDrawString`|D2Win 1.10b font calls|the 1.14d `SetAndReturnLastFont`, `DRAW_text`, `STRING_ConvertCharToWchar`|
|SetOption 11|`gnUniContrast = nValue`|the value's low 32 bits|

Byte order: the 8-bit buffer and the palette entries are bytes; the converted frame is written as
ARGB words, which is what ARGB8888 means on either byte order. Only the Bink cutscene surface
(B, G, R, A bytes) depends on a little-endian host, and `sdlCore.cpp` asserts it.

The test, `Tests/UniSdlTest.cpp` (`ninja d2_uni_test`, headless on SDL's dummy driver; `--live`
opens a window), drives the table as D2gfx does and checks the back buffer, the screenshot slot
and the presented pixels at 1:1 and scaled.

## Names: what is attested, what is inferred

No PowerPC string names a folder, and only one D2Uni file:

|file|evidence|
|-|-|
|`Src/uniSmack.cpp`|**attested**: the `__FILE__` string `uniSmack.cpp` (1.10b `103f5614`) its functions pass to Fog's allocator and Storm's `SMemFree`, with lines 95, 112, 147 and 256|
|`Src/uniEngine.cpp`|inferred: the first object in link order (Bink player, drawing primitives)|
|`Src/uniSprite.cpp`|inferred: read last to first, its functions follow D2DDraw `ddSprite.cpp`|
|`Src/dspCore.cpp`|inferred: the code's own `DSp*:` log prefix, the Windows `<prefix>Core.cpp` pattern|
|`Src/uniCore.cpp`|inferred: the slot layer, in D2Gdi `gdiCore.cpp` order|
|`Src/qdCore.cpp`|inferred: the code's own `QD*:` log prefix|
|`Src/uniInternal.h`, `D2Uni.h`|ours|
|`Src/sdlCore.cpp`, `Src/uniPosix.h`, `Tests/UniSdlTest.cpp`|ours: the Win32Posix build's back end|

The module name follows the code's own `Uni*` log prefix (`UniDetect`, `UniPlayBinkFile`); the
Video Wizard calls it "Software". Function names with a log string of their own (`UniDetect`,
`DSpBlit`, `QDCreateContext`, ...) are evidence; the rest are slot names with the back-end prefix,
or descriptive. `DSpDeactivateSurface`, `DSpCloseContext`, `DSpSwapContext` and `DSpCreateContext`
exist only inlined but log under those names. Each function carries its address in all five
builds (`// ppc 1.10b: ...`). The evidence was in `d2-surveys/macppc/uni/` (`map.tsv`, `files.md`,
`structs.md`, `api.md`).

## Building

On the modern target `ninja d2_uni_objs` builds the shared files and `sdlCore.cpp`. Under the
Windows build the module is not compiled.
