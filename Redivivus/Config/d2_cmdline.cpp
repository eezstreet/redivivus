// Command-line core. See d2_cmdline.h. No game dependencies.

#include "Redivivus/Config/d2_cmdline.h"

#include <string.h>

namespace D2Config {

namespace {

bool IsSpace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

bool LooksNumeric(const char* sz) {
    if (*sz == '-') {
        ++sz;
    }
    if (!*sz) {
        return false;
    }
    for (; *sz; ++sz) {
        if (*sz < '0' || *sz > '9') {
            return false;
        }
    }
    return true;
}

bool EqualsNoCase(const char* a, const char* b) {
    char la[64], lb[64];
    ToLowerAscii(a, la, sizeof(la));
    ToLowerAscii(b, lb, sizeof(lb));
    return strcmp(la, lb) == 0;
}

}  // namespace

void ToLowerAscii(const char* szIn, char* szOut, size_t cbOut) {
    if (cbOut == 0) {
        return;
    }
    size_t i = 0;
    for (; szIn[i] && i + 1 < cbOut; ++i) {
        char c = szIn[i];
        szOut[i] = (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
    }
    szOut[i] = '\0';
}

bool ParseBool(const char* szValue) {
    if (!szValue) {
        return true;
    }
    return !(EqualsNoCase(szValue, "0") || EqualsNoCase(szValue, "false") || EqualsNoCase(szValue, "no") ||
             EqualsNoCase(szValue, "off"));
}

bool SplitCommandLine(const char* szLine, const char* szArg0, ArgList* pOut) {
    bool bOk = true;
    pOut->argc = 0;
    size_t nUsed = 0;
    const size_t nCap = sizeof(pOut->storage);

    // argv[0]
    {
        const char* szName = szArg0 ? szArg0 : "";
        size_t n = strlen(szName);
        if (n + 1 > nCap) {
            n = nCap - 1;
        }
        memcpy(pOut->storage, szName, n);
        pOut->storage[n] = '\0';
        pOut->argv[pOut->argc++] = pOut->storage;
        nUsed = n + 1;
    }

    const char* p = szLine ? szLine : "";
    for (;;) {
        while (IsSpace(*p)) {
            ++p;
        }
        if (!*p) {
            break;
        }
        if (pOut->argc >= MAX_ARGS - 1 || nUsed >= nCap - 1) {
            bOk = false;
            break;
        }
        char* pDst = pOut->storage + nUsed;
        char* pStart = pDst;
        bool bInQuote = false;
        while (*p && (bInQuote || !IsSpace(*p))) {
            if (nUsed + (size_t)(pDst - pStart) + 2 > nCap) {
                bOk = false;
                break;
            }
            if (*p == '\\') {
                // Backslashes are literal unless they run up to a quote: 2n of them make n and the
                // quote toggles; 2n+1 make n and a literal quote.
                int nSlashes = 0;
                while (*p == '\\') {
                    ++nSlashes;
                    ++p;
                }
                if (*p == '"') {
                    for (int i = 0; i < nSlashes / 2; ++i) {
                        *pDst++ = '\\';
                    }
                    if (nSlashes & 1) {
                        *pDst++ = '"';
                        ++p;
                    }
                } else {
                    for (int i = 0; i < nSlashes; ++i) {
                        *pDst++ = '\\';
                    }
                }
            } else if (*p == '"') {
                bInQuote = !bInQuote;
                ++p;
            } else {
                *pDst++ = *p++;
            }
        }
        *pDst++ = '\0';
        pOut->argv[pOut->argc++] = pStart;
        nUsed += (size_t)(pDst - pStart);
        if (!bOk) {
            break;
        }
    }
    pOut->argv[pOut->argc] = nullptr;
    return bOk;
}

bool JoinArgs(int argc, char** argv, int nFirst, char* szOut, size_t cbOut) {
    if (cbOut == 0) {
        return false;
    }
    size_t nLen = 0;
    szOut[0] = '\0';
    for (int i = nFirst; i < argc; ++i) {
        const char* a = argv[i];
        bool bQuote = (*a == '\0');
        for (const char* q = a; *q; ++q) {
            if (IsSpace(*q) || *q == '"') {
                bQuote = true;
                break;
            }
        }
        // Worst case every character is escaped, plus quotes, a separator and the terminator.
        size_t nNeed = (nLen ? 1 : 0) + (bQuote ? 2 : 0) + strlen(a) * 2 + 1;
        if (nLen + nNeed > cbOut) {
            return false;
        }
        if (nLen) {
            szOut[nLen++] = ' ';
        }
        if (bQuote) {
            szOut[nLen++] = '"';
        }
        for (const char* q = a;; ++q) {
            int nSlashes = 0;
            while (*q == '\\') {
                ++nSlashes;
                ++q;
            }
            if (*q == '\0') {
                // Backslashes before the closing quote must be doubled.
                for (int k = 0; k < nSlashes * (bQuote ? 2 : 1); ++k) {
                    szOut[nLen++] = '\\';
                }
                break;
            }
            if (*q == '"') {
                for (int k = 0; k < nSlashes * 2 + 1; ++k) {
                    szOut[nLen++] = '\\';
                }
                szOut[nLen++] = '"';
            } else {
                for (int k = 0; k < nSlashes; ++k) {
                    szOut[nLen++] = '\\';
                }
                szOut[nLen++] = *q;
            }
        }
        if (bQuote) {
            szOut[nLen++] = '"';
        }
        szOut[nLen] = '\0';
    }
    return true;
}

void ParseArgs(int argc, char** argv, int nFirst, const Handler& h) {
    for (int i = nFirst; i < argc; ++i) {
        const char* szArg = argv[i];
        if (szArg[0] != '-' || szArg[1] == '\0') {
            h.onProblem(szArg, "not an option", h.pCtx);
            continue;
        }
        const char* szBody = szArg + (szArg[1] == '-' ? 2 : 1);

        // Split "name=value" / "name:value" at the first separator.
        char szName[64];
        const char* szAttached = nullptr;
        size_t nNameLen = 0;
        while (szBody[nNameLen] && szBody[nNameLen] != '=' && szBody[nNameLen] != ':') {
            ++nNameLen;
        }
        if (nNameLen == 0 || nNameLen >= sizeof(szName)) {
            h.onProblem(szArg, "bad option name", h.pCtx);
            continue;
        }
        char szRaw[64];
        memcpy(szRaw, szBody, nNameLen);
        szRaw[nNameLen] = '\0';
        ToLowerAscii(szRaw, szName, sizeof(szName));
        if (szBody[nNameLen]) {
            szAttached = szBody + nNameLen + 1;
        }

        const int nType = h.typeOf(szName, h.pCtx);
        if (nType == OPT_UNKNOWN) {
            h.onProblem(szArg, "unknown option", h.pCtx);
            continue;
        }
        if (nType == OPT_BOOL) {
            h.onOption(szName, szAttached, h.pCtx);
            continue;
        }
        if (szAttached) {
            h.onOption(szName, szAttached, h.pCtx);
            continue;
        }
        if (i + 1 < argc && (argv[i + 1][0] != '-' || (nType == OPT_INT && LooksNumeric(argv[i + 1])))) {
            h.onOption(szName, argv[++i], h.pCtx);
        } else {
            h.onProblem(szArg, "missing value", h.pCtx);
        }
    }
}

}  // namespace D2Config
