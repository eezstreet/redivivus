# StormMac

`Win32Posix/` is the Win32 layer of the modern Mac and Linux builds (`D2_BACKEND_POSIX`): the
Win32 types, kernel, memory, file and shell calls the shared code expects, on POSIX and SDL3.
It is built by `cmake/mac-modern.cmake` and `cmake/linux-modern.cmake`; on Windows, windows.h
provides all of it.

The classic Carbon/PowerPC layer that used to live beside it (`D2_MAC_CARBON`, Win32Mac,
StormMac's `SOURCE/`, MacShell) has been removed.

Platform macros (`d2_platform.h`, `D2Arch.h`): `D2_OS_MAC` is macOS behaviour (paths, Cmd key,
bundle); `D2_BACKEND_POSIX` is the Win32Posix layer; on Windows neither is defined.
