// The cheat menu's Dear ImGui context for the OpenGL 3.3 renderer (3rdparty/imgui, built as the library "imgui").
//
// The renderer owns the context. Each frame, after the game's frame is in the window and before the swap, it starts an ImGui
// frame, calls the overlay draw hook that the client installs (D2GFX_SetOverlayDrawHook: the cheat menu's widgets), and draws
// the result over the window at the window's own resolution. The window procedure offers every message to ImGuiInputHook first
// (D2GFX_SetOverlayInputHook), so a click on the menu does not walk the character.
#include "Source/D2GL3/Src/GlState.h"

#if D2_OS_WIN && D2_TARGET_CLIENT

#include <windows.h>

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_opengl3.h"

#include "Source/D2GL3/Src/GlApi.h"
#include "Source/D2gfx/D2gfx.public.h"

// Defined by imgui_impl_win32.cpp; declared there only under #if 0.
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace gl = D2GL3::gl;

namespace D2GL3 {

static bool gbImGuiReady = false;

// Offered every window message before the game sees it. Returns nonzero for a message the menu used.
static int __stdcall ImGuiInputHook(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (!gbImGuiReady) {
        return 0;
    }
    ImGuiIO& rIO = ImGui::GetIO();
    const bool bMouseButton = (uMsg >= WM_LBUTTONDOWN && uMsg <= WM_MBUTTONDBLCLK) || uMsg == WM_XBUTTONDOWN || uMsg == WM_XBUTTONUP ||
                              uMsg == WM_XBUTTONDBLCLK;
    // A click the menu does not want is the game's: ImGui is not told, so it does not capture the mouse for it.
    if (bMouseButton && !rIO.WantCaptureMouse && !ImGui::IsAnyMouseDown()) {
        return 0;
    }
    ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam);
    if (bMouseButton || uMsg == WM_MOUSEWHEEL || uMsg == WM_MOUSEHWHEEL) {
        return rIO.WantCaptureMouse ? 1 : 0;
    }
    if (uMsg == WM_KEYDOWN || uMsg == WM_KEYUP || uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP || uMsg == WM_CHAR) {
        return rIO.WantCaptureKeyboard ? 1 : 0;
    }
    return 0;
}

bool ImGuiInit(State* p) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& rIO = ImGui::GetIO();
    rIO.IniFilename = nullptr;
    rIO.LogFilename = nullptr;
    rIO.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;  // the game draws its own cursor
    ImGui::StyleColorsDark();
    if (!ImGui_ImplWin32_Init(p->hWnd) || !ImGui_ImplOpenGL3_Init("#version 330 core")) {
        ImGui::DestroyContext();
        return false;
    }
    gbImGuiReady = true;
    D2gfx::D2GFX::D2GFX_SetOverlayInputHook(&ImGuiInputHook);
    return true;
}

void ImGuiShutdown() {
    if (!gbImGuiReady) {
        return;
    }
    D2gfx::D2GFX::D2GFX_SetOverlayInputHook(nullptr);
    gbImGuiReady = false;
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}

// Draws the overlay over the default framebuffer, which holds the game's frame. nClientH sizes the text: the default font is
// 13 pixels, which is small in a large window.
void ImGuiRender(State* p, int nClientW, int nClientH) {
    if (!gbImGuiReady) {
        return;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGuiIO& rIO = ImGui::GetIO();
    rIO.FontGlobalScale = nClientH > 780 ? (float)nClientH / 780.0f : 1.0f;
    ImGui::NewFrame();
    D2gfx::D2GFX::D2GFX_DrawOverlay();
    ImGui::Render();
    gl::BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

}  // namespace D2GL3

#endif
