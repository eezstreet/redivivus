// Tests for the command-line core (Redivivus/Config/d2_cmdline.cpp). No game, no framework:
// build target cmdline_test, run it, exit status 0 means every check passed.

#include "Redivivus/Config/d2_cmdline.h"

#include <stdio.h>
#include <string.h>

using namespace D2Config;

static int gFailures = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);               \
            ++gFailures;                                                         \
        }                                                                        \
    } while (0)

// A tiny option table: w (switch), seed (int), name (string), renderer (string).
struct Seen {
    char log[1024];
    int problems;
    char lastProblem[64];
};

static int TypeOf(const char* n, void*) {
    if (!strcmp(n, "w") || !strcmp(n, "windowed") || !strcmp(n, "server")) return OPT_BOOL;
    if (!strcmp(n, "seed")) return OPT_INT;
    if (!strcmp(n, "name") || !strcmp(n, "renderer")) return OPT_STRING;
    return OPT_UNKNOWN;
}
static void OnOption(const char* n, const char* v, void* c) {
    Seen* s = (Seen*)c;
    char buf[200];
    sprintf(buf, "[%s=%s]", n, v ? v : "<none>");
    strcat(s->log, buf);
}
static void OnProblem(const char* a, const char* why, void* c) {
    Seen* s = (Seen*)c;
    ++s->problems;
    sprintf(s->lastProblem, "%s|%s", a, why);
}

static void Parse(const char* line, Seen* s) {
    ArgList al;
    SplitCommandLine(line, "d2", &al);
    memset(s, 0, sizeof(*s));
    Handler h = {TypeOf, OnOption, OnProblem, s};
    ParseArgs(al.argc, al.argv, 1, h);
}

static void TestSplit() {
    ArgList al;
    CHECK(SplitCommandLine("", "d2", &al) && al.argc == 1);
    CHECK(SplitCommandLine("  -w   -seed 5 ", "d2", &al) && al.argc == 4);
    CHECK(!strcmp(al.argv[0], "d2") && !strcmp(al.argv[1], "-w") && !strcmp(al.argv[3], "5"));
    CHECK(SplitCommandLine("-name \"Mr Bones\" x", "d2", &al) && al.argc == 4 && !strcmp(al.argv[2], "Mr Bones"));
    CHECK(SplitCommandLine("-name=\"a b\"", "d2", &al) && al.argc == 2 && !strcmp(al.argv[1], "-name=a b"));
    CHECK(SplitCommandLine("a\\\"b", "d2", &al) && !strcmp(al.argv[1], "a\"b"));          // \" is a quote
    CHECK(SplitCommandLine("\"C:\\dir\\\\\" x", "d2", &al) && !strcmp(al.argv[1], "C:\\dir\\"));
    CHECK(SplitCommandLine("C:\\a\\b", "d2", &al) && !strcmp(al.argv[1], "C:\\a\\b"));     // plain backslashes
}

static void TestSplitLimits() {
    char big[MAX_LINE * 2];
    memset(big, 'a', sizeof(big));
    big[sizeof(big) - 1] = '\0';
    ArgList al;
    CHECK(!SplitCommandLine(big, "d2", &al));                  // too long: reports, does not overflow
    CHECK(al.argc >= 1);
    char many[1024] = "";
    for (int i = 0; i < 200; ++i) strcat(many, "x ");
    CHECK(!SplitCommandLine(many, "d2", &al) && al.argc <= MAX_ARGS);
}

static void TestJoinRoundTrip() {
    const char* in[] = {"d2", "-name", "Mr Bones", "-x=\"q\"", "C:\\dir\\", "", "plain"};
    char line[256];
    CHECK(JoinArgs(7, (char**)in, 1, line, sizeof(line)));
    ArgList al;
    CHECK(SplitCommandLine(line, "d2", &al) && al.argc == 7);
    for (int i = 1; i < 7 && i < al.argc; ++i) CHECK(!strcmp(al.argv[i], in[i]));
    char tiny[4];
    CHECK(!JoinArgs(7, (char**)in, 1, tiny, sizeof(tiny)));
}

static void TestParse() {
    Seen s;
    Parse("-w", &s);
    CHECK(!strcmp(s.log, "[w=<none>]") && s.problems == 0);
    Parse("-W -Windowed", &s);                                   // case-insensitive
    CHECK(!strcmp(s.log, "[w=<none>][windowed=<none>]"));
    Parse("--w -w=0 -w:1", &s);
    CHECK(!strcmp(s.log, "[w=<none>][w=0][w=1]"));
    Parse("-seed 5 -seed -5 -seed=-7", &s);                       // a number may start with '-'
    CHECK(!strcmp(s.log, "[seed=5][seed=-5][seed=-7]"));
    Parse("-name Mr-Bones", &s);                                  // hyphen inside a value
    CHECK(!strcmp(s.log, "[name=Mr-Bones]"));
    Parse("-name \"Mr Bones\" -w", &s);
    CHECK(!strcmp(s.log, "[name=Mr Bones][w=<none>]"));
    Parse("-renderer d3d", &s);
    CHECK(!strcmp(s.log, "[renderer=d3d]"));
}

static void TestProblems() {
    Seen s;
    Parse("-wfoo", &s);                                           // no prefix matching any more
    CHECK(s.problems == 1 && !strcmp(s.lastProblem, "-wfoo|unknown option") && !s.log[0]);
    Parse("stray", &s);
    CHECK(s.problems == 1 && !strcmp(s.lastProblem, "stray|not an option"));
    Parse("-name", &s);
    CHECK(s.problems == 1 && !strcmp(s.lastProblem, "-name|missing value"));
    Parse("-name -w", &s);                                        // a following option is not a value
    CHECK(s.problems == 1 && !strcmp(s.log, "[w=<none>]"));
    Parse("-", &s);
    CHECK(s.problems == 1);
    Parse("-=x", &s);
    CHECK(s.problems == 1 && !strcmp(s.lastProblem, "-=x|bad option name"));
}

static void TestBool() {
    CHECK(ParseBool(nullptr) && ParseBool("1") && ParseBool("TRUE") && ParseBool("on") && ParseBool("banana"));
    CHECK(!ParseBool("0") && !ParseBool("False") && !ParseBool("NO") && !ParseBool("off"));
}

int main() {
    TestSplit();
    TestSplitLimits();
    TestJoinRoundTrip();
    TestParse();
    TestProblems();
    TestBool();
    if (gFailures) {
        printf("%d check(s) failed\n", gFailures);
        return 1;
    }
    printf("cmdline_test: all checks passed\n");
    return 0;
}
