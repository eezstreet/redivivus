// Bink cutscenes for the OpenGL 3.3 renderer. The Bink library decodes each frame into a CPU buffer;
// the frame is uploaded to a texture and blitted, aspect-correct, to the window (not through the
// game's framebuffer, which is only the size of the game's resolution).
#include "Source/D2Headers/d2_platform.h"

#if D2_OS_WIN && D2_TARGET_CLIENT

#include <windows.h>
#include <stdlib.h>

#include "Source/D2GL3/Src/GlApi.h"
#include "Source/D2GL3/Src/GlState.h"
#include "Source/D2Sound/D2Sound.h"
#include "Source/Fog/Fog.h"
#include "Source/globals/globals.h"

namespace gl = D2GL3::gl;

namespace D2GL3 {
namespace {

// BinkCopyToBuffer surface type: 32 bits, bytes in R,G,B,x order (what GL_RGBA reads).
constexpr uint32_t kBinkSurface32R = 4;

// Blits the decoded frame (top-down RGBA) to the window, letterboxed.
void PresentFrame(State* p, GLuint nTexture, GLuint nReadFbo, int nVideoW, int nVideoH) {
    RECT rcClient = {};
    GetClientRect(p->hWnd, &rcClient);
    const int nClientW = rcClient.right - rcClient.left;
    const int nClientH = rcClient.bottom - rcClient.top;
    if (nClientW <= 0 || nClientH <= 0) {
        return;
    }

    // Largest size that fits with the video's aspect; whole-number scales stay pixel-exact.
    int nScale100 = (int)(100.0 * nClientW / nVideoW);
    const int nScaleH100 = (int)(100.0 * nClientH / nVideoH);
    nScale100 = nScaleH100 < nScale100 ? nScaleH100 : nScale100;
    if (nScale100 >= 100) {
        nScale100 -= nScale100 % 100;
    }
    const int nDstW = nVideoW * nScale100 / 100;
    const int nDstH = nVideoH * nScale100 / 100;
    const int nDstX = (nClientW - nDstW) / 2;
    const int nDstY = (nClientH - nDstH) / 2;

    gl::BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    gl::Disable(GL_SCISSOR_TEST);
    gl::Viewport(0, 0, nClientW, nClientH);
    gl::ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl::Clear(GL_COLOR_BUFFER_BIT);

    gl::BindFramebuffer(GL_READ_FRAMEBUFFER, nReadFbo);
    // The frame is stored top row first and GL's rows run bottom-up, so the destination is flipped.
    gl::BlitFramebuffer(0, 0, nVideoW, nVideoH, nDstX, nDstY + nDstH, nDstX + nDstW, nDstY, GL_COLOR_BUFFER_BIT,
                        nScale100 >= 100 ? GL_NEAREST : GL_LINEAR);
    SwapContextBuffers(p->ctx);
    (void)nTexture;
}

}  // namespace

// Plays a .bik until it ends or the player presses a key or a mouse button. nAudioMode is the
// caller's 0-3 selector for the soundtrack mix; pfnFrame is called once per loop turn.
void PlayBinkVideo(State* p, char* szVideoPath, int nAudioMode, fnBinkFrameCallback pfnFrame) {
    if (!p || !p->bContext || gnRenderState) {
        return;
    }
    Flush(p);

    BinkSetSoundSystem(BinkOpenDirectSound, 0);
    HANDLE hFile = nullptr;
    Storm::Source::SFile::SFileOpenFileEx(nullptr, szVideoPath, Fog::Source::SFile::GetUseDirectCommand() ? 5 : 4, &hFile);
    if (!hFile) {
        return;
    }

    uint32_t dwOpenFlags = 0x800000;
    switch (nAudioMode) {
        case 1: dwOpenFlags = 0x30800000; break;
        case 2: dwOpenFlags = 0x10800000; break;
        case 3: dwOpenFlags = 0x40800000; break;
    }
    BINK* pBink = (BINK*)BinkOpen(hFile, dwOpenFlags);
    if (!pBink) {
        CloseHandle(hFile);
        return;
    }

    const int nW = (int)pBink->Width;
    const int nH = (int)pBink->Height;
    uint8_t* aFrame = (uint8_t*)GlAlloc((size_t)nW * nH * 4);

    GLuint nTexture = 0;
    GLuint nReadFbo = 0;
    gl::GenTextures(1, &nTexture);
    gl::BindTexture(GL_TEXTURE_2D, nTexture);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl::PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, nW, nH, 0, GL_RGBA, GL_UNSIGNED_BYTE, aFrame);
    gl::GenFramebuffers(1, &nReadFbo);
    gl::BindFramebuffer(GL_READ_FRAMEBUFFER, nReadFbo);
    gl::FramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, nTexture, 0);

    bool bSkip = false;
    bool bQuit = false;
    bool bEnded = false;
    const DWORD dwMinEnd = GetTickCount() + 500;  // the game's own grace period before it honours "ended"
    MSG sMsg;
    while (!gnRenderState && !bSkip && !bQuit && !(bEnded && GetTickCount() >= dwMinEnd)) {
        if (pfnFrame) {
            pfnFrame();
        }
        if (PeekMessageA(&sMsg, nullptr, 0, 0, PM_REMOVE)) {
            switch (sMsg.message) {
                case WM_QUIT:
                    bQuit = true;
                    break;
                case WM_CHAR:
                case WM_LBUTTONDOWN:
                case WM_RBUTTONDOWN:
                case WM_MBUTTONDOWN:
                    bSkip = true;
                    break;
            }
            TranslateMessage(&sMsg);
            DispatchMessageA(&sMsg);
        } else if (!BinkWait(pBink)) {
            BinkDoFrame(pBink);
            BinkCopyToBuffer(pBink, aFrame, nW * 4, (uint32_t)nH, 0, 0, kBinkSurface32R);
            gl::BindTexture(GL_TEXTURE_2D, nTexture);
            gl::TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, nW, nH, GL_RGBA, GL_UNSIGNED_BYTE, aFrame);
            PresentFrame(p, nTexture, nReadFbo, nW, nH);
            if (pBink->FrameNum == pBink->Frames) {
                bEnded = true;
            } else {
                BinkNextFrame(pBink);
            }
        } else {
            Sleep(1);
        }
    }

    D2Sound::Src::D2SoundSmp::SOUNDSMP_SetGlobalVolume(0);
    BinkClose(pBink);
    CloseHandle(hFile);
    D2Sound::Src::D2SoundSmp::SOUNDSMP_SetGlobalVolume(0xff);

    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl::DeleteFramebuffers(1, &nReadFbo);
    gl::DeleteTextures(1, &nTexture);
    GlFree(aFrame);
    if (bQuit) {
        exit(-1);
    }
}

}  // namespace D2GL3

#endif
