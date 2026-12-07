// Renderer registry. See RendererRegistry.h. Hand-written.

#include "Source/D2gfx/Src/D2GFX.h"
#include "Source/D2gfx/Src/RendererRegistry.h"
#include "Source/globals/globals.h"
#include "Source/D2DDraw/D2DDraw.globals.h"
#include "Source/D2Direct3D/D2Direct3D.globals.h"
#include "Source/D2Gdi/D2Gdi.globals.h"
#include "Source/D2Glide/D2Glide.globals.h"
#include "Source/D2gfx/D2gfx.globals.h"
#include "Source/D2Headers/d2_platform.h"
#if D2_OS_WIN
#if D2_RENDERER_OPENGL
#include "Source/D2OpenGL/Src/D2gfxRenderer.h"
#endif
#elif D2_BACKEND_POSIX
#include "Source/D2Uni/D2Uni.h"
#if D2_RENDERER_OPENGL
#include "Source/D2OpenGL/Src/D2gfxRenderer.h"
#endif
#else
#error "RendererRegistry.cpp: define one of D2_OS_WIN or D2_BACKEND_POSIX"
#endif

namespace D2gfx::Registry {

namespace {

// Which backends this build links. Everything else about a backend is the same on every platform.
#if D2_TARGET_CLIENT
#if D2_OS_WIN
D2RendererFunctionsStrc* const pGdi = (D2RendererFunctionsStrc*)&D2Gdi::Renderer::Windowed::WindowedFunctionTable;
D2RendererFunctionsStrc* const pUni = nullptr;
D2RendererFunctionsStrc* const pDDraw = (D2RendererFunctionsStrc*)&D2DDraw::Renderer::DirectDraw::DirectDrawFunctionTable;
D2RendererFunctionsStrc* const pGlide = (D2RendererFunctionsStrc*)&D2Glide::Renderer::Glide::GlideFunctionTable;
#if D2_RENDERER_OPENGL
D2RendererFunctionsStrc* const pOpenGL = &D2OpenGL::Renderer::OpenGLFunctionTable;
#else
D2RendererFunctionsStrc* const pOpenGL = nullptr;
#endif
D2RendererFunctionsStrc* const pD3D = (D2RendererFunctionsStrc*)&D2Direct3D::Renderer::Direct3DFunctionTable;
#elif D2_BACKEND_POSIX
D2RendererFunctionsStrc* const pGdi = nullptr;
D2RendererFunctionsStrc* const pUni = &UniFunctionTable;
D2RendererFunctionsStrc* const pDDraw = nullptr;
D2RendererFunctionsStrc* const pGlide = nullptr;
#if D2_RENDERER_OPENGL
D2RendererFunctionsStrc* const pOpenGL = &D2OpenGL::Renderer::OpenGLFunctionTable;
#else
D2RendererFunctionsStrc* const pOpenGL = nullptr;
#endif
D2RendererFunctionsStrc* const pD3D = nullptr;
#endif
#else
// The server renders nothing and does not link D2gfx.
D2RendererFunctionsStrc* const pGdi = nullptr;
D2RendererFunctionsStrc* const pUni = nullptr;
D2RendererFunctionsStrc* const pDDraw = nullptr;
D2RendererFunctionsStrc* const pGlide = nullptr;
D2RendererFunctionsStrc* const pOpenGL = nullptr;
D2RendererFunctionsStrc* const pD3D = nullptr;
#endif

// Indexed by id. The ids are the binaries' DISPLAYTYPE_* values (SOFTWARE 2, GLIDE 4 and OPENGL 5
// are attested); 1.14d left 1, 2 and 5 empty and 5 is where OpenGL lives here.
const Descriptor kDescriptors[COUNT] = {
    {eD2RendererMode::None, "none", "Unknown", nullptr, 0, 0, nullptr},
    {eD2RendererMode::Gdi, "gdi", "Software", "windowed mode", 21, CAP_WINDOWED, pGdi},
    {eD2RendererMode::Software, "software", "Software", "software video", 0, CAP_WINDOWED, pUni},
    {eD2RendererMode::DirectDraw, "ddraw", "DirectDraw", "DirectDraw", 22, 0, pDDraw},
    {eD2RendererMode::Glide, "glide", "Glide", "Glide", 23, CAP_ACCELERATED, pGlide},
    {eD2RendererMode::OpenGL, "opengl", "OpenGL", "OpenGL", 24, CAP_ACCELERATED | CAP_WINDOWED, pOpenGL},
    {eD2RendererMode::Direct3D, "d3d", "Direct3D", "Direct3D", 25, CAP_ACCELERATED, pD3D},
};

bool EqualsNoCase(const char* a, const char* b) {
    for (; *a && *b; ++a, ++b) {
        char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
        char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
        if (ca != cb) {
            return false;
        }
    }
    return *a == *b;
}

}  // namespace

const Descriptor* Find(eD2RendererMode eId) {
    const int32_t nId = static_cast<int32_t>(eId);
    return (nId >= 0 && nId < COUNT) ? &kDescriptors[nId] : nullptr;
}

const Descriptor* FindByName(const char* szName) {
    if (!szName) {
        return nullptr;
    }
    for (int32_t i = 1; i < COUNT; ++i) {
        if (EqualsNoCase(kDescriptors[i].name, szName)) {
            return &kDescriptors[i];
        }
    }
    return nullptr;
}

bool IsAvailable(eD2RendererMode eId) {
    const Descriptor* pDesc = Find(eId);
    return pDesc && pDesc->fns;
}

bool HasCap(eD2RendererMode eId, unsigned uCaps) {
    const Descriptor* pDesc = Find(eId);
    return pDesc && (pDesc->caps & uCaps) == uCaps;
}

const char* DisplayName(eD2RendererMode eId) {
    const Descriptor* pDesc = Find(eId);
    return pDesc ? pDesc->displayName : "Unknown";
}

}  // namespace D2gfx::Registry
