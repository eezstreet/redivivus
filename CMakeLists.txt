# Redivivus - Diablo II 1.14d Game.exe recovered as source that builds.
#
#   cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
#   cmake --build build -j
#
# Produces build/d2.exe, the same executable recon/runs/link.sh links: every
# translation unit compiled with the same flags, the hand-written assembly
# support, and import libraries for the three licensed DLLs Game.exe used but did
# not contain.
#
# The tree is one library per module (project.json "modules", read through the
# generated Source/modules.cmake): each Blizzard module under Source/<Module>/ (Storm
# too), crashy under 3rdparty/, the shared headers in Source/D2Headers/, and the
# project's own support code in Redivivus/. The executable links every library
# whole, in the 1.14d link order. A wrong-direction include between modules is
# reported in build/module-gates.tsv; in a module marked strict it is an error.
#
# The target is 32-bit Windows and the code assumes the MSVC x86 ABI. The
# reference compiler is a mingw-w64 i686 g++ (native or cross); Visual Studio
# 2026/2022 (cl or clang-cl, x86 and x64) builds the same tree for debugging,
# through CMakePresets.json (docs/building-msvc.md).

cmake_minimum_required(VERSION 3.24)
project(Redivivus LANGUAGES C CXX)
# GNU assembly (Redivivus/d2_link_support.s); an MSVC build defines its one symbol in C++.
if(NOT MSVC)
    enable_language(ASM)
endif()

# macOS: the native build, cmake/mac-modern.cmake (toolchain cmake/mac-appleclang.cmake).
if(APPLE)
    include("${CMAKE_SOURCE_DIR}/cmake/mac-modern.cmake")
    return()
endif()
# The native Linux build (toolchain cmake/linux-clang.cmake) is cmake/linux-modern.cmake.
if(D2_LINUX_MODERN)
    include("${CMAKE_SOURCE_DIR}/cmake/linux-modern.cmake")
    return()
endif()

if(NOT WIN32 OR NOT (CMAKE_SIZEOF_VOID_P EQUAL 4 OR CMAKE_SIZEOF_VOID_P EQUAL 8))
    message(FATAL_ERROR "Redivivus targets 32-bit Windows. Configure with "
        "-DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake (or a native i686 mingw-w64 g++).")
endif()
# The 64-bit build (cmake/mingw-x86_64.cmake) is an experiment beside the target:
# it selects the shims in Redivivus/x64/ in place of the three licensed 32-bit DLLs
# and leaves the 32-bit build untouched. Nothing in it is a release.
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(D2_ARCH_X64 ON)
    message(STATUS "64-bit build: Bink, Smacker and IJL come from Redivivus/x64/ (FFmpeg at run time)")
else()
    set(D2_ARCH_X64 OFF)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# link.sh builds unoptimised with debug info, and the fault handler's RVAs are
# turned back into file:line with addr2line - so that is the default here too.
# An optimising build type changes code generation of decompiled code that may
# lean on undefined behaviour; treat one as an experiment, not a release.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "" CACHE STRING "Empty = link.sh flags (-g, no -O)" FORCE)
endif()

option(REDIVIVUS_MODULE_LIBRARIES
    "One static library per module, linked whole in the original order. OFF compiles the tree into the executable directly." ON)
option(REDIVIVUS_PERMISSIVE
    "Add -fpermissive. Opt-in only: the gate is that every TU compiles strict." OFF)
option(REDIVIVUS_DEV
    "Development build: per-call tracing and the in-process control channel, which listens on an unauthenticated TCP port." OFF)
option(REDIVIVUS_LOUD
    "Loud build: 0xFE-filled locals, stack canaries, array index checks and guard zones between globals that report at the defect (Redivivus/d2_loud.cpp). Not for release." OFF)
option(REDIVIVUS_LOUD_STACK_PROTECTOR
    "With REDIVIVUS_LOUD: also -fstack-protector-strong (fatal on a smashed canary). OFF gives the playable loud build." ON)
option(REDIVIVUS_GL3
    "Windows client: link the Redivivus OpenGL 3.3 renderer (Source/D2GL3) as video mode 5 (-renderer=opengl), defining D2_RENDERER_GL3=1." ON)
option(REDIVIVUS_X64_LOWMEM_SMOKE
    "64-bit smoke test only: link d2 and d2host without large-address awareness, high-entropy VA or ASLR at a low image base, so every address stays below 2 GB and a pointer the code still truncates to 32 bits survives. Never a release setting." OFF)
option(REDIVIVUS_SERVER
    "Build the dedicated server (d2host.exe) from the server modules, every unit compiled with D2_TARGET_SERVER=1. The game executable leaves the default target in such a build directory." OFF)

set(D2_ROOT "${CMAKE_SOURCE_DIR}")
set(D2_SUPPORT "${D2_ROOT}/Redivivus")
set(D2_PLATFORM_HEADER "${D2_ROOT}/Source/D2Headers/d2_platform.h")
include("${D2_ROOT}/Source/modules.cmake")
# The module table is project.json "modules"; modules.cmake is generated from it.
include("${D2_ROOT}/cmake/check-modules.cmake")
d2_check_modules("${D2_ROOT}/project.json")

# ---------------------------------------------------------------------------
# Sources. Globbed, not listed: the generator adds and removes files on every
# regen, and a hand list goes stale. CONFIGURE_DEPENDS re-globs on each build.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE D2_SOURCES CONFIGURE_DEPENDS
    LIST_DIRECTORIES false
    "${D2_ROOT}/Source/*.cpp"
    "${D2_ROOT}/3rdparty/*.cpp"
    "${D2_ROOT}/Redivivus/*.cpp"
    "${D2_ROOT}/Redivivus/*.s")
file(GLOB D2_ROOT_SOURCES CONFIGURE_DEPENDS LIST_DIRECTORIES false "${D2_ROOT}/*.cpp")
list(APPEND D2_SOURCES ${D2_ROOT_SOURCES})
file(GLOB_RECURSE D2_HEADERS CONFIGURE_DEPENDS
    LIST_DIRECTORIES false
    "${D2_ROOT}/Source/*.h"
    "${D2_ROOT}/3rdparty/*.h"
    "${D2_ROOT}/Redivivus/*.h")
foreach(list D2_SOURCES D2_HEADERS)
    # Vendored C library, built as its own target below; its headers (config.h,
    # internal.h) must not land on the game's include path.
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/3rdparty/libbacktrace/")
    # Dear ImGui (the cheat menu), built as the static library "imgui" below; it takes no part in the game's flags.
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/3rdparty/imgui/")
    # Mac link dependencies (zlib, blast, the link stubs): built by the Mac and Linux builds only,
    # and the modern build's (modernstubs) by cmake/mac-modern.cmake only.
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/3rdparty/(zlib|blast|modernstubs)/")
    # The command-line core's unit test has a main(); it is a target of its own (cmdline_test).
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/Redivivus/Config/tests/")
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/Source/D2GL3/Core/tests/")
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/Source/D2Common/Quests/Core/tests/")
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/Source/D2Common/Skills/Core/tests/")
    # The settings-file handler for the Win32Posix builds; this build has d2_settings_path_win32.cpp.
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/Redivivus/Config/d2_settings_path_posix[.]cpp$")
    # The process entry of the Win32Posix builds; this build has Platform/Win32.
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/Source/Game/Platform/Posix/")
    list(FILTER ${list} EXCLUDE REGEX "/node_modules/")
    list(FILTER ${list} EXCLUDE REGEX "^${CMAKE_BINARY_DIR}/")
    # The 64-bit shims are their own target below, never part of the Redivivus module.
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/Redivivus/x64/")
    # The dedicated-server host (Redivivus/Server) is its own executable below.
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/Redivivus/Server/")
    # StormMac is the Win32Posix layer of the Mac and Linux builds, and D2Uni is the
    # software renderer of those builds. Neither belongs to this build. Their directories stay
    # off the include path too: they include by tree-relative path, and their globals.h would shadow.
    list(FILTER ${list} EXCLUDE REGEX "^${D2_ROOT}/Source/(StormMac|D2Uni)/")
endforeach()
if(D2_ARCH_X64 OR MSVC)
    # GNU i686 assembly: the stub the 64-bit build defines in C++ instead
    # (Redivivus/x64/d2_crt_x64.cpp), and an MSVC build in d2_crt_impl.cpp.
    list(FILTER D2_SOURCES EXCLUDE REGEX "/Redivivus/d2_link_support\\.s$")
endif()
list(SORT D2_SOURCES)

if(NOT REDIVIVUS_DEV)
    list(REMOVE_ITEM D2_SOURCES "${D2_SUPPORT}/d2_control.cpp")
endif()
if(NOT REDIVIVUS_LOUD)
    list(REMOVE_ITEM D2_SOURCES "${D2_SUPPORT}/d2_loud.cpp")
endif()

# Headers are included by tree-relative path ("Source/D2Game/Unit/SUNITNPC.h"),
# with a handful by bare name from their own directory. link.sh puts every
# directory on the include path; the ones that hold headers are the ones that matter.
set(D2_INCLUDE_DIRS "${D2_ROOT}")
foreach(h IN LISTS D2_HEADERS)
    get_filename_component(dir "${h}" DIRECTORY)
    list(APPEND D2_INCLUDE_DIRS "${dir}")
endforeach()
list(REMOVE_DUPLICATES D2_INCLUDE_DIRS)

# ---------------------------------------------------------------------------
# Compile flags - identical to link.sh, shared by every library.
#   -w               warnings off, so real type holes surface as errors
#   -fms-extensions  the decompilation's MSVC-isms
#   -include ...     d2_platform.h carries the MSVC ABI model; Redivivus/d2_hand.h
#                    the hand-written declarations. Few TUs include them, so
#                    both are forced in ahead of every source.
# SHELL: keeps each -include paired with its file; CMake de-duplicates plain
# repeated options, which would orphan the second header.
# The macro prefix map makes __FILE__ tree-relative, as it is when link.sh
# compiles from inside the tree; debug info keeps absolute paths for addr2line.
# -fwrapv: signed overflow wraps. VC8 never exploits signed-overflow UB, so the
# original's arithmetic wraps wherever it overflows; GCC without it may assume the
# overflow away (SEVT_NextPowerOf2 folded its loop that way).
# ---------------------------------------------------------------------------
set(CXX_ONLY "$<COMPILE_LANGUAGE:CXX>")
add_library(d2_flags INTERFACE)
target_compile_features(d2_flags INTERFACE cxx_std_17)
target_include_directories(d2_flags INTERFACE ${D2_INCLUDE_DIRS})
if(MSVC)
    include("${D2_ROOT}/cmake/msvc.cmake")
else()
    target_compile_options(d2_flags INTERFACE
        "$<${CXX_ONLY}:-g;-w;-fms-extensions;-fwrapv>"
        "$<${CXX_ONLY}:SHELL:-include ${D2_PLATFORM_HEADER}>"
        "$<${CXX_ONLY}:-fmacro-prefix-map=${D2_ROOT}/=>")
    if(EXISTS "${D2_SUPPORT}/d2_hand.h")
        target_compile_options(d2_flags INTERFACE
            "$<${CXX_ONLY}:SHELL:-include ${D2_SUPPORT}/d2_hand.h>")
    endif()
    if(REDIVIVUS_PERMISSIVE)
        target_compile_options(d2_flags INTERFACE "$<${CXX_ONLY}:-fpermissive>")
    endif()
endif()
if(REDIVIVUS_DEV)
    target_compile_definitions(d2_flags INTERFACE REDIVIVUS_DEV)
endif()
# The target axes (Source/D2Headers/D2Arch.h), from the toolchain: the operating system,
# the architecture, and the product. Exactly one of D2_TARGET_CLIENT and D2_TARGET_SERVER
# is defined; REDIVIVUS_SERVER (below) selects the server.
target_compile_definitions(d2_flags INTERFACE D2_OS_WIN=1)
if(D2_ARCH_X64)
    target_compile_definitions(d2_flags INTERFACE D2_ARCH_X64=1)
else()
    target_compile_definitions(d2_flags INTERFACE D2_ARCH_X86=1)
endif()
if(NOT REDIVIVUS_SERVER)
    target_compile_definitions(d2_flags INTERFACE D2_TARGET_CLIENT=1)
endif()
# Optional renderers, each a positive flag. The server renders nothing.
if(REDIVIVUS_GL3 AND WIN32 AND NOT REDIVIVUS_SERVER)
    target_compile_definitions(d2_flags INTERFACE D2_RENDERER_GL3=1)
    # Dear ImGui for the cheat menu: its own library (the game's forced includes and flags do not apply), its
    # headers on every module's include path.
    add_library(imgui STATIC
        "${D2_ROOT}/3rdparty/imgui/imgui.cpp"
        "${D2_ROOT}/3rdparty/imgui/imgui_draw.cpp"
        "${D2_ROOT}/3rdparty/imgui/imgui_tables.cpp"
        "${D2_ROOT}/3rdparty/imgui/imgui_widgets.cpp"
        "${D2_ROOT}/3rdparty/imgui/imgui_impl_win32.cpp"
        "${D2_ROOT}/3rdparty/imgui/imgui_impl_opengl3.cpp")
    target_include_directories(imgui PUBLIC "${D2_ROOT}/3rdparty/imgui")
    target_compile_definitions(imgui PRIVATE IMGUI_IMPL_WIN32_DISABLE_GAMEPAD)
    target_compile_features(imgui PRIVATE cxx_std_17)
    target_include_directories(d2_flags INTERFACE "${D2_ROOT}/3rdparty/imgui")
endif()
# The loud build: every game TU gets the checks, the code that reports them does
# not - a bounds check inside its own handler would recurse, and the crash report
# must keep working on a smashed stack. See docs/runtime-testing.md, "The loud build".
if(REDIVIVUS_LOUD)
    # REDIVIVUS_LOUD_STACK_PROTECTOR=OFF is the playable variant: the two non-fatal checks
    # without the canaries, whose slot sort breaks a frame run Ghidra still splits.
    if(REDIVIVUS_LOUD_STACK_PROTECTOR)
        set(D2_LOUD_FLAGS
            -ftrivial-auto-var-init=pattern -fstack-protector-strong -fsanitize=bounds-strict)
    else()
        set(D2_LOUD_FLAGS -ftrivial-auto-var-init=pattern -fsanitize=bounds-strict)
    endif()
    # Guard zones between globals (D2_GLOBAL_GUARD in d2_platform.h): definitions keep
    # source order, and an all-zero initializer stays in .data beside its guard.
    list(APPEND D2_LOUD_FLAGS -DREDIVIVUS_LOUD_GUARDS -fno-toplevel-reorder -fno-zero-initialized-in-bss)
    foreach(src IN LISTS D2_SOURCES)
        if(src MATCHES "\\.cpp$" AND NOT src MATCHES "/Redivivus/d2_(loud|crash)\\.cpp$")
            set_property(SOURCE "${src}" APPEND PROPERTY COMPILE_OPTIONS ${D2_LOUD_FLAGS})
        endif()
    endforeach()
endif()

# ---------------------------------------------------------------------------
# The modules. Each library compiles with D2_MODULE_<itself>, D2_SEES_<m> for
# every module its dependencies let it include and D2_LOADS_<m> for each module it
# loads; the generated headers check D2_SEES_<m> (an error only where
# D2_MODULE_STRICT is set) and compile a declaration no other module uses only
# inside its own module. A module's interface is its public header
# (D2_MODULE_<m>_PUBLIC): another module's internal header is an error in a strict
# module too. Each library links the modules it imports. Source/globals/ and any
# other unowned unit are the shared remainder (d2_root), which sees every module.
# ---------------------------------------------------------------------------
set(D2_MODULE_LIBRARIES_LINKED)
set(D2_UNCLAIMED ${D2_SOURCES})
set(D2_UNCLAIMED_HEADERS ${D2_HEADERS})
set(D2_ALL_MODULE_DEFS D2_MODULE_LIBRARIES)
foreach(m IN LISTS D2_MODULES)
    list(APPEND D2_ALL_MODULE_DEFS D2_MODULE_${m} D2_SEES_${m} D2_LOADS_${m})
endforeach()

if(REDIVIVUS_MODULE_LIBRARIES)
    foreach(m IN LISTS D2_MODULES)
        set(dir "${D2_ROOT}/${D2_MODULE_${m}_DIR}")
        if(D2_MODULE_${m}_KIND STREQUAL "headers-only")
            add_library(${m} INTERFACE)
            continue()
        endif()
        if(m STREQUAL "libbacktrace")
            continue()
        endif()
        set(srcs ${D2_UNCLAIMED})
        list(FILTER srcs INCLUDE REGEX "^${dir}/")
        # Its units in the 1.14d link's order (D2_MODULE_<m>_UNITS, project.json
        # "unitOrder"), any unit the list does not name after them in path order: the
        # archive's members follow the list, and the executable links them whole in
        # member order.
        if(D2_MODULE_${m}_UNITS)
            set(ordered)
            foreach(u IN LISTS D2_MODULE_${m}_UNITS)
                if("${D2_ROOT}/${u}" IN_LIST srcs)
                    list(APPEND ordered "${D2_ROOT}/${u}")
                endif()
            endforeach()
            if(ordered)
                list(REMOVE_ITEM srcs ${ordered})
            endif()
            set(srcs ${ordered} ${srcs})
        endif()
        if(D2_MODULE_${m}_DATA AND EXISTS "${D2_ROOT}/${D2_MODULE_${m}_DATA}")
            list(APPEND srcs "${D2_ROOT}/${D2_MODULE_${m}_DATA}")
        endif()
        if(NOT srcs)
            continue()
        endif()
        list(REMOVE_ITEM D2_UNCLAIMED ${srcs})
        add_library(${m} STATIC ${srcs})
        # The module's headers, so they show in the Visual Studio Solution Explorer filters.
        # Headers are not compiled; they only ride along as sources of the target.
        set(_hdrs ${D2_UNCLAIMED_HEADERS})
        list(FILTER _hdrs INCLUDE REGEX "^${dir}/")
        if(_hdrs)
            target_sources(${m} PRIVATE ${_hdrs})
            source_group(TREE "${dir}" FILES ${_hdrs})
            list(REMOVE_ITEM D2_UNCLAIMED_HEADERS ${_hdrs})
        endif()
        # Visual Studio filters: the module's folders, not one flat list of its files.
        set(_grouped ${srcs})
        list(FILTER _grouped INCLUDE REGEX "^${dir}/")
        source_group(TREE "${dir}" FILES ${_grouped})
        set(_ungrouped ${srcs})
        list(REMOVE_ITEM _ungrouped ${_grouped})
        if(_ungrouped)
            source_group("globals" FILES ${_ungrouped})
        endif()
        target_link_libraries(${m} PRIVATE d2_flags)
        if(D2_MODULE_${m}_KIND STREQUAL "ours")
            target_compile_definitions(${m} PRIVATE ${D2_ALL_MODULE_DEFS})
        else()
            set(defs D2_MODULE_LIBRARIES D2_MODULE_${m})
            foreach(s IN LISTS D2_MODULE_${m}_SEES)
                list(APPEND defs D2_SEES_${s})
            endforeach()
            foreach(l IN LISTS D2_MODULE_${m}_LOADS)
                list(APPEND defs D2_LOADS_${l})
            endforeach()
            if(D2_MODULE_${m}_STRICT)
                list(APPEND defs D2_MODULE_STRICT)
            endif()
            target_compile_definitions(${m} PRIVATE ${defs})
        endif()
        set_target_properties(${m} PROPERTIES
            D2_DEPENDS "${D2_MODULE_${m}_DEPENDS}" D2_KIND "${D2_MODULE_${m}_KIND}")
        # The library's interface: its public header, the one header another module includes.
        if(D2_MODULE_${m}_PUBLIC AND EXISTS "${D2_ROOT}/${D2_MODULE_${m}_PUBLIC}")
            target_sources(${m} INTERFACE FILE_SET HEADERS BASE_DIRS "${D2_ROOT}"
                FILES "${D2_ROOT}/${D2_MODULE_${m}_PUBLIC}")
        endif()
        list(APPEND D2_MODULE_LIBRARIES_LINKED ${m})
    endforeach()
    # Each library depends on the modules it imports (the 1.13d import tables) and takes
    # their interface. Not as a link item: a link dependency makes CMake put the imported
    # library after its users on the executable's line, and the executable links the
    # libraries in the 1.14d order, which decides the COMDAT copy the linker keeps.
    foreach(m IN LISTS D2_MODULE_LIBRARIES_LINKED)
        foreach(i IN LISTS D2_MODULE_${m}_IMPORTS)
            if(TARGET ${i} AND i IN_LIST D2_MODULE_LIBRARIES_LINKED)
                if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.27)
                    target_link_libraries(${m} PUBLIC "$<COMPILE_ONLY:${i}>")
                endif()
                add_dependencies(${m} ${i})
            endif()
        endforeach()
        set_property(TARGET ${m} PROPERTY D2_IMPORTS "${D2_MODULE_${m}_IMPORTS}")
    endforeach()
    # What no module owns: globals.cpp and any root unit.
    if(D2_UNCLAIMED)
        add_library(d2_root STATIC ${D2_UNCLAIMED} ${D2_UNCLAIMED_HEADERS})
        source_group(TREE "${D2_ROOT}" FILES ${D2_UNCLAIMED} ${D2_UNCLAIMED_HEADERS})
        target_link_libraries(d2_root PRIVATE d2_flags)
        target_compile_definitions(d2_root PRIVATE ${D2_ALL_MODULE_DEFS})
        list(APPEND D2_MODULE_LIBRARIES_LINKED d2_root)
    endif()
    file(WRITE "${CMAKE_BINARY_DIR}/d2_link_anchor.cpp" "")
    add_executable(d2 "${CMAKE_BINARY_DIR}/d2_link_anchor.cpp")
    foreach(lib IN LISTS D2_MODULE_LIBRARIES_LINKED)
        target_link_libraries(d2 PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,${lib}>")
    endforeach()
else()
    set(_d2_units ${D2_SOURCES})
    add_executable(d2 ${_d2_units} ${D2_HEADERS})
    source_group(TREE "${D2_ROOT}" FILES ${_d2_units} ${D2_HEADERS})
    target_link_libraries(d2 PRIVATE d2_flags)
endif()

# The colour grading LUTs of the Windows OpenGL renderer: -lut <name> loads data/global/lut/<name>.cube from the game folder (-direct) or the MPQs.
if(REDIVIVUS_GL3 AND WIN32 AND NOT REDIVIVUS_SERVER)
    target_link_libraries(d2 PRIVATE imgui)  # the cheat menu's Dear ImGui
    add_custom_command(TARGET d2 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${D2_ROOT}/Source/D2GL3/lut" "$<TARGET_FILE_DIR:d2>/data/global/lut")
    # The loose game data of this project (data/global/excel, data/local/lng/.../redivivus.tbl, ...), found beside d2.exe with -direct (for debugging).
    # A separate always-run target rather than a POST_BUILD of d2: a POST_BUILD only runs when d2 relinks, so data-only edits (excel, ds1) were not copied.
    add_custom_target(d2_data ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${D2_ROOT}/data" "$<TARGET_FILE_DIR:d2>/data")
    add_dependencies(d2 d2_data)
    # HD text fonts, if the developer has put any in Source/D2GL3/fonts (they are not in the repository).
    add_custom_command(TARGET d2 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${D2_ROOT}/Source/D2GL3/fonts" "$<TARGET_FILE_DIR:d2>/data/global/fonts")
endif()

# ---------------------------------------------------------------------------
# The module gate report: every include of a module the includer may not see,
# per module pair (build/module-gates.tsv, per module module-gates-summary.tsv).
# Report only, except for a module marked strict in the module table.
# ---------------------------------------------------------------------------
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${D2_ROOT}/Source/modules.cmake")
if(EXISTS "${D2_ROOT}/project.json")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${D2_ROOT}/project.json")
endif()
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/module-gates.tsv" "${CMAKE_BINARY_DIR}/module-gates-summary.tsv"
    COMMAND "${CMAKE_COMMAND}" -DROOT=${D2_ROOT} -DOUT=${CMAKE_BINARY_DIR} -P "${D2_ROOT}/cmake/module-gates.cmake"
    DEPENDS ${D2_SOURCES} ${D2_HEADERS} "${D2_ROOT}/Source/modules.cmake" "${D2_ROOT}/cmake/module-gates.cmake"
    COMMENT "Module gate report"
    VERBATIM)
add_custom_target(module_gates ALL DEPENDS "${CMAKE_BINARY_DIR}/module-gates.tsv")

# The command-line core on its own: no game, no libraries. `cmake --build . --target cmdline_test`
# then run it; exit status 0 means every check passed.
add_executable(cmdline_test EXCLUDE_FROM_ALL
    "${D2_SUPPORT}/Config/tests/cmdline_test.cpp"
    "${D2_SUPPORT}/Config/d2_cmdline.cpp")
target_compile_features(cmdline_test PRIVATE cxx_std_17)
target_include_directories(cmdline_test PRIVATE "${D2_ROOT}")
if(NOT MSVC)
    target_link_options(cmdline_test PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# The renderer's API-neutral maths (Source/D2GL3/Core) on its own: no game, no libraries.
# `cmake --build . --target render_core_test`, then run it; exit status 0 means every check passed.
add_executable(render_core_test EXCLUDE_FROM_ALL
    "${D2_ROOT}/Source/D2GL3/Core/tests/render_core_test.cpp"
    "${D2_ROOT}/Source/D2GL3/Core/RenderMath.cpp"
    "${D2_ROOT}/Source/D2GL3/Core/RenderGeometry.cpp"
    "${D2_ROOT}/Source/D2GL3/Core/RenderSprite.cpp")
target_compile_features(render_core_test PRIVATE cxx_std_17)
target_include_directories(render_core_test PRIVATE "${D2_ROOT}")
if(NOT MSVC)
    target_link_options(render_core_test PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# The quest system's core (Source/D2Common/Quests/Core) on its own: no game, no libraries.
# `cmake --build . --target quest_core_test`, then run it; exit status 0 means every check passed.
add_executable(quest_core_test EXCLUDE_FROM_ALL
    "${D2_ROOT}/Source/D2Common/Quests/Core/tests/quest_core_test.cpp"
    "${D2_ROOT}/Source/D2Common/Quests/Core/QuestDef.cpp"
    "${D2_ROOT}/Source/D2Common/Quests/Core/QuestStore.cpp"
    "${D2_ROOT}/Source/D2Common/Quests/Core/QuestBits.cpp"
    "${D2_ROOT}/Source/D2Common/Quests/Core/QuestEngine.cpp"
    "${D2_ROOT}/Source/D2Common/Quests/Core/QuestWire.cpp"
    "${D2_ROOT}/Source/D2Game/Quests/Defs/QuestDefs.cpp")
target_compile_features(quest_core_test PRIVATE cxx_std_17)
target_include_directories(quest_core_test PRIVATE "${D2_ROOT}")
if(NOT MSVC)
    target_link_options(quest_core_test PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# The skill experience rules (Source/D2Common/Skills/Core) on their own: no game, no libraries.
# `cmake --build . --target skill_xp_core_test`, then run it; exit status 0 means every check passed.
add_executable(skill_xp_core_test EXCLUDE_FROM_ALL
    "${D2_ROOT}/Source/D2Common/Skills/Core/tests/skill_xp_core_test.cpp"
    "${D2_ROOT}/Source/D2Common/Skills/Core/SkillXpCore.cpp")
target_compile_features(skill_xp_core_test PRIVATE cxx_std_17)
target_include_directories(skill_xp_core_test PRIVATE "${D2_ROOT}")
target_compile_definitions(skill_xp_core_test PRIVATE D2_TEST_ROOT="${D2_ROOT}")
if(NOT MSVC)
    target_link_options(skill_xp_core_test PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# Data tools (tools/d2data): read the MPQ archives, the loose data/ folder and the C++ sources and
# report map and tile files nothing uses. Not part of the default build:
#   cmake --build . --target d2_unused_ds1   (unused .ds1 maps)
#   cmake --build . --target d2_unused_dt1   (unused .dt1 files, and tiles no map uses)
#   cmake --build . --target d2_unused_automap (the automap cels nothing draws, as one PNG)
#   cmake --build . --target d2_dt1_sheets   (pictures of those files and tiles, unused tiles boxed red)
# then run the exe; it finds the archives next to d2.exe and the repo's data/ by default (see --help).
add_library(d2data_tools STATIC EXCLUDE_FROM_ALL
    "${D2_ROOT}/tools/d2data/MpqReader.cpp"
    "${D2_ROOT}/tools/d2data/D2Tool.cpp"
    "${D2_ROOT}/tools/d2data/Dt1Analysis.cpp"
    "${D2_ROOT}/tools/d2data/Png.cpp"
    "${D2_ROOT}/3rdparty/zlib/adler32.c"
    "${D2_ROOT}/3rdparty/zlib/crc32.c"
    "${D2_ROOT}/3rdparty/zlib/inffast.c"
    "${D2_ROOT}/3rdparty/zlib/inflate.c"
    "${D2_ROOT}/3rdparty/zlib/inftrees.c"
    "${D2_ROOT}/3rdparty/zlib/uncompr.c"
    "${D2_ROOT}/3rdparty/zlib/zutil.c"
    "${D2_ROOT}/3rdparty/blast/blast.c")
target_compile_features(d2data_tools PUBLIC cxx_std_17)
target_include_directories(d2data_tools PUBLIC
    "${D2_ROOT}/tools/d2data"
    "${D2_ROOT}/3rdparty/zlib"
    "${D2_ROOT}/3rdparty/blast")
target_compile_definitions(d2data_tools PRIVATE
    "D2TOOL_ROOT=\"${D2_ROOT}\""
    "D2TOOL_DEFAULT_DATA_DIR=\"${D2_ROOT}/data\"")
if(TARGET d2)
    target_compile_definitions(d2data_tools PRIVATE "D2TOOL_DEFAULT_MPQ_DIR=\"$<TARGET_FILE_DIR:d2>\"")
endif()
if(MSVC)
    target_compile_definitions(d2data_tools PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
foreach(tool Ds1 Dt1)
    string(TOLOWER "${tool}" _tool_lower)
    add_executable(d2_unused_${_tool_lower} EXCLUDE_FROM_ALL "${D2_ROOT}/tools/d2data/Unused${tool}.cpp")
    target_link_libraries(d2_unused_${_tool_lower} PRIVATE d2data_tools)
    if(MSVC)
        target_compile_definitions(d2_unused_${_tool_lower} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_link_options(d2_unused_${_tool_lower} PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endforeach()
# d2_unused_automap finds the automap cels nothing draws and draws them on one PNG
add_executable(d2_unused_automap EXCLUDE_FROM_ALL "${D2_ROOT}/tools/d2data/UnusedAutomap.cpp")
target_link_libraries(d2_unused_automap PRIVATE d2data_tools)
if(MSVC)
    target_compile_definitions(d2_unused_automap PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_link_options(d2_unused_automap PRIVATE -static -static-libgcc -static-libstdc++)
endif()
# d2_mpq_extract copies files out of the archives (used by tools/d2art/mongif.py)
add_executable(d2_mpq_extract EXCLUDE_FROM_ALL "${D2_ROOT}/tools/d2data/MpqExtract.cpp")
target_link_libraries(d2_mpq_extract PRIVATE d2data_tools)
if(MSVC)
    target_compile_definitions(d2_mpq_extract PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_link_options(d2_mpq_extract PRIVATE -static -static-libgcc -static-libstdc++)
endif()
# d2_dt1_sheets draws the unused DT1 files and tiles (PNG pictures)
add_executable(d2_dt1_sheets EXCLUDE_FROM_ALL "${D2_ROOT}/tools/d2data/Dt1Sheets.cpp")
target_link_libraries(d2_dt1_sheets PRIVATE d2data_tools)
if(MSVC)
    target_compile_definitions(d2_dt1_sheets PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_link_options(d2_dt1_sheets PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# ---------------------------------------------------------------------------
# Crash reports (Redivivus/d2_crash.cpp) symbolise the stack from this build's own
# DWARF with libbacktrace, vendored as C. The report names the build, so the git
# describe of the tree is baked in at configure time; only d2_crash.cpp sees it,
# so a new commit recompiles that one file.
# ---------------------------------------------------------------------------
# An MSVC build carries a PDB instead, which d2_crash.cpp reads through DbgHelp.
if(MSVC)
    target_link_libraries(d2 PRIVATE dbghelp)
else()
set(D2_BACKTRACE "${D2_ROOT}/${D2_MODULE_libbacktrace_DIR}")
add_library(libbacktrace STATIC
    ${D2_BACKTRACE}/alloc.c
    ${D2_BACKTRACE}/dwarf.c
    ${D2_BACKTRACE}/fileline.c
    ${D2_BACKTRACE}/pecoff.c
    ${D2_BACKTRACE}/posix.c
    ${D2_BACKTRACE}/read.c
    ${D2_BACKTRACE}/sort.c
    ${D2_BACKTRACE}/state.c)
set_target_properties(libbacktrace PROPERTIES C_STANDARD 99 C_EXTENSIONS ON)
target_include_directories(libbacktrace PRIVATE "${D2_BACKTRACE}")
target_compile_options(libbacktrace PRIVATE -g -w)
target_link_libraries(d2 PRIVATE libbacktrace)
endif()

if(NOT REDIVIVUS_BUILD_ID)
    execute_process(COMMAND git describe --always --dirty --tags
        WORKING_DIRECTORY "${D2_ROOT}"
        OUTPUT_VARIABLE REDIVIVUS_BUILD_ID OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET RESULT_VARIABLE _describe_rc)
    if(NOT _describe_rc EQUAL 0 OR NOT REDIVIVUS_BUILD_ID)
        set(REDIVIVUS_BUILD_ID "unknown")
    endif()
endif()
if(REDIVIVUS_LOUD AND REDIVIVUS_LOUD_STACK_PROTECTOR)
    string(APPEND REDIVIVUS_BUILD_ID "-loud")
elseif(REDIVIVUS_LOUD)
    string(APPEND REDIVIVUS_BUILD_ID "-loudnosp")
endif()
set_source_files_properties("${D2_SUPPORT}/d2_crash.cpp" PROPERTIES
    COMPILE_DEFINITIONS "REDIVIVUS_BUILD_ID=\"${REDIVIVUS_BUILD_ID}\"")
if(REDIVIVUS_LOUD)
    set_source_files_properties("${D2_SUPPORT}/d2_loud.cpp" PROPERTIES
        COMPILE_DEFINITIONS "REDIVIVUS_BUILD_ID=\"${REDIVIVUS_BUILD_ID}\"")
    if(NOT REDIVIVUS_LOUD_STACK_PROTECTOR)
        set_property(SOURCE "${D2_SUPPORT}/d2_loud.cpp" APPEND PROPERTY
            COMPILE_DEFINITIONS REDIVIVUS_LOUD_NOSP)
    endif()
endif()

# ---------------------------------------------------------------------------
# Link.
# -static*: self-contained exe, no libgcc/libstdc++ DLLs beside it. The AtlThrow
# shim performs a real C++ throw, so libstdc++ is needed regardless.
# ---------------------------------------------------------------------------
set_target_properties(d2 PROPERTIES WIN32_EXECUTABLE ON OUTPUT_NAME d2
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:d2>")
if(MSVC)
    target_link_options(d2 PRIVATE ${D2_MSVC_LINK_OPTIONS})
else()
    target_link_options(d2 PRIVATE -static -static-libgcc -static-libstdc++)
endif()

target_link_libraries(d2 PRIVATE
    kernel32 user32 gdi32 advapi32 shell32 ole32 oleaut32
    winmm ws2_32 version comctl32 comdlg32 imm32 uuid
    ddraw dsound dxguid wintrust crypt32)

# Bink, Smacker and IJL were licensed DLLs, never inside Game.exe. Their import
# libraries are built from the checked-in .def files (derived from the shipped
# export tables - see 3rdparty/implibs/gen-implibs.sh), so the references resolve
# for real rather than against stubs.
set(D2_IMPLIB_DEFS "${D2_ROOT}/3rdparty/implibs")
if(D2_ARCH_X64)
    # No 64-bit binkw32/smackw32/ijl11 exists. Redivivus/x64/ provides the same
    # entry points: Bink and Smacker decode through FFmpeg's DLLs, loaded at run
    # time (LoadLibrary, no import), IJL writes the JPEG with stb_image_write. The
    # FFmpeg headers are a compile-time dependency only; point at the include/ of
    # the same shared build whose DLLs will sit beside the exe (docs/building.md).
    set(REDIVIVUS_FFMPEG_INCLUDE "$ENV{REDIVIVUS_FFMPEG_INCLUDE}" CACHE PATH
        "include/ of an FFmpeg shared build (libavformat/avformat.h ...), 64-bit build only")
    # FFmpeg is optional. With its headers the Bink and Smacker shims decode through
    # FFmpeg's DLLs, found at run time (absent DLLs skip the videos too). Without the
    # headers, stubs that find no video replace the shims and every cinematic is skipped.
    if(EXISTS "${REDIVIVUS_FFMPEG_INCLUDE}/libavformat/avformat.h")
        set(D2_HAVE_FFMPEG ON)
    else()
        set(D2_HAVE_FFMPEG OFF)
        message(STATUS "64-bit build without FFmpeg headers (REDIVIVUS_FFMPEG_INCLUDE): "
            "cinematics will be skipped")
    endif()
endif()
if(D2_ARCH_X64)
    if(D2_HAVE_FFMPEG)
        file(GLOB D2_X64_SOURCES CONFIGURE_DEPENDS LIST_DIRECTORIES false "${D2_SUPPORT}/x64/*.cpp")
    else()
        set(D2_X64_SOURCES "${D2_SUPPORT}/x64/d2_ijl.cpp" "${D2_SUPPORT}/x64/d2_crt_x64.cpp"
            "${D2_SUPPORT}/x64/stub/d2_video_stub.cpp")
    endif()
    add_library(d2_x64deps STATIC ${D2_X64_SOURCES})
    target_compile_features(d2_x64deps PRIVATE cxx_std_17)
    if(NOT MSVC)
        target_compile_options(d2_x64deps PRIVATE -g -Wall -Wextra)
        # stb_image_write.h is static and only part of it is called.
        set_source_files_properties("${D2_SUPPORT}/x64/d2_ijl.cpp" PROPERTIES COMPILE_OPTIONS -Wno-unused-function)
    endif()
    target_include_directories(d2_x64deps PRIVATE "${D2_ROOT}" "${D2_ROOT}/Source/D2Headers"
        "${D2_ROOT}/3rdparty/stb")
    if(D2_HAVE_FFMPEG)
        target_include_directories(d2_x64deps SYSTEM PRIVATE "${REDIVIVUS_FFMPEG_INCLUDE}")
    endif()
    target_link_libraries(d2_x64deps PUBLIC winmm)
    target_link_libraries(d2 PRIVATE d2_x64deps)
    # The decode/write path on its own, for a run without the game (docs/building.md).
    if(D2_HAVE_FFMPEG)
        add_executable(x64deps_test EXCLUDE_FROM_ALL "${D2_SUPPORT}/x64/test/x64deps_test.cpp")
        target_compile_features(x64deps_test PRIVATE cxx_std_17)
        target_include_directories(x64deps_test PRIVATE "${D2_ROOT}" "${D2_ROOT}/Source/D2Headers" "${D2_ROOT}/3rdparty/stb")
        target_link_libraries(x64deps_test PRIVATE d2_x64deps)
    endif()
    if(NOT MSVC)
        if(D2_HAVE_FFMPEG)
            target_link_options(x64deps_test PRIVATE -static -static-libgcc -static-libstdc++)
        endif()
    endif()
elseif(NOT D2_ARCH_X64 AND MSVC AND EXISTS "${D2_IMPLIB_DEFS}")
    d2_msvc_implibs("${D2_IMPLIB_DEFS}" D2_IMPLIBS)
    target_link_libraries(d2 PRIVATE ${D2_IMPLIBS})
elseif(NOT D2_ARCH_X64 AND EXISTS "${D2_IMPLIB_DEFS}")
    if(NOT CMAKE_DLLTOOL)
        find_program(CMAKE_DLLTOOL NAMES ${D2_TOOL_PREFIX}dlltool dlltool REQUIRED)
    endif()
    foreach(dll binkw32 smackw32 ijl11)
        set(def "${D2_IMPLIB_DEFS}/${dll}.def")
        set(implib "${CMAKE_BINARY_DIR}/implibs/lib${dll}.a")
        add_custom_command(OUTPUT "${implib}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/implibs"
            COMMAND "${CMAKE_DLLTOOL}" -d "${def}" -l "${implib}"
            DEPENDS "${def}"
            COMMENT "Import library lib${dll}.a")
        list(APPEND D2_IMPLIBS "${implib}")
    endforeach()
    add_custom_target(d2_implibs DEPENDS ${D2_IMPLIBS})
    add_dependencies(d2 d2_implibs)
    target_link_libraries(d2 PRIVATE ${D2_IMPLIBS})
endif()

# ---------------------------------------------------------------------------
# The dedicated server: the server library (redivivus_server, a C API in
# Redivivus/Server/include/redivivus/server.h; cmake/server-library.cmake) built from the
# modules a game server runs and Redivivus/Server, and d2host.exe, the default host on it
# (ServerHost.h is the seam to the engine; exactly one server row is linked). Every
# unit of the build directory gets D2_TARGET_SERVER=1, so code can tell the two targets
# apart with a positive test; the game executable built beside it would carry that too,
# so it leaves the default target here (it can still be built by name).
#   cmake -S . -B build-server -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake -DREDIVIVUS_SERVER=ON
#   cmake --build build-server --target d2host redivivus_server redivivus_server_static
# -DREDIVIVUS_SERVER_HOST=<file.cpp> links that row in place of Server/ServerHost.cpp.
# The libraries link as an ordinary rescanned group, not whole: only what the server
# reaches is pulled in, so client code the server never calls stays out.
# ---------------------------------------------------------------------------
if(REDIVIVUS_X64_LOWMEM_SMOKE)
    if(NOT D2_ARCH_X64)
        message(FATAL_ERROR "REDIVIVUS_X64_LOWMEM_SMOKE is for the 64-bit build only")
    endif()
    if(MSVC)
        set(D2_X64_LOWMEM_LINK /LARGEADDRESSAWARE:NO /HIGHENTROPYVA:NO /DYNAMICBASE:NO /BASE:0x400000)
        target_link_options(d2 PRIVATE ${D2_X64_LOWMEM_LINK})
    else()
        # GNU ld has no --disable-large-address-aware for PE32+; the flag is cleared after the link.
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        set(D2_X64_LOWMEM_LINK -Wl,--disable-high-entropy-va -Wl,--disable-dynamicbase
            -Wl,--image-base=0x400000)
        set(D2_X64_LOWMEM_POST "${Python3_EXECUTABLE}" "${D2_ROOT}/cmake/pe-clear-laa.py")
        target_link_options(d2 PRIVATE ${D2_X64_LOWMEM_LINK})
        add_custom_command(TARGET d2 POST_BUILD COMMAND ${D2_X64_LOWMEM_POST} "$<TARGET_FILE:d2>")
    endif()
endif()

if(REDIVIVUS_SERVER)
    if(NOT REDIVIVUS_MODULE_LIBRARIES)
        message(FATAL_ERROR "REDIVIVUS_SERVER needs REDIVIVUS_MODULE_LIBRARIES=ON")
    endif()
    target_compile_definitions(d2_flags INTERFACE D2_TARGET_SERVER=1)
    set_target_properties(d2 PROPERTIES EXCLUDE_FROM_ALL ON)

    set(D2_SERVER_MODULES crashy Fog Game Storm D2Lang D2Net D2Game D2CMP D2Common d2_root)
    set(D2_SERVER_LIBRARIES)
    foreach(m IN LISTS D2_SERVER_MODULES)
        if(TARGET ${m} AND m IN_LIST D2_MODULE_LIBRARIES_LINKED)
            list(APPEND D2_SERVER_LIBRARIES ${m})
        endif()
    endforeach()

    # The project's support code, compiled into the executable so its constructors run,
    # minus the game's static-init list: the server has its own in Redivivus/Server. The
    # tracer only traces in a development build and probes D2gfx state; outside one the
    # server leaves it out and holds its packet counters in Redivivus/Server.
    get_target_property(D2_SERVER_SUPPORT_SOURCES Redivivus SOURCES)
    list(FILTER D2_SERVER_SUPPORT_SOURCES EXCLUDE REGEX "/Redivivus/d2_static_init\\.cpp$")
    if(NOT REDIVIVUS_DEV)
        list(FILTER D2_SERVER_SUPPORT_SOURCES EXCLUDE REGEX "/Redivivus/d2_trace\\.cpp$")
    endif()
    # A host kept outside the tree (a test host that serves players, say) takes the place
    # of the default server row; it implements ServerHost.h like ServerHost.cpp does.
    set(REDIVIVUS_SERVER_HOST "" CACHE FILEPATH
        "Source linked in place of Redivivus/Server/ServerHost.cpp (empty: the default server row)")
    set(D2_SERVER_WIN32_LIBS
        kernel32 user32 gdi32 advapi32 shell32 ole32 oleaut32
        winmm ws2_32 version comctl32 imm32 uuid wintrust crypt32)
    if(D2_ARCH_X64)
        # The x86 link takes _Wrappers::CRT_ExceptionFilter1 from d2_link_support.s;
        # on x64 it is d2_crt_x64.cpp, the one piece of d2_x64deps the server needs.
        list(APPEND D2_SERVER_SUPPORT_SOURCES "${D2_SUPPORT}/x64/d2_crt_x64.cpp")
    endif()
    function(d2_server_lib_setup _target)
        target_link_libraries(${_target} PRIVATE d2_flags)
        target_compile_definitions(${_target} PRIVATE ${D2_ALL_MODULE_DEFS})
        if(D2_ARCH_X64)
            target_include_directories(${_target} PRIVATE "${D2_ROOT}/Source/D2Headers")
        endif()
    endfunction()

    if(MSVC)
        # link.exe has no partial link: d2host links the library's units and the modules
        # directly, and the library itself is a GNU-toolchain product.
        file(GLOB D2_SERVER_LIB_UNITS CONFIGURE_DEPENDS LIST_DIRECTORIES false "${D2_SUPPORT}/Server/*.cpp")
        # d2host.c is C and uses only the public header. Its own object library keeps it out of
        # d2_flags, whose forced platform header is C++ (extern "C", intrinsics) and cannot
        # compile as C.
        add_library(d2host_main OBJECT "${D2_SUPPORT}/Server/d2host/d2host.c")
        target_compile_definitions(d2host_main PRIVATE RD_SERVER_STATIC=1)
        target_include_directories(d2host_main PRIVATE "${D2_SUPPORT}/Server/include")
        add_executable(d2host ${D2_SERVER_LIB_UNITS} ${D2_SERVER_SUPPORT_SOURCES} $<TARGET_OBJECTS:d2host_main>)
        d2_server_lib_setup(d2host)
        target_compile_definitions(d2host PRIVATE RD_SERVER_STATIC=1)
        target_include_directories(d2host PRIVATE "${D2_SUPPORT}/Server/include")
        target_link_libraries(d2host PRIVATE ${D2_SERVER_LIBRARIES} dbghelp ${D2_SERVER_WIN32_LIBS})
        target_link_options(d2host PRIVATE ${D2_MSVC_LINK_OPTIONS})
    else()
        set(D2_SERVER_LIB_PLATFORM_SOURCES ${D2_SERVER_SUPPORT_SOURCES})
        set(D2_SERVER_LIB_GROUP ${D2_SERVER_LIBRARIES} libbacktrace)
        set(D2_SERVER_LIB_SYSTEM_LIBS ${D2_SERVER_WIN32_LIBS})
        set(D2_SERVER_LIB_SETUP d2_server_lib_setup)
        include("${D2_ROOT}/cmake/server-library.cmake")
        if(REDIVIVUS_X64_LOWMEM_SMOKE)
            target_link_options(d2host PRIVATE ${D2_X64_LOWMEM_LINK})
            add_custom_command(TARGET d2host POST_BUILD COMMAND ${D2_X64_LOWMEM_POST} "$<TARGET_FILE:d2host>")
        endif()
    endif()
endif()

# ---------------------------------------------------------------------------
# Visual Studio filters for every other target (renderers, tests, support libraries): the folders under the
# source tree, not "Source Files". The modules' own libraries are grouped by their folders where they are made.
# ---------------------------------------------------------------------------
get_property(_d2_all_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(_t IN LISTS _d2_all_targets)
    if(_t IN_LIST D2_MODULE_LIBRARIES_LINKED)
        continue()
    endif()
    get_target_property(_type ${_t} TYPE)
    if(_type STREQUAL "INTERFACE_LIBRARY" OR _type STREQUAL "UTILITY")
        continue()
    endif()
    get_target_property(_t_sources ${_t} SOURCES)
    set(_t_files)
    foreach(_f IN LISTS _t_sources)
        if(NOT IS_ABSOLUTE "${_f}")
            set(_f "${CMAKE_CURRENT_SOURCE_DIR}/${_f}")
        endif()
        if(_f MATCHES "^${D2_ROOT}/" AND NOT _f MATCHES "^[$]<")
            list(APPEND _t_files "${_f}")
        endif()
    endforeach()
    if(_t_files)
        source_group(TREE "${D2_ROOT}" FILES ${_t_files})
    endif()
endforeach()

# Schema of the .txt files for d2rdoc and vector-lsp, generated from the field tables and their //@ markup (see tools/d2rdoc/gen_schema.py).
# D2RDOC_BASE_SCHEMA: the 1.13 schema directory to start from (default: the one of a vector-lsp checkout next to this one).
# Build the target d2_schema to write tools/d2rdoc/out/data/files/*.js; the check fails if a column that is not in the base schema has no //@ description.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
    set(D2RDOC_BASE_SCHEMA "${CMAKE_SOURCE_DIR}/../vector-lsp/contrib/d2rdoc" CACHE PATH "contrib/d2rdoc directory of vector-lsp (holds the 1.13, 2.4, 3.1 and 3.2 schemas)")
    if(EXISTS "${D2RDOC_BASE_SCHEMA}/1.13/schema")
        add_custom_target(d2_schema
            COMMAND "${Python3_EXECUTABLE}" -I "${CMAKE_SOURCE_DIR}/tools/d2rdoc/gen_schema.py"
                --source "${CMAKE_SOURCE_DIR}/Source"
                --base "${D2RDOC_BASE_SCHEMA}/1.13/schema"
                --fallback "${D2RDOC_BASE_SCHEMA}/2.4/schema" --fallback "${D2RDOC_BASE_SCHEMA}/3.1/schema" --fallback "${D2RDOC_BASE_SCHEMA}/3.2/schema"
                --out "${CMAKE_SOURCE_DIR}/tools/d2rdoc/out/data/files"
                --report "${CMAKE_SOURCE_DIR}/tools/d2rdoc/out/report.txt"
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            COMMENT "Generating the d2rdoc schema of the .txt files"
            VERBATIM)
        # HTML pages of the schema, with the style and scripts of d2rdoc. D2RDOC_REPO: a checkout of d2rdoc (skipped if it is missing).
        # Build the target d2_schema_html and open tools/d2rdoc/out/site/index.html.
        set(D2RDOC_REPO "${CMAKE_SOURCE_DIR}/../d2rdoc" CACHE PATH "checkout of the d2rdoc repository")
        add_custom_target(d2_schema_html
            COMMAND "${Python3_EXECUTABLE}" -I "${CMAKE_SOURCE_DIR}/tools/d2rdoc/gen_site.py"
                --d2rdoc "${D2RDOC_REPO}"
                --schema "${CMAKE_SOURCE_DIR}/tools/d2rdoc/out/data/files"
                --out "${CMAKE_SOURCE_DIR}/tools/d2rdoc/out/site"
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            DEPENDS d2_schema
            COMMENT "Generating the HTML pages of the schema"
            VERBATIM)
    endif()
endif()
