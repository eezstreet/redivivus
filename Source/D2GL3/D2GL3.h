// The OpenGL 3.3 renderer as a D2gfx renderer: the function table D2gfx selects for renderer mode 5
// (-renderer=opengl) on Windows when the build defines D2_RENDERER_GL3. Hand-written, not in any
// Blizzard binary. See the plan in docs/ and Source/D2GL3/Core for the API-neutral parts.
#pragma once

#include "Source/D2gfx/D2gfx.public.h"
#include "Source/D2GL3/Src/RenderConfig.h"

namespace D2GL3 {

extern D2RendererFunctionsStrc FunctionTable;

// True when this machine can open the renderer's OpenGL 3.3 core context. Tried on a hidden window before the
// game's own is made, so a missing driver can be answered by choosing another renderer.
bool Probe(char* szError, int nErrorSize);

}  // namespace D2GL3
