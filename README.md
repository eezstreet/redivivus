# Redivivus

[![Discord](https://img.shields.io/badge/Discord-join%20the%20chat-5865F2?logo=discord&logoColor=white)](https://discord.gg/MHK2Dg9)
[![redivivus.app](https://img.shields.io/badge/redivivus.app-site-8f2b2b)](https://redivivus.app)

Diablo II: Lord of Destruction 1.14d, reverse-engineered into C++ that builds and runs.

At this commit (Ghidra database v2139):

- Builds strict (`-std=c++17`, no `-fpermissive`) and links with no undefined symbol.
- Single player works. A full playthrough has been completed on the Visual C++ 2005 build.
- A 64-bit build links (mingw x86-64, strict); its dedicated server loads the game data and shuts down cleanly under Wine. 7 pointer-width casts left, from 7,955.
- The game server is also a library with a C API (`redivivus_server`, [docs/server-api.md](docs/server-api.md)): a host brings its own realm through callbacks. Built for Linux, macOS and Windows (mingw); the Linux tarball ships the header, the libraries and a pkg-config file.

The names, types and structure layouts are reconstructions from the Ghidra databases; the function
bodies are maintained in this tree. How the tree is laid out: [docs/layout.md](docs/layout.md).
How it came about: [redivivus.app/about](https://redivivus.app/about).

Redivivus is a single-player project, made to study and preserve the game. Online play on
Battle.net is outside its scope.

## Build and run

You need your own Diablo II: Lord of Destruction 1.14 installation; this repository holds no game data.
Build steps per platform, and with the original compilers: [docs/building.md](docs/building.md).
Copy `d2.exe` next to `Game.exe` in your Diablo II folder and run `d2.exe -w`.

It can still crash, rarely. A crash writes a report with a stack trace next to the executable
([docs/crash-reports.md](docs/crash-reports.md)); please attach it to an [issue](https://github.com/jaenster/redivivus/issues).

## Build targets

|Build|For|Status|
|-|-|-|
|Windows i686, mingw|`d2.exe`, the game|builds strict and runs|
|Windows x86-64, mingw|pointer-width work|links, dedicated server runs under Wine|
|Visual Studio 2022 / 2026|debugging in the IDE|builds, x86 and x64|
|Original Mac i386 (clang 4.2.5)|instruction-matching the Mac-only code|compiles, does not link or run|
|macOS arm64, `Diablo II.app`|running the game on a current Mac|reaches Act 1, SDL3, `-opengl` optional|

Toolchains, commands and targets per build: [docs/build-targets.md](docs/build-targets.md).

## Contributing
Fixes are welcome as pull requests, one logical change per commit. See [CONTRIBUTING.md](CONTRIBUTING.md).
databases and applied with you as the git author. The rules, the tools and which door a finding takes:
[CONTRIBUTING.md](CONTRIBUTING.md).

## Credits

- Much of the 1.14d reverse-engineering comes from [blizzhackers](https://blizzhackers.dev),
  dzik in particular.
- [D2MOO](https://github.com/ThePhrozenKeep/D2MOO) supplied many of the structure layouts
  this work started from in 2021, though it went another direction since.

## License

MIT, see [LICENSE](LICENSE). Vendored code keeps its own license: `3rdparty/libbacktrace/`.

The `.cpp.map` files map every function and line back to its address in 1.14d `Game.exe`. They
are part of this work under the same license: if you use them, credit Redivivus and link here.

Diablo and Blizzard Entertainment are trademarks of Blizzard Entertainment, Inc. This
project is not affiliated with or endorsed by Blizzard.
