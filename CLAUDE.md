# Conventions for this repo

New code must look like the original Diablo II codebase it sits in. Mirror what is already there.

- **No `std::` at all.** No `std::vector`, `std::string`, `std::function`, `std::deque`, `std::array`, `std::map`, `std::move`, and so on. Use fixed-size arrays with a count (`aFoo[kMaxFoo]`, `nNumFoo`), `char` buffers with `snprintf`/`strncpy`, and function pointers with an argument (`typedef ... (*fpFoo)(...)`) instead of lambdas. When memory must be dynamic, use the game's allocators (`Fog::Memory::Alloc*`, the `D2_ALLOC_*_AT` macros), as the surrounding code does.
- **No anonymous namespaces, ever.** File-private functions and data are `static`, like the original sources.
- No classes with virtuals or templates for game logic. Use plain `struct`s (names `D2FooStrc`), free functions, tables of function pointers, and the named namespaces already used (`D2Client::Draw::...`, `D2Game::...`, `D2Common::...`).
- Hungarian naming: `n` int, `dw` unsigned, `b` bool, `p` pointer, `sz` C string, `a` array, `g` global, `e` enum value, `fp` function pointer, `s` struct value. Struct types `D2...Strc`, enums `eD2...`.
- Match the file's existing line endings (most files are CRLF) and comment style.
- Keep standalone, game-independent code (like `Source/D2Common/Quests/Core`) to the same rules; it must still compile without the game's libraries so it can be unit tested.
