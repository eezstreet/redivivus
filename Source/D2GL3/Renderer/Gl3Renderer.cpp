// OpenGL 3.3 renderer shell (stage 2): a core-profile context on the game window, an off-screen
// framebuffer at the game's resolution that the game draws into, and a present step that stretches
// it to the window. Colour primitives (rects, lines) are drawn through a batched vertex stream;
// sprites, tiles and lighting arrive in later stages and are no-ops here.
#include "Source/D2Headers/d2_platform.h"

#if D2_OS_WIN && D2_TARGET_CLIENT

#include <windows.h>
#include <stdarg.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "Source/D2GL3/D2GL3.h"
#include "Source/D2GL3/Src/GlApi.h"
#include "Source/D2GL3/Src/GlState.h"
#include "Source/D2GL3/Core/RenderMath.h"
#include "Source/D2GL3/Core/RenderSprite.h"
#include "Source/D2Client/D2GfxSettingsStrc.h"
#include "Source/D2Client/Game/Draw.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/Fog/Fog.h"
#include "Source/globals/globals.h"

using namespace D2GL3::Core;
namespace gl = D2GL3::gl;

namespace D2GL3 {
namespace {

void __stdcall MouseMap(int bToGame, int* pX, int* pY);
int __stdcall VideoSetting(int nSetting, int bSet, const char* szValue, int nValue);

State* gpState = nullptr;
CRITICAL_SECTION gLock;
bool gbLockInit = false;

// ---- Shaders -----------------------------------------------------------------------------

const char kVertexShader[] =
    "#version 330 core\n"
    "layout(location = 0) in vec2 aPos;\n"
    "layout(location = 1) in vec2 aUV;\n"
    "layout(location = 2) in vec4 aColor;\n"
    "layout(location = 3) in float aSel;\n"
    "uniform vec2 uSize;\n"
    "out vec4 vColor;\n"
    "out vec2 vUV;\n"
    "flat out float vSel;\n"
    "void main() {\n"
    "    gl_Position = vec4(aPos.x / uSize.x * 2.0 - 1.0, 1.0 - aPos.y / uSize.y * 2.0, 0.0, 1.0);\n"
    "    vColor = aColor.bgra;\n"
    "    vUV = aUV;\n"
    "    vSel = aSel;\n"
    "}\n";

const char kFragmentShader[] =
    "#version 330 core\n"
    "in vec4 vColor;\n"
    "in vec2 vUV;\n"
    "flat in float vSel;\n"
    "uniform sampler2DArray uTex0;\n"
    "uniform sampler2DArray uTex1;\n"
    "uniform sampler2DArray uTex2;\n"
    "uniform sampler2DArray uTex3;\n"
    "uniform sampler2DArray uTex4;\n"
    "uniform sampler2D uText;\n"
    "uniform sampler2D uPalette;\n"
    "out vec4 oColor;\n"
    "void main() {\n"
    "    if (vSel < 0.0) { oColor = vColor; return; }\n"
    "    float cls = floor(vSel / 8192.0 + 0.5);\n"
    "    float layer = vSel - cls * 8192.0;\n"
    "    if (cls > 5.5) { oColor = vec4(vColor.rgb, vColor.a * texture(uText, vUV).r); return; }\n"
    "    float idx;\n"
    "    if (cls < 1.5) idx = texture(uTex0, vec3(vUV, layer)).r;\n"
    "    else if (cls < 2.5) idx = texture(uTex1, vec3(vUV, layer)).r;\n"
    "    else if (cls < 3.5) idx = texture(uTex2, vec3(vUV, layer)).r;\n"
    "    else if (cls < 4.5) idx = texture(uTex3, vec3(vUV, layer)).r;\n"
    "    else idx = texture(uTex4, vec3(vUV, layer)).r;\n"
    "    if (idx < 0.5 / 255.0) discard;\n"
    "    vec3 rgb = texelFetch(uPalette, ivec2(int(idx * 255.0 + 0.5), 0), 0).rgb;\n"
    "    oColor = vec4(rgb * vColor.rgb, vColor.a);\n"
    "}\n";

GLuint CompileShader(GLenum eType, const char* szSource) {
    GLuint nShader = gl::CreateShader(eType);
    gl::ShaderSource(nShader, 1, &szSource, nullptr);
    gl::CompileShader(nShader);
    GLint nOk = 0;
    gl::GetShaderiv(nShader, GL_COMPILE_STATUS, &nOk);
    if (!nOk) {
        char szLog[512] = {};
        gl::GetShaderInfoLog(nShader, sizeof(szLog) - 1, nullptr, szLog);
        LogGl("OpenGL shader failed to compile: %s", szLog);
        gl::DeleteShader(nShader);
        return 0;
    }
    return nShader;
}

bool BuildProgram(State* p) {
    GLuint nVs = CompileShader(GL_VERTEX_SHADER, kVertexShader);
    GLuint nFs = CompileShader(GL_FRAGMENT_SHADER, kFragmentShader);
    if (!nVs || !nFs) {
        return false;
    }
    p->nProgram = gl::CreateProgram();
    gl::AttachShader(p->nProgram, nVs);
    gl::AttachShader(p->nProgram, nFs);
    gl::LinkProgram(p->nProgram);
    gl::DeleteShader(nVs);
    gl::DeleteShader(nFs);
    GLint nOk = 0;
    gl::GetProgramiv(p->nProgram, GL_LINK_STATUS, &nOk);
    if (!nOk) {
        char szLog[512] = {};
        gl::GetProgramInfoLog(p->nProgram, sizeof(szLog) - 1, nullptr, szLog);
        LogGl("OpenGL program failed to link: %s", szLog);
        return false;
    }
    p->nSizeUniform = gl::GetUniformLocation(p->nProgram, "uSize");
    gl::UseProgram(p->nProgram);
    gl::Uniform1i(gl::GetUniformLocation(p->nProgram, "uTex0"), 0);
    gl::Uniform1i(gl::GetUniformLocation(p->nProgram, "uTex1"), 1);
    gl::Uniform1i(gl::GetUniformLocation(p->nProgram, "uTex2"), 2);
    gl::Uniform1i(gl::GetUniformLocation(p->nProgram, "uPalette"), 3);
    gl::Uniform1i(gl::GetUniformLocation(p->nProgram, "uTex3"), 4);
    gl::Uniform1i(gl::GetUniformLocation(p->nProgram, "uTex4"), 5);
    gl::Uniform1i(gl::GetUniformLocation(p->nProgram, "uText"), 6);
    return true;
}

// ---- Targets -----------------------------------------------------------------------------

void DestroyTarget(State* p) {
    if (p->nFbo) {
        gl::DeleteFramebuffers(1, &p->nFbo);
        p->nFbo = 0;
    }
    if (p->nFboTexture) {
        gl::DeleteTextures(1, &p->nFboTexture);
        p->nFboTexture = 0;
    }
}

bool CreateTarget(State* p) {
    DestroyTarget(p);
    gl::GenTextures(1, &p->nFboTexture);
    gl::BindTexture(GL_TEXTURE_2D, p->nFboTexture);
    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, p->nWidth, p->nHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl::GenFramebuffers(1, &p->nFbo);
    gl::BindFramebuffer(GL_FRAMEBUFFER, p->nFbo);
    gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, p->nFboTexture, 0);
    const bool bOk = gl::CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    if (!bOk) {
        LogGl("OpenGL framebuffer is incomplete (%s)", "game target");
    }
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    return bOk;
}

void SetResolution(State* p, int nResolutionMode) {
    // One table for every renderer: D2gfx knows the size of each mode (mode 2 may be a custom size).
    int nWidth = 800;
    int nHeight = 600;
    D2gfx::D2GFX::D2GFX_GetWindowSizeByResolutionMode(nResolutionMode, &nWidth, &nHeight);
    p->nWidth = nWidth;
    p->nHeight = nHeight;
    RENDERER_nWindowWidth = p->nWidth;
    RENDERER_nWindowHeight = p->nHeight;
    PerspectiveSetWindow(&p->persp, p->nWidth, p->nHeight);
}

void FillRect(State* p, int nX0, int nY0, int nX1, int nY1, uint8_t nColor, int nDrawMode) {
    // Same clamping as the software renderer: the right and bottom edges are exclusive and
    // the last pixel column/row of the screen is never reached.
    const int nL = nX0 < 0 ? 0 : (nX0 > p->nWidth - 1 ? p->nWidth - 1 : nX0);
    const int nR = nX1 < 0 ? 0 : (nX1 > p->nWidth - 1 ? p->nWidth - 1 : nX1);
    const int nT = nY0 < 0 ? 0 : (nY0 > p->nHeight - 1 ? p->nHeight - 1 : nY0);
    const int nB = nY1 < 0 ? 0 : (nY1 > p->nHeight - 1 ? p->nHeight - 1 : nY1);
    if (nL == nR || nT == nB) {
        return;
    }
    const DrawModeInfo mode = SpriteDrawMode(nDrawMode < 0 || nDrawMode > 7 ? 5 : nDrawMode);
    const uint32_t dwColor = PaletteColor(p, nColor, mode.byAlpha);
    GlVertex* v = Reserve(p, GL_TRIANGLES, mode.eBlend, 6);
    const float fL = (float)nL, fR = (float)nR, fT = (float)nT, fB = (float)nB;
    v[0] = { fL, fT, 0, 0, dwColor, -1.0f };
    v[1] = { fL, fB, 0, 0, dwColor, -1.0f };
    v[2] = { fR, fB, 0, 0, dwColor, -1.0f };
    v[3] = { fL, fT, 0, 0, dwColor, -1.0f };
    v[4] = { fR, fB, 0, 0, dwColor, -1.0f };
    v[5] = { fR, fT, 0, 0, dwColor, -1.0f };
}

void StrokeLine(State* p, int nX0, int nY0, int nX1, int nY1, uint8_t nColor) {
    const uint32_t dwColor = PaletteColor(p, nColor, 0xff);
    GlVertex* v = Reserve(p, GL_LINES, kBlendOpaque, 2);
    // Pixel centres, so a line along a row covers exactly that row.
    v[0] = { (float)nX0 + 0.5f, (float)nY0 + 0.5f, 0, 0, dwColor, -1.0f };
    v[1] = { (float)nX1 + 0.5f, (float)nY1 + 0.5f, 0, 0, dwColor, -1.0f };
}

void BeginFrameState(State* p, bool bClear, uint8_t nR, uint8_t nG, uint8_t nB) {
    gl::BindFramebuffer(GL_FRAMEBUFFER, p->nFbo);
    gl::Viewport(0, 0, p->nWidth, p->nHeight);
    gl::Disable(GL_SCISSOR_TEST);
    gl::UseProgram(p->nProgram);
    gl::Uniform2f(p->nSizeUniform, (float)p->nWidth, (float)p->nHeight);
    gl::BindVertexArray(p->nVao);
    gl::BindBuffer(GL_ARRAY_BUFFER, p->nVbo);
    SpritesBind();
    TilesBind();
    TextBind();
    TextBeginFrame();
    p->nVertices = 0;
    if (bClear) {
        gl::ClearColor(nR / 255.0f, nG / 255.0f, nB / 255.0f, 1.0f);
        gl::Clear(GL_COLOR_BUFFER_BIT);
    }
}

// ---- The renderer table ------------------------------------------------------------------

BOOL __fastcall Initialize(HINSTANCE) {
    return 1;
}

BOOL __fastcall InitPerspective(D2GfxSettingsStrc* pSettings, ::D2GfxHelperStrc* pHelpers) {
    pD2GFXRenderedDataStrc = pSettings;
    D2GfxRendereInitFunctionsStrc = pHelpers;
    if (!gpState) {
        gpState = new State();
        PerspectiveInit(&gpState->persp);
        LightTableInit(&gpState->lightTable);
    }
    if (!gbLockInit) {
        InitializeCriticalSection(&gLock);
        gbLockInit = true;
    }
    return 1;
}

BOOL __fastcall Release() {
    if (gbLockInit) {
        DeleteCriticalSection(&gLock);
        gbLockInit = false;
    }
    delete gpState;
    gpState = nullptr;
    return 1;
}

BOOL __fastcall CreateRenderWindow(HWND hWnd, int nResolutionMode) {
    State* p = gpState;
    char szError[256] = {};
    p->hWnd = hWnd;
    gnGlideWindowHandle = hWnd;
    SetResolution(p, nResolutionMode);
    if (!CreateContext(hWnd, &p->ctx, szError, sizeof(szError))) {
        LogGl("OpenGL renderer: %s", szError);
        MessageBoxA(hWnd, szError, "Diablo II - OpenGL renderer", MB_ICONERROR);
        return 0;
    }
    p->bContext = true;
    LogGl("OpenGL renderer: %s", (const char*)gl::GetString(GL_RENDERER));

    gl::GenVertexArrays(1, &p->nVao);
    gl::BindVertexArray(p->nVao);
    gl::GenBuffers(1, &p->nVbo);
    gl::BindBuffer(GL_ARRAY_BUFFER, p->nVbo);
    gl::BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(p->aVertices), nullptr, GL_STREAM_DRAW);
    gl::EnableVertexAttribArray(0);
    gl::VertexAttribPointer(0, 2, GL_FLOAT, 0, sizeof(GlVertex), (const void*)offsetof(GlVertex, fX));
    gl::EnableVertexAttribArray(1);
    gl::VertexAttribPointer(1, 2, GL_FLOAT, 0, sizeof(GlVertex), (const void*)offsetof(GlVertex, fU));
    gl::EnableVertexAttribArray(2);
    gl::VertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, 1, sizeof(GlVertex), (const void*)offsetof(GlVertex, dwDiffuse));
    gl::EnableVertexAttribArray(3);
    gl::VertexAttribPointer(3, 1, GL_FLOAT, 0, sizeof(GlVertex), (const void*)offsetof(GlVertex, fSel));

    if (!BuildProgram(p) || !CreateTarget(p) || !SpritesInit(p) || !TilesInit(p) || !TextInit() || !PostInit(p)) {
        MessageBoxA(hWnd, "The OpenGL renderer could not set up its shaders or framebuffer. See the log.",
                    "Diablo II - OpenGL renderer", MB_ICONERROR);
        return 0;
    }
    SetSwapInterval(pD2GFXRenderedDataStrc && pD2GFXRenderedDataStrc->bVSync ? 1 : 0);
    ImGuiInit(p);  // the cheat menu; without it the game runs, only the menu is missing
    D2gfx::D2GFX::D2GFX_SetMouseMapHook(&MouseMap);
    D2gfx::D2GFX::D2GFX_SetVideoSettingHook(&VideoSetting);
    return 1;
}

BOOL __stdcall DestroyRenderWindow() {
    State* p = gpState;
    D2gfx::D2GFX::D2GFX_SetMouseMapHook(nullptr);
    D2gfx::D2GFX::D2GFX_SetVideoSettingHook(nullptr);
    if (p && p->bContext) {
        ImGuiShutdown();
        PostShutdown();
        TextShutdown();
        TilesShutdown();
        SpritesShutdown();
        DestroyTarget(p);
        if (p->nVbo) {
            gl::DeleteBuffers(1, &p->nVbo);
        }
        if (p->nVao) {
            gl::DeleteVertexArrays(1, &p->nVao);
        }
        if (p->nProgram) {
            gl::DeleteProgram(p->nProgram);
        }
        p->nVbo = p->nVao = p->nProgram = 0;
        DestroyContext(&p->ctx, p->hWnd);
        p->bContext = false;
    }
    return 1;
}

void __fastcall EndCutScene(HWND, int, int nWindowState) {
    EnterCriticalSection(&gLock);
    gnRenderState = nWindowState;
    LeaveCriticalSection(&gLock);
}

BOOL __fastcall BeginScene(BOOL bClear, BYTE nRed, BYTE nGreen, BYTE nBlue) {
    if (gnRenderState) {
        return 0;
    }
    EnterCriticalSection(&gLock);
    BeginFrameState(gpState, bClear != 0, nRed, nGreen, nBlue);
    return 1;
}

BOOL __fastcall EndScene1() {
    Flush(gpState);
    LeaveCriticalSection(&gLock);
    return 1;
}

// The settings the ESC menu changes in game (see D2GFX_SetVideoSettingHook): vertical sync, and the colour grading
// LUT, whose name is szValue ("" for none).
int __stdcall VideoSetting(int nSetting, int bSet, const char* szValue, int nValue) {
    if (nSetting == D2gfx::D2GFX::D2GFX_VIDEO_VSYNC) {
        if (bSet && pD2GFXRenderedDataStrc) {
            pD2GFXRenderedDataStrc->bVSync = nValue != 0;
            SetSwapInterval(nValue ? 1 : 0);
        }
        return pD2GFXRenderedDataStrc && pD2GFXRenderedDataStrc->bVSync;
    }
    if (nSetting == D2gfx::D2GFX::D2GFX_VIDEO_ACT) {  // the act changed (1-5); only matters while the LUT is "act"
        if (bSet && GetSettings().nAct != nValue) {
            GetSettings().nAct = nValue;
            if (gpState && !_stricmp(GetSettings().szLut, "act")) {
                PostReload(gpState);
            }
        }
        return GetSettings().nAct;
    }
    if (nSetting == D2gfx::D2GFX::D2GFX_VIDEO_LUT) {
        if (bSet && gpState) {
            strncpy(GetSettings().szLut, szValue ? szValue : "", sizeof(GetSettings().szLut) - 1);
            PostReload(gpState);
        }
        return GetSettings().szLut[0] != 0 && GetSettings().nLutStrength > 0;
    }
    return -1;
}

// The mouse between window and game coordinates (see D2GFX_SetMouseMapHook). A window position is clamped
// into the frame, so the game cursor stops at the frame's edge when the mouse is in a black bar.
void __stdcall MouseMap(int bToGame, int* pX, int* pY) {
    State* p = gpState;
    RECT rcClient = {};
    if (!p || !p->hWnd || !GetClientRect(p->hWnd, &rcClient)) {
        return;
    }
    int nRX, nRY, nRW, nRH;
    PresentRect(p, rcClient.right - rcClient.left, rcClient.bottom - rcClient.top, &nRX, &nRY, &nRW, &nRH);
    if (bToGame) {
        const int nX = (int)(((long long)(*pX - nRX)) * p->nWidth / nRW);
        const int nY = (int)(((long long)(*pY - nRY)) * p->nHeight / nRH);
        *pX = nX < 0 ? 0 : (nX >= p->nWidth ? p->nWidth - 1 : nX);
        *pY = nY < 0 ? 0 : (nY >= p->nHeight ? p->nHeight - 1 : nY);
    } else {
        // The centre of the game pixel, so mapping back gives the same pixel.
        *pX = nRX + (int)(((long long)(*pX) * 2 + 1) * nRW / (2 * p->nWidth));
        *pY = nRY + (int)(((long long)(*pY) * 2 + 1) * nRH / (2 * p->nHeight));
    }
}

// The game's cursor again, over the overlay (see D2GFX_SetOverlayCursorHook): drawn into the window's default framebuffer, in
// the rectangle the game's frame was stretched to.
void DrawOverlayCursor(State* p, int nClientW, int nClientH) {
    if (!D2gfx::D2GFX::D2GFX_OverlayCursorActive()) {
        return;
    }
    int nRX, nRY, nRW, nRH;
    PresentRect(p, nClientW, nClientH, &nRX, &nRY, &nRW, &nRH);
    BeginFrameState(p, false, 0, 0, 0);
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl::Viewport(nRX, nRY, nRW, nRH);
    D2gfx::D2GFX::D2GFX_DrawOverlayCursor();
    Flush(p);
}

// Stretches the game's frame to the window's client area and swaps.
BOOL __fastcall EndScene2() {
    State* p = gpState;
    RECT rcClient = {};
    GetClientRect(p->hWnd, &rcClient);
    const int nClientW = rcClient.right - rcClient.left;
    const int nClientH = rcClient.bottom - rcClient.top;
    if (nClientW <= 0 || nClientH <= 0) {
        return 1;
    }
    if (!PostPresent(p, nClientW, nClientH)) {
        int nRX, nRY, nRW, nRH;
        PresentRect(p, nClientW, nClientH, &nRX, &nRY, &nRW, &nRH);
        gl::BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        gl::Disable(GL_SCISSOR_TEST);
        if (nRW != nClientW || nRH != nClientH) {
            gl::ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            gl::Clear(GL_COLOR_BUFFER_BIT);
        }
        gl::BindFramebuffer(GL_READ_FRAMEBUFFER, p->nFbo);
        gl::BlitFramebuffer(0, 0, p->nWidth, p->nHeight, nRX, nRY, nRX + nRW, nRY + nRH, GL_COLOR_BUFFER_BIT,
                            nRW >= p->nWidth ? GL_NEAREST : GL_LINEAR);  // nearest when scaling up, smoothed only when shrinking
    }
    ImGuiRender(p, nClientW, nClientH);
    DrawOverlayCursor(p, nClientW, nClientH);
    SwapContextBuffers(p->ctx);
    // Windowed, the compositor lets the driver queue several finished frames, so what is on screen can
    // be 2-3 frames behind the game. Waiting for the swap to complete keeps the queue at one.
    gl::Finish();
    return 1;
}

BOOL __fastcall ResizeWindow(HWND, BOOL nResolutionMode) {
    State* p = gpState;
    SetResolution(p, nResolutionMode);
    if (!p->bContext) {
        return 1;
    }
    const BOOL bOk = CreateTarget(p);
    PostResize(p);
    return bOk;
}

// Top-down RGB, width * height * 3, like the other renderers' back buffers.
BOOL __fastcall GetBackBuffer(BYTE* pBuffer) {
    State* p = gpState;
    if (!p || !p->bContext) {
        return 0;
    }
    Flush(p);
    gl::BindFramebuffer(GL_READ_FRAMEBUFFER, p->nFbo);
    gl::PixelStorei(GL_PACK_ALIGNMENT, 1);
    const size_t nRow = (size_t)p->nWidth * 3;
    for (int y = 0; y < p->nHeight; y++) {
        gl::ReadPixels(0, p->nHeight - 1 - y, p->nWidth, 1, GL_RGB, GL_UNSIGNED_BYTE, pBuffer + nRow * y);
    }
    return 1;
}

BOOL __fastcall ActivateWindow(BOOL) {
    return 0;
}

BOOL __fastcall SetOption(int nOption, intptr_t nValue) {
    if (nOption == 8) {  // windowed, set before Initialize
        if (gpState) {
            gpState->bWindowed = nValue != 0;
        }
        return 1;
    }
    if (nOption == 0xb) {  // the in-game contrast option: how much of the brightness ramp is linear
        if (gpState) {
            gpState->nOptionD3D = (int)nValue;
        }
        PostSetContrast((int)nValue);
        return 1;
    }
    return 0;
}

bool gbCutscenePlaying = false;

BOOL __stdcall BeginCutScene() { return gnRenderState ? 0 : 1; }
void __fastcall PlayCutScene(char* szFile, int nResolutionMode, fnBinkFrameCallback pfnFrame) {
    gbCutscenePlaying = true;
    PlayBinkVideo(gpState, szFile, nResolutionMode, pfnFrame);
    gbCutscenePlaying = false;
}
BOOL __fastcall CheckCutScene() { return gbCutscenePlaying; }
void __fastcall DecodeSmacker(char*, D2SmackerContextStrc*, int) {}
void __fastcall PlayerSmacker(D2SmackerContextStrc*) {}
void __fastcall CloseSmacker(D2SmackerContextStrc*) {}

int* __fastcall GetRenderStatistics() {
    return gpState ? gpState->aStatistics : nullptr;
}

int __fastcall GetScreenSize(int* pWidth, int* pHeight) {
    *pWidth = gpState->nWidth;
    *pHeight = gpState->nHeight;
    return gpState->nWidth;
}

void __fastcall UpdateScaleFactor(int) {}
void __fastcall SetGamma(int nGamma) { PostSetGamma(nGamma); }
int __fastcall CheckGamma() { return 1; }

void __fastcall SetPerspectiveScale(int nX, int nY) {
    PerspectiveSetOrigin(&gpState->persp, nX, nY);
}

void __fastcall AdjustPerspectivePosition(int nX, int nY, int nBias, int* pX, int* pY) {
    PerspectiveAdjustPosition(&gpState->persp, nX, nY, nBias, pX, pY);
}

void __fastcall PerspectiveScalePosition(int nX, int nY, int nAngle, int* pX, int* pY, BOOL bOrder) {
    D2GL3::Core::PerspectiveScalePosition(&gpState->persp, nX, nY, nAngle, pX, pY, bOrder != 0);
}

void __fastcall SetDefaultPerspectiveFactor() {
    PerspectiveSetDefaultScale(&gpState->persp);
}

void __fastcall SetPalette(LPPALETTEENTRY pPalette) {
    for (int i = 0; i < 256; i++) {
        gpState->aPalette[i][0] = pPalette[i].peRed;
        gpState->aPalette[i][1] = pPalette[i].peGreen;
        gpState->aPalette[i][2] = pPalette[i].peBlue;
    }
    gpState->bPaletteDirty = true;
}

void __fastcall SetPaletteTable(BYTE** ppTable) {
    memcpy(gpState->apPaletteTable, ppTable, sizeof(gpState->apPaletteTable));
    gpPaletteTable = gpState->apPaletteTable;
}

void __fastcall SetGlobalLight(int nRed, int nGreen, int nBlue) {
    gpState->nGlobalLight[0] = nRed;
    gpState->nGlobalLight[1] = nGreen;
    gpState->nGlobalLight[2] = nBlue;
}

// ---- Colour primitives -------------------------------------------------------------------

void __fastcall DrawRect(RECT* pRect, BYTE nColor) {
    State* p = gpState;
    StrokeLine(p, pRect->left, pRect->top, pRect->right, pRect->top, nColor);
    StrokeLine(p, pRect->right, pRect->top, pRect->right, pRect->bottom, nColor);
    StrokeLine(p, pRect->right, pRect->bottom, pRect->left, pRect->bottom, nColor);
    StrokeLine(p, pRect->left, pRect->bottom, pRect->left, pRect->top, nColor);
}

void __fastcall DrawRectEx(RECT* pRect, BYTE nColor) {
    DrawRect(pRect, nColor);
}

void __fastcall DrawSolidRect(RECT* pRect, BYTE nColor) {
    FillRect(gpState, pRect->left, pRect->top, pRect->right, pRect->bottom, nColor, 5);
}

void __fastcall DrawSolidSquare(POINT* pPoint, BYTE nSize, BYTE nColor) {
    if (nSize) {
        const int n = nSize - 1;
        FillRect(gpState, pPoint->x - n, pPoint->y - n, pPoint->x + 1 + n, pPoint->y + 1 + n, nColor, 5);
    }
}

void __fastcall DrawSolidRectEx(int nX0, int nY0, int nX1, int nY1, BYTE nColor, DRAWMODE nDrawMode) {
    FillRect(gpState, nX0, nY0, nX1, nY1, nColor, (int)nDrawMode);
}

void __fastcall DrawSolidRectAlpha(int nX0, int nY0, int nX1, int nY1, DWORD dwColor, BYTE nAlpha) {
    // The software renderer has four levels; so does this.
    int nMode;
    if (nAlpha >= 0xc0) {
        nMode = 5;
    } else if (nAlpha >= 0x80) {
        nMode = 2;
    } else if (nAlpha >= 0x40) {
        nMode = 1;
    } else if (nAlpha > 0) {
        nMode = 0;
    } else {
        return;
    }
    FillRect(gpState, nX0, nY0, nX1, nY1, (uint8_t)dwColor, nMode);
}

void __fastcall DrawLine(int nX0, int nY0, int nX1, int nY1, BYTE nColor, BYTE) {
    StrokeLine(gpState, nX0, nY0, nX1, nY1, nColor);
}

void __fastcall ClearScreen(BOOL bPartial) {
    State* p = gpState;
    Flush(p);
    gl::Enable(GL_SCISSOR_TEST);
    // On a screen larger than the HUD canvas the world is drawn behind the bottom bar, so there is no bar to spare.
    const bool bBar = bPartial && p->nWidth <= 800 && p->nHeight <= 600;
    gl::Scissor(0, bBar ? 0x2f : 0, p->nWidth, bBar ? p->nHeight - 0x2f : p->nHeight);
    gl::ClearColor(0, 0, 0, 1);
    gl::Clear(GL_COLOR_BUFFER_BIT);
    gl::Disable(GL_SCISSOR_TEST);
}

void __fastcall DrawLight(DWORD*, DWORD*, int, int) {}
void __fastcall DebugFillBackBuffer(int, int) {}
void __fastcall ClearCaches() {}

}  // namespace

void PresentRect(const State* p, int nClientW, int nClientH, int* pX, int* pY, int* pW, int* pH) {
    // Fit the frame inside the window with its aspect; a window of the frame's own shape gets it back exactly.
    int nW = nClientW;
    int nH = (int)((long long)nClientW * p->nHeight / p->nWidth);
    if (nH > nClientH) {
        nH = nClientH;
        nW = (int)((long long)nClientH * p->nWidth / p->nHeight);
    }
    *pW = nW > 0 ? nW : 1;
    *pH = nH > 0 ? nH : 1;
    *pX = (nClientW - *pW) / 2;
    *pY = (nClientH - *pH) / 2;
}

State* GetState() { return gpState; }

D2RendererFunctionsStrc FunctionTable = {
    /* .nfpInitialize = */ &Initialize,
    /* .nfpInitPerspective = */ &InitPerspective,
    /* .nfpRelease = */ &Release,
    /* .nfpCreateWindow = */ &CreateRenderWindow,
    /* .nfpDestroyWindow = */ &DestroyRenderWindow,
    /* .nfpEndCutScene = */ &EndCutScene,
    /* .nfpBeginScene = */ &BeginScene,
    /* .fpEndScene1 = */ &EndScene1,
    /* .fpEndScene2 = */ &EndScene2,
    /* .nfpResizeWindow = */ &ResizeWindow,
    /* .nfpGetBackBuffer = */ &GetBackBuffer,
    /* .nfpActivateWindow = */ &ActivateWindow,
    /* .nfpSetOption = */ &SetOption,
    /* .nfpBeginCutScene = */ &BeginCutScene,
    /* .nfpPlayCutScene = */ &PlayCutScene,
    /* .nfpCheckCutScene = */ &CheckCutScene,
    /* .nfpDecodeSmacker = */ &DecodeSmacker,
    /* .nfpPlayerSmacker = */ &PlayerSmacker,
    /* .nfpCloseSmacker = */ &CloseSmacker,
    /* .nfpGetRenderStatistics = */ &GetRenderStatistics,
    /* .nfpGetScreenSize = */ &GetScreenSize,
    /* .nfpUpdateScaleFactor = */ &UpdateScaleFactor,
    /* .nfpSetGamma = */ &SetGamma,
    /* .nfpCheckGamma = */ &CheckGamma,
    /* .nfpSetPerspectiveScale = */ &SetPerspectiveScale,
    /* .nfpAdjustPerspectivePosition = */ &AdjustPerspectivePosition,
    /* .nfpPerspectiveScalePosition = */ &PerspectiveScalePosition,
    /* .nfpSetDefaultPerspectiveFactor = */ &SetDefaultPerspectiveFactor,
    /* .nfpSetPalette = */ &SetPalette,
    /* .nfpSetPaletteTable = */ &SetPaletteTable,
    /* .nfpSetGlobalLight = */ &SetGlobalLight,
    /* .nfpDrawGroundTile = */ &DrawGroundTile,
    /* .nfpDrawPerspectiveImage = */ &DrawPerspectiveImage,
    /* .nfpDrawImage = */ &DrawImage,
    /* .nfpDrawShiftedImage = */ &DrawShiftedImage,
    /* .nfpDrawVerticalCropImage = */ &DrawVerticalCropImage,
    /* .nfpDrawShadow = */ &DrawShadow,
    /* .nfpDrawImageFast = */ &DrawImageFast,
    /* .nfpDrawClippedImage = */ &DrawClippedImage,
    /* .nfpDrawWallTile = */ &DrawWallTile,
    /* .nfpDrawTransWallTile = */ &DrawTransWallTile,
    /* .nfpDrawShadowTile = */ &DrawShadowTile,
    /* .nfpDrawRect = */ &DrawRect,
    /* .nfpDrawRectEx = */ &DrawRectEx,
    /* .nfpDrawSolidRect = */ &DrawSolidRect,
    /* .nfpDrawSolidSquare = */ &DrawSolidSquare,
    /* .nfpDrawSolidRectEx = */ &DrawSolidRectEx,
    /* .nfpDrawSolidRectAlpha = */ &DrawSolidRectAlpha,
    /* .nfpDrawLine = */ &DrawLine,
    /* .nfpClearScreen = */ &ClearScreen,
    /* .nfpDrawString = */ &DrawString,
    /* .nfpDrawLight = */ &DrawLight,
    /* .nfpDebugFillBackBuffer = */ &DebugFillBackBuffer,
    /* .nfpClearCaches = */ &ClearCaches,
};

bool Probe(char* szError, int nErrorSize) {
    WNDCLASSA sClass = {};
    sClass.style = CS_OWNDC;
    sClass.lpfnWndProc = DefWindowProcA;
    sClass.hInstance = GetModuleHandleA(nullptr);
    sClass.lpszClassName = "RedivivusGlProbe";
    RegisterClassA(&sClass);
    HWND hWnd = CreateWindowExA(0, sClass.lpszClassName, "", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, sClass.hInstance, nullptr);
    bool bOk = false;
    if (hWnd) {
        Context sContext = {};
        bOk = CreateContext(hWnd, &sContext, szError, (size_t)nErrorSize);
        if (bOk) {
            DestroyContext(&sContext, hWnd);
        }
        DestroyWindow(hWnd);
    } else if (nErrorSize > 0) {
        snprintf(szError, (size_t)nErrorSize, "could not create a window to try OpenGL");
    }
    UnregisterClassA(sClass.lpszClassName, sClass.hInstance);
    return bOk;
}

}  // namespace D2GL3

#endif  // D2_OS_WIN && D2_TARGET_CLIENT
