#include "Source/D2GL3/Core/RenderGeometry.h"

namespace D2GL3::Core {

ClipRect OrthoClipRect(int32_t nWindowWidth, int32_t nWindowHeight, int32_t nPanels, int32_t nUiWidth, bool bFullHeight, bool bNoSideClip) {
    ClipRect r;
    r.nLeft = -32;
    r.nTop = 0;
    r.nRight = nWindowWidth;
    r.nBottom = bFullHeight ? nWindowHeight + 32 : nWindowHeight - 47 + 32;
    r.nXOffset = 0;
    const int32_t nPanelWidth = (nUiWidth ? nUiWidth : nWindowWidth) / 2;
    if (bNoSideClip) {
        return r;
    }
    if (nPanels == 1) {
        r.nRight -= nPanelWidth;
    } else if (nPanels == 2) {
        r.nLeft += nPanelWidth;
    }
    return r;
}

ClipRect PerspectiveClipRect(int32_t nWindowWidth, int32_t nWindowHeight, int32_t nPanels, int32_t nUiWidth, bool bFullHeight, bool bNoSideClip) {
    ClipRect r;
    r.nLeft = 0;
    r.nTop = 0;
    r.nRight = nWindowWidth;
    r.nBottom = bFullHeight ? nWindowHeight : nWindowHeight - 0x2f;
    r.nXOffset = 0;
    const int32_t nQuarter = (nUiWidth ? nUiWidth : nWindowWidth) / 4;
    if (nPanels == 1) {
        r.nXOffset = -nQuarter;
    } else if (nPanels == 2) {
        r.nXOffset = nQuarter;
    }
    if (!bNoSideClip && nPanels) {
        r.nRight -= nQuarter;
        r.nLeft += nQuarter;
    }
    return r;
}

// ---- Walls -------------------------------------------------------------------------------

// the 1.14d Direct3D renderer's gaD3DWallCornerTable (removed from the tree; see its history). Direction 0 is unused.
const WallCorner kWallCornerTable[kWallDirections][kWallCorners] = {
    { // direction 0
        { 0, 0, 0 },
        { 0, 0, 0 },
        { 0, 0, 0 },
        { 0, 0, 0 },
        { 0, 0, 0 },
        { 0, 0, 0 },
    },
    { // direction 1
        { 0, 5, -40 },
        { 0, 3, -56 },
        { 0, 1, -72 },
        { 0, -1, -88 },
        { 0, -3, -104 },
        { 0, -5, -120 },
    },
    { // direction 2
        { -5, 0, -120 },
        { -3, 0, -104 },
        { -1, 0, -88 },
        { 1, 0, -72 },
        { 3, 0, -56 },
        { 5, 0, -40 },
    },
    { // direction 3
        { 0, 5, -40 },
        { 0, 3, -56 },
        { 0, 1, -72 },
        { 1, 0, -72 },
        { 3, 0, -56 },
        { 5, 0, -40 },
    },
    { // direction 4
        { -5, 0, -120 },
        { -3, 0, -104 },
        { -1, 0, -88 },
        { 0, -1, -88 },
        { 0, -3, -104 },
        { 0, -5, -120 },
    },
    { // direction 5
        { 0, 5, -40 },
        { 0, 3, -56 },
        { 0, 1, -72 },
        { 1, 0, -72 },
        { 3, 0, -56 },
        { 5, 0, -40 },
    },
    { // direction 6
        { 5, 10, 40 },
        { 5, 8, 24 },
        { 5, 6, 8 },
        { 5, 4, -8 },
        { 5, 2, -24 },
        { 5, 0, -40 },
    },
    { // direction 7
        { 0, 5, -40 },
        { 2, 5, -24 },
        { 4, 5, -8 },
        { 6, 5, 8 },
        { 8, 5, 24 },
        { 10, 5, 40 },
    },
    { // direction 8
        { 0, 5, -40 },
        { 2, 5, -24 },
        { 4, 5, -8 },
        { 5, 4, -8 },
        { 5, 2, -24 },
        { 5, 0, -40 },
    },
    { // direction 9
        { 0, 5, -40 },
        { 2, 5, -24 },
        { 4, 5, -8 },
        { 5, 4, -8 },
        { 5, 2, -24 },
        { 5, 0, -40 },
    },
};

const uint16_t kWallStripIndices[kWallStripIndexCount] = {
    0, 1, 3, 4, 6, 7, 9, 10, 12, 13, 13, 1, 1, 2, 4, 5, 7, 8, 10, 11, 13, 14
};

float WallStripU(int nColumn) {
    return (float)(nColumn * 0.984375 * 0.5 + 0.015625);
}

float WallStripV(int nRow) {
    return (float)(nRow * 0.984375 * 0.25 + 0.015625);
}

void WallQuadBuild(const LightTable* pLight, int32_t nX, int32_t nBottom, uint32_t dwLightLeft,
                   uint32_t dwLightRight, uint8_t byAlpha, Vertex pOut[4]) {
    const int32_t nTop = nBottom - 32;
    const int32_t nRight = nX + 32;
    pOut[0] = { (float)nX, (float)nTop, 0.0f, 0.0f, LightPackSprite(pLight, dwLightLeft, byAlpha) };
    pOut[1] = { (float)nX, (float)nBottom, 0.0f, 1.0f, LightPackSprite(pLight, dwLightLeft, byAlpha) };
    pOut[2] = { (float)nRight, (float)nBottom, 1.0f, 1.0f, LightPackSprite(pLight, dwLightRight, byAlpha) };
    pOut[3] = { (float)nRight, (float)nTop, 1.0f, 0.0f, LightPackSprite(pLight, dwLightRight, byAlpha) };
}

static bool InsideClip(const ClipRect& rClip, float fX, float fY) {
    return fX >= (float)rClip.nLeft && fX < (float)rClip.nRight && fY >= (float)rClip.nTop &&
           fY < (float)rClip.nBottom;
}

bool WallStripBuild(const PerspectiveState* pPerspective, const LightTable* pLight,
                    const ClipRect& rClip, int nDirection, int nColumn, int32_t nTileX, int32_t nTileY,
                    int32_t nHeight, uint32_t dwLightLeft, uint32_t dwLightRight, uint8_t byAlpha,
                    Vertex pOut[kWallStripVertexCount]) {
    if (nDirection < 0 || nDirection >= kWallDirections || nColumn < 0 || nColumn > 4) {
        return false;
    }

    const WallCorner& rLeft = kWallCornerTable[nDirection][nColumn];
    const WallCorner& rRight = kWallCornerTable[nDirection][nColumn + 1];
    const int32_t nX0 = (rLeft.nX * 65536) + nTileX;
    const int32_t nY0 = (rLeft.nY * 65536) + nTileY;
    const int32_t nZ0 = rLeft.nZ - nHeight;
    const int32_t nX1 = (rRight.nX * 65536) + nTileX;
    const int32_t nY1 = (rRight.nY * 65536) + nTileY;
    const int32_t nZ1 = rRight.nZ - nHeight;

    // The four outer corners decide whether the strip is on screen at all.
    int32_t nScreenX, nScreenY;
    PerspectiveAdjustPosition(pPerspective, nX0, nY0, nZ0, &nScreenX, &nScreenY);
    const Vertex vTopLeft = { (float)nScreenX, (float)nScreenY, 0, 0, 0 };
    PerspectiveAdjustPosition(pPerspective, nX0, nY0, nZ0 - 32, &nScreenX, &nScreenY);
    const Vertex vBottomLeft = { (float)nScreenX, (float)nScreenY, 0, 0, 0 };
    PerspectiveAdjustPosition(pPerspective, nX1, nY1, nZ1 - 32, &nScreenX, &nScreenY);
    const Vertex vBottomRight = { (float)nScreenX, (float)nScreenY, 0, 0, 0 };
    PerspectiveAdjustPosition(pPerspective, nX1, nY1, nZ1, &nScreenX, &nScreenY);
    const Vertex vTopRight = { (float)nScreenX, (float)nScreenY, 0, 0, 0 };
    if (!InsideClip(rClip, vTopLeft.fX, vTopLeft.fY) && !InsideClip(rClip, vBottomLeft.fX, vBottomLeft.fY) &&
        !InsideClip(rClip, vBottomRight.fX, vBottomRight.fY) && !InsideClip(rClip, vTopRight.fX, vTopRight.fY)) {
        return false;
    }

    const int32_t nMidX = (nX0 + nX1) >> 1;
    const int32_t nMidY = (nY0 + nY1) >> 1;
    const int32_t nMidZ = (nZ0 + nZ1) >> 1;

    // Left, middle (the byte-wise mean of the two) and right light.
    uint32_t aColors[3];
    aColors[0] = dwLightLeft;
    aColors[2] = dwLightRight;
    const int nMixA = (uint8_t)(((uint8_t)(dwLightRight >> 24) + (uint8_t)(dwLightLeft >> 24)) >> 1);
    const int nMixR = (uint8_t)(((uint8_t)(dwLightRight >> 16) + (uint8_t)(dwLightLeft >> 16)) >> 1);
    const int nMixG = (uint8_t)(((uint8_t)(dwLightRight >> 8) + (uint8_t)(dwLightLeft >> 8)) >> 1);
    const int nMixB = (uint8_t)(((uint8_t)dwLightRight + (uint8_t)dwLightLeft) >> 1);
    aColors[1] = ((uint32_t)nMixA << 24) | ((uint32_t)nMixR << 16) | ((uint32_t)nMixG << 8) | (uint32_t)nMixB;

    for (int nRow = 0; nRow < 5; ++nRow) {
        const int32_t nDepth = nRow << 3;
        Vertex* pRow = &pOut[nRow * 3];
        if (nRow != 0 && nRow != 4) {
            PerspectiveAdjustPosition(pPerspective, nX0, nY0, nZ0 - nDepth, &nScreenX, &nScreenY);
            pRow[0].fX = (float)nScreenX;
            pRow[0].fY = (float)nScreenY;
            PerspectiveAdjustPosition(pPerspective, nX1, nY1, nZ1 - nDepth, &nScreenX, &nScreenY);
            pRow[2].fX = (float)nScreenX;
            pRow[2].fY = (float)nScreenY;
        } else if (nRow == 0) {
            pRow[0].fX = vTopLeft.fX;
            pRow[0].fY = vTopLeft.fY;
            pRow[2].fX = vTopRight.fX;
            pRow[2].fY = vTopRight.fY;
        } else {
            pRow[0].fX = vBottomLeft.fX;
            pRow[0].fY = vBottomLeft.fY;
            pRow[2].fX = vBottomRight.fX;
            pRow[2].fY = vBottomRight.fY;
        }

        PerspectiveAdjustPosition(pPerspective, nMidX, nMidY, nMidZ - nDepth, &nScreenX, &nScreenY);
        pRow[1].fX = (float)nScreenX;
        pRow[1].fY = (float)nScreenY;
        for (int nCorner = 0; nCorner < 3; ++nCorner) {
            pRow[nCorner].fX += (float)rClip.nXOffset;
            pRow[nCorner].fU = WallStripU(nCorner);
            pRow[nCorner].fV = WallStripV(nRow);
            pRow[nCorner].dwDiffuse = LightPackSprite(pLight, aColors[nCorner], byAlpha);
        }
    }
    return true;
}

// ---- Floors ------------------------------------------------------------------------------

const uint16_t kFloorLowQualityIndices[4] = { 0, 5, 35, 30 };

void FloorBuildUV(int nTexWidth, int nTexHeight, float pU[kFloorVertexCount], float pV[kFloorVertexCount]) {
    float fUStep = (float)(160.0 / nTexWidth);
    fUStep = (float)(fUStep / 10.0);
    float fVStep = (float)(80.0 / nTexHeight);
    fVStep = (float)(fVStep / 10.0);

    int nIndex = 0;
    for (int nRow = 0; nRow < kFloorGrid; nRow++) {
        for (int nCol = 0; nCol < kFloorGrid; nCol++) {
            int nBiasU = 0;
            int nBiasV = 0;
            if (nCol == 0) {
                nBiasU = 1;
                nBiasV = 1;
            } else if (nCol == 5) {
                nBiasU = -1;
                nBiasV = -1;
            }
            if (nRow == 0) {
                nBiasU--;
                nBiasV++;
            } else if (nRow == 5) {
                nBiasU++;
                nBiasV--;
            }

            float fU = (float)(nBiasU + 0x50) / nTexWidth;
            fU += (nCol - nRow) * fUStep;
            float fV = (float)nBiasV / nTexHeight;
            fV += (nCol + nRow) * fVStep;
            pU[nIndex] = fU;
            pV[nIndex] = fV;
            nIndex++;
        }
    }
}

void FloorBuildStripIndices(uint16_t pOut[kFloorStripIndexCount]) {
    uint16_t* pStrip = pOut;
    for (int nRow = 0; nRow < 5; nRow++) {
        for (int nCol = 0; nCol < 6; nCol++) {
            pStrip[nCol * 2] = (uint16_t)(nRow * 6 + nCol);
            pStrip[nCol * 2 + 1] = (uint16_t)(nRow * 6 + nCol + 6);
        }
        pStrip[12] = pStrip[11];
        pStrip += 13;
    }
}

void FloorBuildVertices(const LightTable* pLight, const FloorLightPoint pPoints[kFloorVertexCount],
                        const float* pU, const float* pV, uint8_t byAlpha, bool bLowQuality,
                        Vertex pOut[kFloorVertexCount]) {
    auto Fill = [&](int nIndex) {
        pOut[nIndex].fX = (float)pPoints[nIndex].nX;
        pOut[nIndex].fY = (float)pPoints[nIndex].nY;
        pOut[nIndex].fU = pU[nIndex];
        pOut[nIndex].fV = pV[nIndex];
        pOut[nIndex].dwDiffuse = LightPackSprite(pLight, pPoints[nIndex].dwLight, byAlpha);
    };

    if (bLowQuality) {
        for (int i = 0; i < 4; i++) {
            Fill(kFloorLowQualityIndices[i]);
        }
        return;
    }
    for (int i = 0; i < kFloorVertexCount; i++) {
        Fill(i);
    }
}

// ---- Shadow tiles ------------------------------------------------------------------------

bool ShadowSubtileQuadBuild(const ClipRect& rClip, int32_t nTilePosX, int32_t nTilePosY, int32_t nOffsetX,
                            int32_t nOffsetY, uint32_t dwDiffuse, Vertex pOut[4]) {
    const int32_t nLeft = nOffsetX + nTilePosX;
    const int32_t nBottom = nOffsetY + nTilePosY + 32;
    if (!(nLeft >= rClip.nLeft && nLeft < rClip.nRight && nBottom >= rClip.nTop && nBottom < rClip.nBottom)) {
        return false;
    }
    const int32_t nTop = nBottom - 32;
    const int32_t nRight = nLeft + 32;
    pOut[0] = { (float)nLeft, (float)nTop, 0.0f, 0.0f, dwDiffuse };
    pOut[1] = { (float)nLeft, (float)nBottom, 0.0f, 1.0f, dwDiffuse };
    pOut[2] = { (float)nRight, (float)nBottom, 1.0f, 1.0f, dwDiffuse };
    pOut[3] = { (float)nRight, (float)nTop, 1.0f, 0.0f, dwDiffuse };
    return true;
}

bool ShadowStripBuild(const PerspectiveState* pPerspective, const ClipRect& rClip, int32_t nTilePosX,
                      int32_t nTilePosY, int32_t nOffsetX, int32_t nOffsetY, uint32_t dwDiffuse,
                      Vertex pOut[kWallStripVertexCount]) {
    // The subtile's origin on the ground plane, in 16.16 world units.
    const int32_t nSubRow = (nOffsetY + 0x60) >> 5;
    const int32_t nSubCol = nOffsetX >> 5;
    const int32_t nStartX = (nSubCol + nSubRow * 2) * 0x10000 - 0x38000 + nTilePosX * 0x2000;
    const int32_t nStartY = (nSubRow * 2 - nSubCol) * 0x10000 + 0x18000 + nTilePosY * 0x2000;

    // Check the four outer corners (strip vertices 0, 2, 12 and 14) first.
    static const int kCorners[4][2] = { { 0, 0 }, { 0, 2 }, { 4, 0 }, { 4, 2 } };
    bool bVisible = false;
    for (int i = 0; i < 4; i++) {
        int32_t nScreenX, nScreenY;
        PerspectiveAdjustPosition(pPerspective, nStartX + 0x8000 * (kCorners[i][0] + kCorners[i][1]),
                                  nStartY + 0x8000 * (kCorners[i][0] - kCorners[i][1]), 0, &nScreenX, &nScreenY);
        if (InsideClip(rClip, (float)nScreenX, (float)nScreenY)) {
            bVisible = true;
            break;
        }
    }
    if (!bVisible) {
        return false;
    }

    // Row r goes one half-tile down the screen; column c one half-tile across and back.
    for (int nRow = 0; nRow < 5; nRow++) {
        for (int nCol = 0; nCol < 3; nCol++) {
            int32_t nScreenX, nScreenY;
            PerspectiveAdjustPosition(pPerspective, nStartX + 0x8000 * (nRow + nCol),
                                      nStartY + 0x8000 * (nRow - nCol), 0, &nScreenX, &nScreenY);
            pOut[nRow * 3 + nCol] = { (float)nScreenX + (float)rClip.nXOffset, (float)nScreenY,
                                      WallStripU(nCol), WallStripV(nRow), dwDiffuse };
        }
    }
    return true;
}

} // namespace D2GL3::Core
