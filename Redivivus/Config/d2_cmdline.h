// Command-line core: splitting a command line into arguments, joining arguments back into one,
// and walking arguments against a table of option names. It knows nothing of the game: the game
// glue (Source/Game/GameConfig.cpp) supplies the option table and applies the values.
//
// Rules, in place of the old prefix-matching parser:
//   -name            a switch
//   -name=value      or -name:value
//   -name value      a value is the next argument, unless it starts with '-' (a number may: -seed -5)
//   --name           same as -name
// Names match exactly, ignoring case. Values are never cut at '-' or at a space: quote them
// ("-name=Mr Bones"), and the quotes are removed when the line is split.
#pragma once

#include <stddef.h>

namespace D2Config {

enum {
    MAX_ARGS = 96,
    MAX_LINE = 2048,
};

struct ArgList {
    int argc;
    char* argv[MAX_ARGS];
    char storage[MAX_LINE + MAX_ARGS];
};

// Splits a command line the way the Windows C runtime does (whitespace separates, double quotes
// group, backslashes only matter before a quote). The program name is NOT expected in the line.
// argv[0] is set to szArg0 so the list can be handed to a main()-style function. False when the
// line has more than MAX_ARGS arguments or MAX_LINE characters; what was read is still usable.
bool SplitCommandLine(const char* szLine, const char* szArg0, ArgList* pOut);

// Joins argv[nFirst..argc-1] into one line, quoting where SplitCommandLine would need it.
// False when szOut is too small (the line is cut at a whole argument).
bool JoinArgs(int argc, char** argv, int nFirst, char* szOut, size_t cbOut);

enum OptionType {
    OPT_UNKNOWN = -1,
    OPT_BOOL = 0,
    OPT_INT = 1,
    OPT_STRING = 2,
};

struct Handler {
    // The type of the option called szName (lower case), or OPT_UNKNOWN.
    int (*typeOf)(const char* szName, void* pCtx);
    // szValue is null for a switch with no =value. A numeric/string option always gets a value.
    void (*onOption)(const char* szName, const char* szValue, void* pCtx);
    // An argument that is not an option, an unknown option, or an option missing its value.
    // szReason says which.
    void (*onProblem)(const char* szArg, const char* szReason, void* pCtx);
    void* pCtx;
};

// Walks argv[nFirst..argc-1].
void ParseArgs(int argc, char** argv, int nFirst, const Handler& handler);

// Interprets a switch's value: null, "1", "true", "yes", "on" are true; "0", "false", "no", "off"
// are false. Anything else is true.
bool ParseBool(const char* szValue);

// Lower-cases ASCII into szOut (always terminated, cut to cbOut-1).
void ToLowerAscii(const char* szIn, char* szOut, size_t cbOut);

}  // namespace D2Config
