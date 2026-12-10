#include "Source/D2GL3/Src/GlApi.h"

#if defined(_WIN32)

#include <windows.h>
#include <stdio.h>

namespace D2GL3 {

namespace gl {
#define X(ret, name, args) PFN_##name name = nullptr;
REDIVIVUS_GL_FUNCS_11(X)
REDIVIVUS_GL_FUNCS_3X(X)
#undef X
}  // namespace gl

namespace {

typedef HGLRC(WINAPI* PFN_wglCreateContext)(HDC);
typedef BOOL(WINAPI* PFN_wglDeleteContext)(HGLRC);
typedef BOOL(WINAPI* PFN_wglMakeCurrent)(HDC, HGLRC);
typedef PROC(WINAPI* PFN_wglGetProcAddress)(LPCSTR);
typedef HGLRC(WINAPI* PFN_wglCreateContextAttribsARB)(HDC, HGLRC, const int*);
typedef BOOL(WINAPI* PFN_wglSwapIntervalEXT)(int);

HMODULE ghOpenGL32 = nullptr;
PFN_wglCreateContext pwglCreateContext = nullptr;
PFN_wglDeleteContext pwglDeleteContext = nullptr;
PFN_wglMakeCurrent pwglMakeCurrent = nullptr;
PFN_wglGetProcAddress pwglGetProcAddress = nullptr;
PFN_wglSwapIntervalEXT pwglSwapIntervalEXT = nullptr;

void SetError(char* szError, size_t nSize, const char* szMessage) {
    if (szError && nSize) {
        snprintf(szError, nSize, "%s", szMessage);
    }
}

// wglGetProcAddress returns small integers instead of null on some drivers.
void* Resolve(const char* szName) {
    void* p = (void*)pwglGetProcAddress(szName);
    const uintptr_t v = (uintptr_t)p;
    if (v <= 3 || v == (uintptr_t)-1) {
        p = (void*)GetProcAddress(ghOpenGL32, szName);
    }
    return p;
}

bool LoadFunctions(char* szError, size_t nErrorSize) {
    char szFull[64];
    bool bAllFound = true;
#define X(ret, name, args)                                                              \
    snprintf(szFull, sizeof(szFull), "gl%s", #name);                                    \
    gl::name = (gl::PFN_##name)Resolve(szFull);                                         \
    if (!gl::name) {                                                                    \
        snprintf(szError, nErrorSize, "OpenGL function %s is missing", szFull);         \
        bAllFound = false;                                                              \
    }
    REDIVIVUS_GL_FUNCS_11(X)
    REDIVIVUS_GL_FUNCS_3X(X)
#undef X
    return bAllFound;
}

}  // namespace

bool CreateContext(void* hWndVoid, Context* pOut, char* szError, size_t nErrorSize) {
    HWND hWnd = (HWND)hWndVoid;
    pOut->hDC = nullptr;
    pOut->hGLRC = nullptr;

    if (!ghOpenGL32) {
        ghOpenGL32 = LoadLibraryA("opengl32.dll");
        if (!ghOpenGL32) {
            SetError(szError, nErrorSize, "opengl32.dll could not be loaded");
            return false;
        }
        pwglCreateContext = (PFN_wglCreateContext)GetProcAddress(ghOpenGL32, "wglCreateContext");
        pwglDeleteContext = (PFN_wglDeleteContext)GetProcAddress(ghOpenGL32, "wglDeleteContext");
        pwglMakeCurrent = (PFN_wglMakeCurrent)GetProcAddress(ghOpenGL32, "wglMakeCurrent");
        pwglGetProcAddress = (PFN_wglGetProcAddress)GetProcAddress(ghOpenGL32, "wglGetProcAddress");
        if (!pwglCreateContext || !pwglDeleteContext || !pwglMakeCurrent || !pwglGetProcAddress) {
            SetError(szError, nErrorSize, "opengl32.dll has no WGL entry points");
            return false;
        }
    }

    HDC hDC = GetDC(hWnd);
    if (!hDC) {
        SetError(szError, nErrorSize, "GetDC failed");
        return false;
    }

    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cAlphaBits = 8;
    pfd.iLayerType = PFD_MAIN_PLANE;
    const int nFormat = ChoosePixelFormat(hDC, &pfd);
    if (!nFormat || !SetPixelFormat(hDC, nFormat, &pfd)) {
        SetError(szError, nErrorSize, "no usable pixel format");
        ReleaseDC(hWnd, hDC);
        return false;
    }

    // A legacy context is needed first to reach wglCreateContextAttribsARB.
    HGLRC hLegacy = pwglCreateContext(hDC);
    if (!hLegacy || !pwglMakeCurrent(hDC, hLegacy)) {
        SetError(szError, nErrorSize, "could not create an OpenGL context");
        if (hLegacy) {
            pwglDeleteContext(hLegacy);
        }
        ReleaseDC(hWnd, hDC);
        return false;
    }

    PFN_wglCreateContextAttribsARB pCreateAttribs =
        (PFN_wglCreateContextAttribsARB)pwglGetProcAddress("wglCreateContextAttribsARB");
    HGLRC hContext = nullptr;
    if (pCreateAttribs) {
        const int aAttribs[] = {
            0x2091, 3,           // WGL_CONTEXT_MAJOR_VERSION_ARB
            0x2092, 3,           // WGL_CONTEXT_MINOR_VERSION_ARB
            0x9126, 0x00000001,  // WGL_CONTEXT_PROFILE_MASK_ARB = CORE
            0
        };
        hContext = pCreateAttribs(hDC, nullptr, aAttribs);
    }
    pwglMakeCurrent(nullptr, nullptr);
    pwglDeleteContext(hLegacy);
    if (!hContext) {
        SetError(szError, nErrorSize, "OpenGL 3.3 is not available (no core profile context)");
        ReleaseDC(hWnd, hDC);
        return false;
    }
    if (!pwglMakeCurrent(hDC, hContext)) {
        SetError(szError, nErrorSize, "could not make the OpenGL context current");
        pwglDeleteContext(hContext);
        ReleaseDC(hWnd, hDC);
        return false;
    }

    if (!LoadFunctions(szError, nErrorSize)) {
        pwglMakeCurrent(nullptr, nullptr);
        pwglDeleteContext(hContext);
        ReleaseDC(hWnd, hDC);
        return false;
    }
    pwglSwapIntervalEXT = (PFN_wglSwapIntervalEXT)pwglGetProcAddress("wglSwapIntervalEXT");

    pOut->hDC = hDC;
    pOut->hGLRC = hContext;
    return true;
}

void DestroyContext(Context* pContext, void* hWndVoid) {
    if (pContext->hGLRC) {
        pwglMakeCurrent(nullptr, nullptr);
        pwglDeleteContext((HGLRC)pContext->hGLRC);
    }
    if (pContext->hDC) {
        ReleaseDC((HWND)hWndVoid, (HDC)pContext->hDC);
    }
    pContext->hDC = nullptr;
    pContext->hGLRC = nullptr;
}

void SetSwapInterval(int nInterval) {
    if (pwglSwapIntervalEXT) {
        pwglSwapIntervalEXT(nInterval);
    }
}

bool SwapContextBuffers(const Context& rContext) {
    return SwapBuffers((HDC)rContext.hDC) != FALSE;
}

}  // namespace D2GL3

#endif  // _WIN32
