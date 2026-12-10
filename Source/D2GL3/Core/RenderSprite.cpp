#include "Source/D2GL3/Core/RenderSprite.h"

namespace D2GL3::Core {

int SpriteSizeClass(int32_t nWidth, int32_t nHeight) {
    if (nWidth <= 0x20 && nHeight <= 0x20) {
        return 3;
    }
    if (nWidth <= 0x80 && nHeight <= 0x80) {
        return 2;
    }
    if (nWidth <= 0x100 && nHeight <= 0x100) {
        return 1;
    }
    return 0;
}

bool SpriteCalcTexture(SpriteInfo* pInfo) {
    const int nClass = SpriteSizeClass(pInfo->nWidth, pInfo->nHeight);
    if (nClass == 0) {
        return false;
    }
    const int32_t nDim = nClass == 3 ? 0x20 : (nClass == 2 ? 0x80 : 0x100);
    pInfo->nTexWidth = nDim;
    pInfo->nTexHeight = nDim;
    pInfo->fU0 = 0.0f;
    pInfo->fU1 = 1.0f;
    pInfo->fV0 = 0.0f;
    pInfo->fV1 = 1.0f;
    return true;
}

bool SpriteIsOffscreen(const SpriteInfo& rInfo, int32_t nPosX, int32_t nPosY, int32_t nWindowWidth,
                       int32_t nWindowHeight) {
    nPosX += rInfo.nOffsetX;
    if (nPosX > nWindowWidth || nPosX + rInfo.nWidth < 0) {
        return true;
    }
    nPosY += rInfo.nOffsetY;
    if (nPosY < 0 || nPosY - rInfo.nHeight >= nWindowHeight) {
        return true;
    }
    return false;
}

DrawModeInfo SpriteDrawMode(int nDrawMode) {
    switch (nDrawMode) {
        case 5:
        case 7:
            return { kBlendOpaque, 0xff };
        case 3:
            return { kBlendAdditive, 0xff };
        case 4:
            return { kBlendMultiply, 0xff };
        case 0:
            return { kBlendAlpha, 0x40 };
        case 1:
            return { kBlendAlpha, 0x80 };
        case 2:
            return { kBlendAlpha, 0xc0 };
        default:
            return { kBlendAlpha, 0xff };
    }
}

void SpriteQuadBuild(const SpriteInfo& rInfo, int32_t nPosX, int32_t nPosY, int32_t nSpriteScale,
                     bool bPerspective, uint32_t dwDiffuse, Vertex pOut[4]) {
    int32_t nOffsetX = rInfo.nOffsetX;
    int32_t nTexWidth = rInfo.nTexWidth;
    int32_t nTexHeight = rInfo.nTexHeight;
    int32_t nOffsetY = rInfo.nOffsetY - nTexHeight;
    if (bPerspective && nSpriteScale != kNoSpriteScale) {
        nOffsetX = nSpriteScale * nOffsetX / 256;
        nOffsetY = nSpriteScale * nOffsetY / 256;
        nTexWidth = nSpriteScale * nTexWidth / 256;
        nTexHeight = nSpriteScale * nTexHeight / 256;
    }

    const int32_t nLeft = nPosX + nOffsetX;
    const int32_t nTop = nPosY + nOffsetY;
    const float fLeft = (float)nLeft;
    const float fRight = (float)(nLeft + nTexWidth);
    const float fTop = (float)nTop;
    const float fBottom = (float)(nTop + nTexHeight);
    pOut[0] = { fLeft, fTop, rInfo.fU0, rInfo.fV0, dwDiffuse };
    pOut[1] = { fLeft, fBottom, rInfo.fU0, rInfo.fV1, dwDiffuse };
    pOut[2] = { fRight, fBottom, rInfo.fU1, rInfo.fV1, dwDiffuse };
    pOut[3] = { fRight, fTop, rInfo.fU1, rInfo.fV0, dwDiffuse };
}

void ShadowSpriteQuadBuild(SpriteInfo info, int32_t nPosX, int32_t nPosY, int32_t nSpriteScale,
                           bool bPerspective, uint8_t byAlpha, Vertex pOut[4]) {
    int32_t nQuadWidth = info.nTexWidth;
    int32_t nHalfHeight = info.nTexHeight >> 1;
    info.nOffsetY >>= 1;
    int32_t nCenterX = info.nOffsetX + info.nOffsetY;
    int32_t nTopYOffset = info.nOffsetY - nHalfHeight;
    if (bPerspective && nSpriteScale != kNoSpriteScale) {
        nCenterX = nSpriteScale * nCenterX / 256;
        nTopYOffset = nSpriteScale * nTopYOffset / 256;
        nQuadWidth = nSpriteScale * nQuadWidth / 256;
        nHalfHeight = nSpriteScale * nHalfHeight / 256;
    }

    const int32_t nScreenX = nCenterX + nPosX;
    const int32_t nTop = nTopYOffset + nPosY;
    const float fTop = (float)nTop;
    const float fBottom = (float)(nTop + nHalfHeight);
    const uint32_t dwDiffuse = (uint32_t)byAlpha << 24;
    pOut[0] = { (float)(nScreenX - nHalfHeight), fTop, info.fU0, info.fV0, dwDiffuse };
    pOut[1] = { (float)nScreenX, fBottom, info.fU0, info.fV1, dwDiffuse };
    pOut[2] = { (float)(nScreenX + nQuadWidth), fBottom, info.fU1, info.fV1, dwDiffuse };
    pOut[3] = { (float)(nScreenX - nHalfHeight + nQuadWidth), fTop, info.fU1, info.fV0, dwDiffuse };
}

bool PerspectiveSpriteBuild(const PerspectiveState* pPerspective, SpriteInfo info, int32_t nPosX,
                            int32_t nPosY, int32_t nScreenMode, uint32_t dwDiffuse, Vertex pOut[4]) {
    const int32_t nOffsetX = info.nOffsetX << 11;
    const int32_t nOffsetY = info.nOffsetY << 12;
    nPosX += nOffsetY + nOffsetX;
    nPosY += nOffsetY - nOffsetX;
    const int32_t nHeight = info.nTexHeight << 12;
    const int32_t nWidth = info.nTexWidth << 11;
    const int32_t nTopY = nPosY - nHeight;

    int32_t nScreenX, nScreenY;
    PerspectiveAdjustPosition(pPerspective, nPosX - nHeight, nTopY, 0, &nScreenX, &nScreenY);
    pOut[0] = { (float)nScreenX, (float)nScreenY, info.fU0, info.fV0, dwDiffuse };
    PerspectiveAdjustPosition(pPerspective, nPosX, nPosY, 0, &nScreenX, &nScreenY);
    pOut[1] = { (float)nScreenX, (float)nScreenY, info.fU0, info.fV1, dwDiffuse };
    PerspectiveAdjustPosition(pPerspective, nPosX + nWidth, nPosY - nWidth, 0, &nScreenX, &nScreenY);
    pOut[2] = { (float)nScreenX, (float)nScreenY, info.fU1, info.fV1, dwDiffuse };
    PerspectiveAdjustPosition(pPerspective, nPosX + nWidth - nHeight, nTopY - nWidth, 0, &nScreenX, &nScreenY);
    pOut[3] = { (float)nScreenX, (float)nScreenY, info.fU1, info.fV0, dwDiffuse };

    const int32_t nWindowWidth = pPerspective->nWindowWidth;
    if (nScreenMode == 1 || nScreenMode == 2) {
        const float fShift = (float)(nWindowWidth / 4) * (nScreenMode == 1 ? -1.0f : 1.0f);
        for (int i = 0; i < 4; i++) {
            pOut[i].fX += fShift;
        }
    }

    const float fWidth = (float)nWindowWidth;
    const float fHeight = (float)(pPerspective->nWindowHeight - 47);
    for (int i = 0; i < 4; i++) {
        if (pOut[i].fX >= 0.0f && pOut[i].fX < fWidth && pOut[i].fY >= 0.0f && pOut[i].fY < fHeight) {
            return true;
        }
    }
    return false;
}

void SpriteCropVertical(SpriteInfo* pInfo, int32_t* pPosY, int32_t nSkipLines, int32_t nDrawLines) {
    const float fTexelScale = 1.0f / (float)pInfo->nTexHeight;
    if (nSkipLines) {
        *pPosY -= nSkipLines;
        const uint32_t nRemainingLines = (uint32_t)(pInfo->nTexHeight - nSkipLines);
        pInfo->fV0 = (float)(nRemainingLines - nDrawLines) * fTexelScale;
        pInfo->fV1 = (float)nRemainingLines * fTexelScale;
    } else {
        pInfo->fV0 = (float)(uint32_t)(pInfo->nTexHeight - nDrawLines) * fTexelScale;
    }
    pInfo->nTexHeight = nDrawLines;
}

bool SpriteClipToRect(SpriteInfo* pInfo, int32_t* pPosX, int32_t* pPosY, const CropRect& rCrop,
                      int32_t nWindowWidth, int32_t nWindowHeight) {
    const int32_t nX = *pPosX + pInfo->nOffsetX;
    const int32_t nY = *pPosY + pInfo->nOffsetY;
    const int32_t nWidth = pInfo->nWidth;
    const int32_t nHeight = pInfo->nHeight;

    const int32_t nLeft = rCrop.nLeft > 0 ? rCrop.nLeft : 0;
    const int32_t nRight = rCrop.nRight < nWindowWidth ? rCrop.nRight : nWindowWidth;
    if (nLeft > nRight || nX >= nRight || nX + nWidth < nLeft) {
        return false;
    }
    const int32_t nTop = rCrop.nTop + 2 > 0 ? rCrop.nTop + 2 : 0;
    const int32_t nBottom = rCrop.nBottom < nWindowHeight ? rCrop.nBottom : nWindowHeight;
    if (nTop > nBottom || nY < nTop || nY - nHeight > nBottom) {
        return false;
    }

    const int32_t nSkipLeft = nX >= nLeft ? 0 : nLeft - nX;
    const int32_t nDrawWidth = nX + nWidth < nRight ? nWidth - nSkipLeft : nRight - nSkipLeft - nX;
    const int32_t nSkipTop = nY <= nBottom ? 0 : nY - nBottom - 1;
    const int32_t nDrawHeight = nY - nHeight >= nTop ? nHeight - nSkipTop : nY - nSkipTop - nTop + 1;
    if (nDrawHeight <= 0 || nDrawWidth <= 0) {
        return false;
    }

    const float fRowScale = 1.0f / (float)pInfo->nTexHeight;
    const float fColumnScale = 1.0f / (float)pInfo->nTexWidth;
    if (nSkipTop) {
        pInfo->fV0 = (float)(pInfo->nTexHeight - nDrawHeight - nSkipTop) * fRowScale;
        *pPosY -= nSkipTop;
        pInfo->fV1 = (float)(pInfo->nTexHeight - nSkipTop) * fRowScale;
    } else {
        pInfo->fV0 = (float)(pInfo->nTexHeight - nDrawHeight) * fRowScale;
    }
    pInfo->nTexHeight = nDrawHeight;

    if (nSkipLeft) {
        *pPosX += nSkipLeft;
        pInfo->fU0 = (float)nSkipLeft * fColumnScale;
        pInfo->fU1 = (float)(nSkipLeft + nDrawWidth) * fColumnScale;
    } else {
        pInfo->fU1 = (float)nDrawWidth * fColumnScale;
    }
    pInfo->nTexWidth = nDrawWidth;
    return true;
}

} // namespace D2GL3::Core
