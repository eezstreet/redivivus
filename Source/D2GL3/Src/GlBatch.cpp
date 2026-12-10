#include "Source/D2GL3/Src/GlState.h"

#if D2_OS_WIN && D2_TARGET_CLIENT

#include "Source/Fog/Fog.h"
#include "Source/Storm/Source/SMem.h"
#include "Source/Fog/Src/ArchiveFile.h"

namespace gl = D2GL3::gl;

namespace D2GL3 {

void LogGl(const char* szFormat, const char* szArg) {
    Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)szFormat, szArg);
}

uint8_t* GlLoadGameFile(const char* szPath, int* pnSize) {
    char szCopy[260];
    snprintf(szCopy, sizeof(szCopy), "%s", szPath);
    D2MPQFileStrc* pFile = nullptr;
    if (!Fog::Src::ArchiveFile::CheckIfFileExists(nullptr, szCopy, &pFile, 1) || !pFile) {
        return nullptr;
    }
    DWORD nHigh = 0;
    const DWORD nSize = Fog::Src::ArchiveFile::D2FILE_GetFileSize(nullptr, pFile, &nHigh);
    uint8_t* aData = (uint8_t*)GlAllocAt(nSize + 1, __FILE__, __LINE__);
    Fog::Src::ArchiveFile::D2FILE_ReadFile(nullptr, pFile, aData, nSize);
    Fog::Src::ArchiveFile::D2FILE_CloseFile(nullptr, pFile);
    aData[nSize] = 0;
    if (pnSize) {
        *pnSize = (int)nSize;
    }
    return aData;
}

void* GlAllocAt(uint32_t nBytes, const char* szFile, int nLine) {
    return nBytes ? Storm::Source::SMem::SMemAlloc(nBytes, (char*)szFile, (uint32_t)nLine, 8) : nullptr;
}

void GlFreeAt(void* p, const char* szFile, int nLine) {
    if (p) {
        Storm::Source::SMem::SMemFree(p, (char*)szFile, nLine, 0);
    }
}

static void ApplyBlend(Core::BlendMode eBlend) {
    switch (eBlend) {
        case Core::kBlendAlpha:
            gl::Enable(GL_BLEND);
            gl::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            break;
        case Core::kBlendAdditive:
            gl::Enable(GL_BLEND);
            gl::BlendFunc(GL_ONE, GL_ONE);
            break;
        case Core::kBlendMultiply:
            gl::Enable(GL_BLEND);
            gl::BlendFunc(GL_ZERO, GL_SRC_COLOR);
            break;
        default:
            gl::Disable(GL_BLEND);
            break;
    }
}

void Flush(State* p) {
    if (p->nVertices == 0) {
        return;
    }
    ApplyBlend(p->eBlend);
    gl::BufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(p->nVertices * sizeof(GlVertex)), p->aVertices);
    gl::DrawArrays(p->ePrimitive, 0, p->nVertices);
    p->nVertices = 0;
}

GlVertex* Reserve(State* p, GLenum ePrimitive, Core::BlendMode eBlend, int nCount) {
    if (p->nVertices > 0 && (p->ePrimitive != ePrimitive || p->eBlend != eBlend ||
                             p->nVertices + nCount > kMaxBatchVertices)) {
        Flush(p);
    }
    p->ePrimitive = ePrimitive;
    p->eBlend = eBlend;
    GlVertex* pOut = &p->aVertices[p->nVertices];
    p->nVertices += nCount;
    return pOut;
}

void EmitQuad(State* p, Core::BlendMode eBlend, const Core::Vertex pQuad[4], float fSel) {
    GlVertex* v = Reserve(p, GL_TRIANGLES, eBlend, 6);
    static const int kOrder[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 6; i++) {
        const Core::Vertex& s = pQuad[kOrder[i]];
        v[i] = { s.fX, s.fY, s.fU, s.fV, s.dwDiffuse, fSel };
    }
}

uint32_t PaletteColor(const State* p, uint8_t nIndex, uint8_t nAlpha) {
    return (uint32_t)nAlpha << 24 | (uint32_t)p->aPalette[nIndex][0] << 16 |
           (uint32_t)p->aPalette[nIndex][1] << 8 | (uint32_t)p->aPalette[nIndex][2];
}

}  // namespace D2GL3

#endif
