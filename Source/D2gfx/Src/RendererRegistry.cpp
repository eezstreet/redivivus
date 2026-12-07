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
#elif D2_OS_MAC
#if D2_ARCH_PPC
#if D2_MAC_CARBON
#include "Source/D2Rave/D2Rave.h"
#include "Source/D2Uni/D2Uni.h"
#endif
#elif D2_ARCH_X86
#include "Source/D2OpenGL/Src/D2gfxRenderer.h"
#else
#error "RendererRegistry.cpp: unsupported Mac architecture"
#endif
#else
#error "RendererRegistry.cpp: define one of D2_OS_WIN, D2_OS_MAC or D2_BACKEND_POSIX"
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
D2RendererFunctionsStrc* const pRave = nullptr;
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
D2RendererFunctionsStrc* const pRave = nullptr;
#elif D2_OS_MAC
#if D2_ARCH_PPC
// The PPC Glide and OpenGL renderers are not reconstructed.
D2RendererFunctionsStrc* const pGdi = nullptr;
D2RendererFunctionsStrc* const pUni = &UniFunctionTable;
D2RendererFunctionsStrc* const pDDraw = nullptr;
D2RendererFunctionsStrc* const pGlide = nullptr;
D2RendererFunctionsStrc* const pOpenGL = nullptr;
D2RendererFunctionsStrc* const pD3D = nullptr;
D2RendererFunctionsStrc* const pRave = &D2Rave::Renderer::RaveFunctionTable;
#else
D2RendererFunctionsStrc* const pGdi = nullptr;
D2RendererFunctionsStrc* const pUni = nullptr;
D2RendererFunctionsStrc* const pDDraw = nullptr;
D2RendererFunctionsStrc* const pGlide = nullptr;
D2RendererFunctionsStrc* const pOpenGL = &D2OpenGL::Renderer::OpenGLFunctionTable;
D2RendererFunctionsStrc* const pD3D = nullptr;
D2RendererFunctionsStrc* const pRave = nullptr;
#endif
#endif
#else
// The server renders nothing and does not link D2gfx.
D2RendererFunctionsStrc* const pGdi = nullptr;
D2RendererFunctionsStrc* const pUni = nullptr;
D2RendererFunctionsStrc* const pDDraw = nullptr;
D2RendererFunctionsStrc* const pGlide = nullptr;
D2RendererFunctionsStrc* const pOpenGL = nullptr;
D2RendererFunctionsStrc* const pD3D = nullptr;
D2RendererFunctionsStrc* const pRave = nullptr;
#endif

// Indexed by id. The ids are the binaries' DISPLAYTYPE_* values (SOFTWARE 2, GLIDE 4, OPENGL 5 and
// RAVE 7 are attested); 1.14d left 1, 2 and 5 empty and 5 is where OpenGL lives here.
const Descriptor kDescriptors[COUNT] = {
    {0, "none", "Unknown", nullptr, 0, 0, nullptr},
    {1, "gdi", "Software", "windowed mode", 21, CAP_WINDOWED, pGdi},
    {2, "software", "Software", "software video", 0, CAP_WINDOWED, pUni},
    {3, "ddraw", "DirectDraw", "DirectDraw", 22, 0, pDDraw},
    {4, "glide", "Glide", "Glide", 23, CAP_ACCELERATED, pGlide},
    {5, "opengl", "OpenGL", "OpenGL", 24, CAP_ACCELERATED | CAP_WINDOWED, pOpenGL},
    {6, "d3d", "Direct3D", "Direct3D", 25, CAP_ACCELERATED | CAP_WINDOWED, pD3D},
    {7, "rave", "RAVE", "RAVE", 0, CAP_ACCELERATED, pRave},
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

const Descriptor* Find(int32_t nId) {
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

bool IsAvailable(int32_t nId) {
    const Descriptor* pDesc = Find(nId);
    return pDesc && pDesc->fns;
}

bool HasCap(int32_t nId, unsigned uCaps) {
    const Descriptor* pDesc = Find(nId);
    return pDesc && (pDesc->caps & uCaps) == uCaps;
}

const char* DisplayName(int32_t nId) {
    const Descriptor* pDesc = Find(nId);
    return pDesc ? pDesc->displayName : "Unknown";
}

}  // namespace D2gfx::Registry
