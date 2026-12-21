// World-only post-processing for the OpenGL 3.3 renderer: colour grading with a 3D LUT, and the ground fog of lvlenv.txt.
//
// The game calls D2GFX_PostWorld between the world and the UI, with the world's rectangle. The
// rectangle is copied out of the frame, graded, and drawn back over itself, so everything drawn
// after - panels, text, tooltips, the cursor - is never touched, and neither is anything out of game.
#include "Source/D2GL3/Src/GlState.h"

#if D2_OS_WIN && D2_TARGET_CLIENT

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Source/D2GL3/Src/RenderConfig.h"
#include "Source/D2gfx/D2gfx.public.h"

namespace gl = D2GL3::gl;

namespace D2GL3 {
namespace {

const char kPostVertex[] =
    "#version 330 core\n"
    "void main() {\n"
    "    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));\n"
    "    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
    "}\n";

// The LUT grade, then the ground fog. The fog is value noise (two layers at different scales and drift directions) laid on the ground
// in world pixel coordinates, so it stays put as the camera walks and only drifts on its own. It thins toward the top of the view (the
// far side), and takes some of the scene's own brightness, so it is dark where the scene is dark and glows near light.
const char kPostFragment[] =
    "#version 330 core\n"
    "uniform sampler2D uScene;\n"
    "uniform sampler3D uLut;\n"
    "uniform float uLutSize;\n"
    "uniform float uStrength;\n"
    "uniform float uFogDensity;\n"
    "uniform vec3 uFogColor;\n"
    "uniform vec2 uFogOrigin;\n"
    "uniform float uFogTime;\n"
    "uniform float uFogSpeed;\n"
    "uniform float uFogScale;\n"
    "uniform float uFogHeight;\n"
    "uniform vec3 uFogRect;\n"
    "uniform vec4 uFogHole;\n"
    "out vec4 oColor;\n"
    "float Hash(vec2 p) {\n"
    "    p = fract(p * vec2(123.34, 456.21));\n"
    "    p += dot(p, p + 45.32);\n"
    "    return fract(p.x * p.y);\n"
    "}\n"
    "float Noise(vec2 p) {\n"
    "    vec2 i = floor(p);\n"
    "    vec2 f = fract(p);\n"
    "    f = f * f * (3.0 - 2.0 * f);\n"
    "    return mix(mix(Hash(i), Hash(i + vec2(1.0, 0.0)), f.x), mix(Hash(i + vec2(0.0, 1.0)), Hash(i + vec2(1.0, 1.0)), f.x), f.y);\n"
    "}\n"
    "float Fbm(vec2 p) {\n"
    "    float v = 0.0;\n"
    "    float a = 0.5;\n"
    "    for (int i = 0; i < 3; i++) {\n"
    "        v += a * Noise(p);\n"
    "        p = p * 2.03 + vec2(17.1, 9.2);\n"
    "        a *= 0.5;\n"
    "    }\n"
    "    return v / 0.875;\n"
    "}\n"
    "void main() {\n"
    "    vec3 c = texelFetch(uScene, ivec2(gl_FragCoord.xy), 0).rgb;\n"
    "    vec3 coord = (clamp(c, 0.0, 1.0) * (uLutSize - 1.0) + 0.5) / uLutSize;\n"
    "    vec3 graded = texture(uLut, coord).rgb;\n"
    "    c = mix(c, graded, uStrength);\n"
    "    if (uFogDensity > 0.0) {\n"
    "        vec2 screen = vec2(gl_FragCoord.x, uFogRect.x - gl_FragCoord.y);\n"
    "        vec2 wp = (uFogOrigin + screen) / (260.0 * uFogScale);\n"
    "        vec2 wind = vec2(0.9, 0.35) * uFogTime * uFogSpeed * 0.12;\n"
    "        wp += 0.12 * vec2(sin(uFogTime * 0.23 + wp.y * 2.1), cos(uFogTime * 0.19 + wp.x * 2.3));\n"
    "        float n = Fbm(wp + wind) * 0.6 + Fbm(wp * 1.9 - wind.yx * 1.5 + 7.3) * 0.4;\n"
    "        float fog = smoothstep(0.30, 0.80, n);\n"
    "        float v = clamp((gl_FragCoord.y - uFogRect.y) / max(uFogRect.z - uFogRect.y, 1.0), 0.0, 1.0);\n"
    "        fog *= 1.0 - uFogHeight * smoothstep(0.1, 0.8, v);\n"
    "        if (uFogHole.z > 0.0) fog *= smoothstep(0.55, 1.25, length((gl_FragCoord.xy - uFogHole.xy) / uFogHole.zw));\n"
    "        float lum = dot(c, vec3(0.299, 0.587, 0.114));\n"
    "        vec3 fc = uFogColor * clamp(0.3 + lum * 1.6, 0.3, 1.0);\n"
    "        c = mix(c, fc, clamp(fog * uFogDensity, 0.0, 0.9));\n"
    "    }\n"
    "    oColor = vec4(c, 1.0);\n"
    "}\n";

const char kGammaFragment[] =
    "#version 330 core\n"
    "uniform sampler2D uScene;\n"
    "uniform vec2 uClient;\n"
    "uniform vec2 uOrigin;\n"
    "uniform float uGain;\n"
    "uniform float uMix;\n"
    "uniform float uExp;\n"
    "out vec4 oColor;\n"
    "void main() {\n"
    "    vec3 c = texture(uScene, (gl_FragCoord.xy - uOrigin) / uClient).rgb;\n"
    "    vec3 lin = min(c * uGain, vec3(1.0));\n"
    "    vec3 curve = pow(c, vec3(uExp));\n"
    "    oColor = vec4(lin * uMix + curve * (1.0 - uMix), 1.0);\n"
    "}\n";

GLuint gProgram = 0;
GLuint gVao = 0;
GLuint gGammaProgram = 0;
GLuint gGammaVao = 0;
GLint gGammaUniforms[5] = { -1, -1, -1, -1, -1 };
int gGamma = 100;     // the in-game brightness slider, 100 = unchanged (D2GFX_SetGamma)
int gContrast = 100;  // 100 = linear gain, 0 = power curve (option 0xb); the game's own mix

GLuint gSceneTex = 0;
GLuint gSceneFbo = 0;
GLuint gLutTex = 0;
float gLutSize = 0.0f;
int gSceneW = 0, gSceneH = 0;
GLint gULutSize = -1, gUStrength = -1;
GLint gUFog[9] = { -1, -1, -1, -1, -1, -1, -1, -1, -1 };  // density, colour, origin, time, speed, scale, height, rect

GLuint Compile(GLenum eType, const char* szSource) {
    GLuint n = gl::CreateShader(eType);
    gl::ShaderSource(n, 1, &szSource, nullptr);
    gl::CompileShader(n);
    GLint nOk = 0;
    gl::GetShaderiv(n, GL_COMPILE_STATUS, &nOk);
    if (!nOk) {
        char szLog[512] = {};
        gl::GetShaderInfoLog(n, sizeof(szLog) - 1, nullptr, szLog);
        LogGl("OpenGL post shader failed to compile: %s", szLog);
        gl::DeleteShader(n);
        return 0;
    }
    return n;
}

// Loads an Adobe/Resolve .cube 3D LUT (LUT_3D_SIZE n, then n^3 lines of "r g b", red fastest) into a
// 3D texture. Returns false, with the reason logged, for anything it does not understand.
bool LoadCube(const char* szPath) {
    int nFileSize = 0;
    char* aFile = (char*)GlLoadGameFile(szPath, &nFileSize);
    if (!aFile) {
        LogGl("OpenGL post: LUT %s not found; no colour grading", szPath);
        return false;
    }

    int nSize = 0;
    float* aData = nullptr;
    int nValues = 0;
    char* pNext = aFile;
    while (*pNext) {
        char* const pLine = pNext;
        char* pEnd = pLine;
        while (*pEnd && *pEnd != '\n') {
            pEnd++;
        }
        pNext = *pEnd ? pEnd + 1 : pEnd;
        *pEnd = '\0';
        const char* p = pLine;
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p == '#' || *p == '\r' || *p == '\n' || *p == '\0') {
            continue;
        }
        if (!strncmp(p, "LUT_3D_SIZE", 11)) {
            nSize = atoi(p + 11);
            if (nSize < 2 || nSize > 256) {
                LogGl("OpenGL post: LUT size is out of range in %s", szPath);
                GlFree(aData);
                GlFree(aFile);
                return false;
            }
            GlFree(aData);
            aData = (float*)GlAlloc(sizeof(float) * (size_t)nSize * nSize * nSize * 3);
            nValues = 0;
            continue;
        }
        if ((*p >= '0' && *p <= '9') || *p == '-' || *p == '.') {
            float r, g, b;
            if (sscanf(p, "%f %f %f", &r, &g, &b) == 3 && aData && nValues + 3 <= nSize * nSize * nSize * 3) {
                aData[nValues++] = r;
                aData[nValues++] = g;
                aData[nValues++] = b;
            }
        }
        // TITLE, DOMAIN_MIN/MAX and LUT_1D_SIZE lines are skipped: only 3D LUTs on 0..1 are used.
    }
    GlFree(aFile);

    if (nSize == 0 || nValues != nSize * nSize * nSize * 3) {
        GlFree(aData);
        LogGl("OpenGL post: %s is not a complete 3D .cube LUT", szPath);
        return false;
    }

    gl::GenTextures(1, &gLutTex);
    gl::ActiveTexture(GL_TEXTURE0 + 8);
    gl::BindTexture(GL_TEXTURE_3D, gLutTex);
    gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl::TexImage3D(GL_TEXTURE_3D, 0, GL_RGB16F, nSize, nSize, nSize, 0, GL_RGB, GL_FLOAT, aData);
    GlFree(aData);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    gLutSize = (float)nSize;
    LogGl("OpenGL post: LUT loaded: %s", szPath);
    return true;
}

// A LUT name from the settings to its game path: a name (with or without subfolders, '/' or '\\') is
// data\global\lut\<name>.cube; a name that already starts with "data\\" is a game path as given.
void ResolveLutPath(const char* szName, char* szOut, size_t nSize) {
    char szAct[16];
    if (!_stricmp(szName, "act")) {  // follow the act: act1 .. act5
        snprintf(szAct, sizeof(szAct), "act%d", GetSettings().nAct);
        szName = szAct;
    }
    const bool bFullPath = !_strnicmp(szName, "data\\", 5) || !_strnicmp(szName, "data/", 5);
    const bool bHasExt = strlen(szName) > 5 && !_stricmp(szName + strlen(szName) - 5, ".cube");
    snprintf(szOut, nSize, "%s%s%s", bFullPath ? "" : "data\\global\\lut\\", szName, bHasExt ? "" : ".cube");
    for (char* c = szOut; *c; c++) {
        if (*c == '/') *c = '\\';
    }
}

void SceneTargetCreate(State* p) {
    if (gSceneFbo) {
        gl::DeleteFramebuffers(1, &gSceneFbo);
        gSceneFbo = 0;
    }
    if (gSceneTex) {
        gl::DeleteTextures(1, &gSceneTex);
        gSceneTex = 0;
    }
    gl::GenTextures(1, &gSceneTex);
    gl::ActiveTexture(GL_TEXTURE0 + 7);
    gl::BindTexture(GL_TEXTURE_2D, gSceneTex);
    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, p->nWidth, p->nHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl::GenFramebuffers(1, &gSceneFbo);
    gl::BindFramebuffer(GL_FRAMEBUFFER, gSceneFbo);
    gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gSceneTex, 0);
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    gSceneW = p->nWidth;
    gSceneH = p->nHeight;
}

void __stdcall PostWorldHook(int nLeft, int nTop, int nRight, int nBottom) {
    PostWorld(GetState(), nLeft, nTop, nRight, nBottom);
}

}  // namespace

// True when a LUT is loaded and the grade is on. The pass still runs without one, for the fog.
static bool gbLutActive = false;

// A 2x2x2 LUT that changes nothing, for the fog pass when there is no grade.
static void CreateIdentityLut() {
    float aData[2 * 2 * 2 * 3];
    int nValues = 0;
    for (int b = 0; b < 2; b++) {
        for (int g = 0; g < 2; g++) {
            for (int r = 0; r < 2; r++) {
                aData[nValues++] = (float)r;
                aData[nValues++] = (float)g;
                aData[nValues++] = (float)b;
            }
        }
    }
    gl::GenTextures(1, &gLutTex);
    gl::ActiveTexture(GL_TEXTURE0 + 8);
    gl::BindTexture(GL_TEXTURE_3D, gLutTex);
    gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl::TexImage3D(GL_TEXTURE_3D, 0, GL_RGB16F, 2, 2, 2, 0, GL_RGB, GL_FLOAT, aData);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    gLutSize = 2.0f;
}

bool PostInit(State* p) {
    const Settings& rSettings = GetSettings();
    LogGl("OpenGL post: LUT setting is '%s'", rSettings.szLut);
    const bool bNoAct = !_stricmp(rSettings.szLut, "act") && (rSettings.nAct < 1 || rSettings.nAct > 5);
    char szPath[400] = "";
    gbLutActive = false;
    if (rSettings.szLut[0] && rSettings.nLutStrength > 0 && !bNoAct) {
        ResolveLutPath(rSettings.szLut, szPath, sizeof(szPath));
        gbLutActive = LoadCube(szPath);  // a LUT that will not load is logged and skipped, it does not stop the game
    }
    if (!gLutTex) {
        CreateIdentityLut();  // the pass is still wanted for the fog
    }

    GLuint nVs = Compile(GL_VERTEX_SHADER, kPostVertex);
    GLuint nFs = Compile(GL_FRAGMENT_SHADER, kPostFragment);
    if (!nVs || !nFs) {
        return true;
    }
    gProgram = gl::CreateProgram();
    gl::AttachShader(gProgram, nVs);
    gl::AttachShader(gProgram, nFs);
    gl::LinkProgram(gProgram);
    gl::DeleteShader(nVs);
    gl::DeleteShader(nFs);
    GLint nOk = 0;
    gl::GetProgramiv(gProgram, GL_LINK_STATUS, &nOk);
    if (!nOk) {
        LogGl("OpenGL post program failed to link: %s", "see shader log");
        gl::DeleteProgram(gProgram);
        gProgram = 0;
        return true;
    }
    gl::UseProgram(gProgram);
    gl::Uniform1i(gl::GetUniformLocation(gProgram, "uScene"), 7);
    gl::Uniform1i(gl::GetUniformLocation(gProgram, "uLut"), 8);
    gULutSize = gl::GetUniformLocation(gProgram, "uLutSize");
    gUStrength = gl::GetUniformLocation(gProgram, "uStrength");
    gUFog[0] = gl::GetUniformLocation(gProgram, "uFogDensity");
    gUFog[1] = gl::GetUniformLocation(gProgram, "uFogColor");
    gUFog[2] = gl::GetUniformLocation(gProgram, "uFogOrigin");
    gUFog[3] = gl::GetUniformLocation(gProgram, "uFogTime");
    gUFog[4] = gl::GetUniformLocation(gProgram, "uFogSpeed");
    gUFog[5] = gl::GetUniformLocation(gProgram, "uFogScale");
    gUFog[6] = gl::GetUniformLocation(gProgram, "uFogHeight");
    gUFog[7] = gl::GetUniformLocation(gProgram, "uFogRect");
    gUFog[8] = gl::GetUniformLocation(gProgram, "uFogHole");
    gl::GenVertexArrays(1, &gVao);

    SceneTargetCreate(p);
    D2gfx::D2GFX::D2GFX_SetPostWorldHook(&PostWorldHook);
    LogGl("OpenGL post: %s, ground fog on", gbLutActive ? szPath : "no colour grading");
    return true;
}

void PostReload(State* p) {
    D2gfx::D2GFX::D2GFX_SetPostWorldHook(nullptr);
    if (gSceneFbo) gl::DeleteFramebuffers(1, &gSceneFbo);
    if (gSceneTex) gl::DeleteTextures(1, &gSceneTex);
    if (gLutTex) gl::DeleteTextures(1, &gLutTex);
    if (gVao) gl::DeleteVertexArrays(1, &gVao);
    if (gProgram) gl::DeleteProgram(gProgram);
    gSceneFbo = gSceneTex = gLutTex = gVao = gProgram = 0;
    PostInit(p);
}

void PostResize(State* p) {
    if (gProgram) {
        SceneTargetCreate(p);
    }
}

void PostShutdown() {
    D2gfx::D2GFX::D2GFX_SetPostWorldHook(nullptr);
    if (gGammaProgram) gl::DeleteProgram(gGammaProgram);
    if (gGammaVao) gl::DeleteVertexArrays(1, &gGammaVao);
    gGammaProgram = gGammaVao = 0;
    if (gSceneFbo) gl::DeleteFramebuffers(1, &gSceneFbo);
    if (gSceneTex) gl::DeleteTextures(1, &gSceneTex);
    if (gLutTex) gl::DeleteTextures(1, &gLutTex);
    if (gVao) gl::DeleteVertexArrays(1, &gVao);
    if (gProgram) gl::DeleteProgram(gProgram);
    gSceneFbo = gSceneTex = gLutTex = gVao = gProgram = 0;
}

void PostWorld(State* p, int nLeft, int nTop, int nRight, int nBottom) {
    const D2GfxFogStrc* pFog = D2gfx::D2GFX::D2GFX_GetPostFog();
    const bool bFog = pFog && pFog->nDensity > 0;
    if (!p || !p->bContext || !gProgram || !gLutTex || (!gbLutActive && !bFog) || gSceneW != p->nWidth || gSceneH != p->nHeight) {
        return;
    }
    nLeft = nLeft < 0 ? 0 : nLeft;
    nTop = nTop < 0 ? 0 : nTop;
    nRight = nRight > p->nWidth ? p->nWidth : nRight;
    nBottom = nBottom > p->nHeight ? p->nHeight : nBottom;
    if (nRight <= nLeft || nBottom <= nTop) {
        return;
    }

    Flush(p);  // everything the world drew must be in the frame first

    // The frame has its bottom row first (GL's convention), the game its top row.
    const int nY0 = p->nHeight - nBottom;
    const int nY1 = p->nHeight - nTop;

    // Copy the world rectangle out, then draw it back graded.
    gl::BindFramebuffer(GL_READ_FRAMEBUFFER, p->nFbo);
    gl::BindFramebuffer(GL_DRAW_FRAMEBUFFER, gSceneFbo);
    gl::BlitFramebuffer(nLeft, nY0, nRight, nY1, nLeft, nY0, nRight, nY1, GL_COLOR_BUFFER_BIT, GL_NEAREST);

    gl::BindFramebuffer(GL_FRAMEBUFFER, p->nFbo);
    gl::Disable(GL_BLEND);
    gl::Enable(GL_SCISSOR_TEST);
    gl::Scissor(nLeft, nY0, nRight - nLeft, nY1 - nY0);
    gl::UseProgram(gProgram);
    gl::Uniform1f(gULutSize, gLutSize);
    gl::Uniform1f(gUStrength, gbLutActive ? (float)(GetSettings().nLutStrength > 100 ? 100 : GetSettings().nLutStrength) / 100.0f : 0.0f);
    if (bFog) {
        gl::Uniform1f(gUFog[0], (float)(pFog->nDensity > 1000 ? 1000 : pFog->nDensity) / 1000.0f);
        gl::Uniform3f(gUFog[1], (float)pFog->nRed / 255.0f, (float)pFog->nGreen / 255.0f, (float)pFog->nBlue / 255.0f);
        gl::Uniform2f(gUFog[2], (float)pFog->nOriginX, (float)pFog->nOriginY);
        gl::Uniform1f(gUFog[3], (float)(pFog->nTimeMs % 3600000) / 1000.0f);
        gl::Uniform1f(gUFog[4], (float)pFog->nSpeed / 100.0f);
        gl::Uniform1f(gUFog[5], pFog->nScale > 10 ? (float)pFog->nScale / 100.0f : 0.1f);
        gl::Uniform1f(gUFog[6], (float)(pFog->nHeight > 100 ? 100 : pFog->nHeight) / 100.0f);
        gl::Uniform3f(gUFog[7], (float)p->nHeight, (float)nY0, (float)nY1);
        // The player stands at the middle of the view: keep a soft clearing around the character so the fog creeps past the feet
        // instead of covering them.
        gl::Uniform4f(gUFog[8], (float)(nLeft + nRight) * 0.5f, (float)(nY0 + nY1) * 0.5f + 30.0f, 75.0f, 85.0f);
    } else {
        gl::Uniform1f(gUFog[0], 0.0f);
    }
    gl::ActiveTexture(GL_TEXTURE0 + 7);
    gl::BindTexture(GL_TEXTURE_2D, gSceneTex);
    gl::ActiveTexture(GL_TEXTURE0 + 8);
    gl::BindTexture(GL_TEXTURE_3D, gLutTex);
    gl::BindVertexArray(gVao);
    gl::DrawArrays(GL_TRIANGLES, 0, 3);

    // Back to what the game's drawing expects.
    gl::Disable(GL_SCISSOR_TEST);
    gl::UseProgram(p->nProgram);
    gl::BindVertexArray(p->nVao);
    gl::BindBuffer(GL_ARRAY_BUFFER, p->nVbo);
}

void PostSetGamma(int nGamma) {
    gGamma = nGamma > 0 ? nGamma : 100;
}

void PostSetContrast(int nContrast) {
    gContrast = nContrast < 0 ? 0 : (nContrast > 100 ? 100 : nContrast);
}

// Draws the game's frame to the window through the brightness ramp the game asked for. Returns false
// when the ramp does nothing, so the caller can take the plain blit.
bool PostPresent(State* p, int nClientW, int nClientH) {
    if (gGamma == 100) {
        return false;
    }
    if (!gGammaProgram) {
        GLuint nVs = Compile(GL_VERTEX_SHADER, kPostVertex);
        GLuint nFs = Compile(GL_FRAGMENT_SHADER, kGammaFragment);
        if (!nVs || !nFs) {
            gGamma = 100;
            return false;
        }
        gGammaProgram = gl::CreateProgram();
        gl::AttachShader(gGammaProgram, nVs);
        gl::AttachShader(gGammaProgram, nFs);
        gl::LinkProgram(gGammaProgram);
        gl::DeleteShader(nVs);
        gl::DeleteShader(nFs);
        GLint nOk = 0;
        gl::GetProgramiv(gGammaProgram, GL_LINK_STATUS, &nOk);
        if (!nOk) {
            gl::DeleteProgram(gGammaProgram);
            gGammaProgram = 0;
            gGamma = 100;
            return false;
        }
        gGammaUniforms[0] = gl::GetUniformLocation(gGammaProgram, "uClient");
        gGammaUniforms[1] = gl::GetUniformLocation(gGammaProgram, "uGain");
        gGammaUniforms[2] = gl::GetUniformLocation(gGammaProgram, "uMix");
        gGammaUniforms[3] = gl::GetUniformLocation(gGammaProgram, "uExp");
        gGammaUniforms[4] = gl::GetUniformLocation(gGammaProgram, "uOrigin");
        gl::UseProgram(gGammaProgram);
        gl::Uniform1i(gl::GetUniformLocation(gGammaProgram, "uScene"), 7);
        gl::GenVertexArrays(1, &gGammaVao);
    }

    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl::Disable(GL_SCISSOR_TEST);
    gl::Disable(GL_BLEND);
    int nRX, nRY, nRW, nRH;
    PresentRect(p, nClientW, nClientH, &nRX, &nRY, &nRW, &nRH);
    gl::ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl::Viewport(0, 0, nClientW, nClientH);
    gl::Clear(GL_COLOR_BUFFER_BIT);
    gl::Viewport(nRX, nRY, nRW, nRH);
    gl::UseProgram(gGammaProgram);
    gl::Uniform2f(gGammaUniforms[0], (float)nRW, (float)nRH);
    gl::Uniform2f(gGammaUniforms[4], (float)nRX, (float)nRY);
    gl::Uniform1f(gGammaUniforms[1], gGamma / 100.0f);
    gl::Uniform1f(gGammaUniforms[2], gContrast / 100.0f);
    gl::Uniform1f(gGammaUniforms[3], 100.0f / gGamma);
    const GLint nFilter = nRW >= p->nWidth ? GL_NEAREST : GL_LINEAR;
    gl::ActiveTexture(GL_TEXTURE0 + 7);
    gl::BindTexture(GL_TEXTURE_2D, p->nFboTexture);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, nFilter);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, nFilter);
    gl::BindVertexArray(gGammaVao);
    gl::DrawArrays(GL_TRIANGLES, 0, 3);

    gl::UseProgram(p->nProgram);
    gl::BindVertexArray(p->nVao);
    gl::BindBuffer(GL_ARRAY_BUFFER, p->nVbo);
    return true;
}

}  // namespace D2GL3

#endif
