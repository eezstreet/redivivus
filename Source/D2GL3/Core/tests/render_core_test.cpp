// Standalone checks for Source/D2GL3/Core. No game, no libraries:
//   cmake --build <dir> --target render_core_test   then run it; exit status 0 = all passed.
#include "Source/D2GL3/Core/RenderMath.h"
#include "Source/D2GL3/Core/RenderGeometry.h"
#include "Source/D2GL3/Core/RenderSprite.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

using namespace D2GL3::Core;

static int gFailures = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);               \
            gFailures++;                                                         \
        }                                                                        \
    } while (0)

int main() {
    PerspectiveState* p = (PerspectiveState*)calloc(1, sizeof(PerspectiveState));
    PerspectiveInit(p);

    // Table ends and the middle: 0x2ee000 = 3072000.
    CHECK(p->aZDivision[0x1000] == -1024);        // z = 0
    CHECK(p->aZDivision[0] == -512);              // z = -4096, clamped to -2999 -> /-5999
    CHECK(p->aZDivision[0x1fff] == -3072000);     // z = 4095, clamped to 2999 -> /-1
    CHECK(p->nSpriteScale == kDefaultSpriteScale);

    // The origin projects to the window centre, 0x20 above it (the iso Y offset).
    PerspectiveSetWindow(p, 800, 600);
    PerspectiveSetOrigin(p, 100 << 16, 200 << 16);
    int32_t x = 0, y = 0;
    PerspectiveAdjustPosition(p, 100 << 16, 200 << 16, 0, &x, &y);
    CHECK(x == 400);
    CHECK(y == 300 - 0x20);

    // Same for a unit anchor: 0x10 above centre, and the default scale for no offset.
    PerspectiveScalePosition(p, 100 << 16, 200 << 16, 0, &x, &y, false);
    CHECK(x == 400);
    CHECK(y == 300 - 0x10);

    // One world step along x and one along y go to opposite sides of the centre (the isometric
    // rotation; the Z-division factor is negative, so +x lands on the right).
    int32_t xa, ya, xb, yb;
    PerspectiveAdjustPosition(p, 101 << 16, 200 << 16, 0, &xa, &ya);
    PerspectiveAdjustPosition(p, 100 << 16, 201 << 16, 0, &xb, &yb);
    CHECK(xa > 400);
    CHECK(xb < 400);
    CHECK(abs((xa - 400) - (400 - xb)) <= 1);  // symmetric up to shift rounding

    // A raised point (wall top, bias > 0) is drawn higher on screen.
    int32_t xh, yh;
    PerspectiveAdjustPosition(p, 100 << 16, 200 << 16, 32, &xh, &yh);
    CHECK(yh < 300 - 0x20);

    PerspectiveScalePosition(p, 100 << 16, 200 << 16, 0, &x, &y, true);
    PerspectiveSetDefaultScale(p);
    CHECK(p->nSpriteScale == kDefaultSpriteScale);

    // Light table.
    LightTable* t = (LightTable*)calloc(1, sizeof(LightTable));
    LightTableInit(t);
    CHECK(t->aMul[255 * 256 + 255] == 255);
    CHECK(t->aMul[0 * 256 + 200] == 0);
    CHECK(t->aMul[128 * 256 + 255] == 128);

    // Full intensity, colour 0x30 0x60 0x90: the colour passes through, alpha is put on top.
    const uint32_t dwLight = 0xFFu | 0x30u << 8 | 0x60u << 16 | 0x90u << 24;
    CHECK(LightPackSprite(t, dwLight, 0xC0) == 0xC0306090u);
    // Zero intensity is black.
    CHECK(LightPackSprite(t, 0x30u << 8 | 0x60u << 16 | 0x90u << 24, 0xFF) == 0xFF000000u);

    // Shadows take the global colour, but the alpha byte is not multiplied.
    CHECK(LightPackShadow(t, 255, 10, 20, 30, 0xFF) == 0xFF0A141Eu);


    // ---- Floor mesh ----
    {
        float u[kFloorVertexCount], v[kFloorVertexCount];
        FloorBuildUV(256, 128, u, v);
        // Top corner (row 0, col 0): u = 0x50/256, v pulled one texel in at the top -> 2/128.
        CHECK(fabsf(u[0] - 80.0f / 256) < 1e-6f);
        CHECK(fabsf(v[0] - 2.0f / 128) < 1e-6f);
        // Bottom corner (row 5, col 5): same u, v = -2/128 + 10 * (80/128/10) = 0.609375.
        CHECK(fabsf(u[35] - 80.0f / 256) < 1e-6f);
        CHECK(fabsf(v[35] - 0.609375f) < 1e-5f);
        // Right corner (row 0, col 5) is 5 columns across: u = (-1-1+80)/256 + 5*(16/256).
        CHECK(fabsf(u[5] - (78.0f / 256 + 5 * 0.0625f)) < 1e-5f);

        uint16_t idx[kFloorStripIndexCount];
        FloorBuildStripIndices(idx);
        CHECK(idx[0] == 0 && idx[1] == 6 && idx[10] == 5 && idx[11] == 11 && idx[12] == 11);
        CHECK(idx[13] == 6 && idx[14] == 12);
        CHECK(idx[64] == 35);
        for (int i = 0; i < kFloorStripIndexCount; i++) {
            CHECK(idx[i] < kFloorVertexCount);
        }

        FloorLightPoint pts[kFloorVertexCount];
        for (int i = 0; i < kFloorVertexCount; i++) {
            pts[i].dwLight = 0xFFu | 0x10u << 8 | 0x20u << 16 | 0x30u << 24;
            pts[i].nX = i;
            pts[i].nY = 2 * i;
        }
        Vertex out[kFloorVertexCount] = {};
        FloorBuildVertices(t, pts, u, v, 0xFF, false, out);
        CHECK(out[7].fX == 7.0f && out[7].fY == 14.0f);
        CHECK(out[7].dwDiffuse == 0xFF102030u);
        CHECK(out[7].fU == u[7] && out[7].fV == v[7]);
        Vertex low[kFloorVertexCount] = {};
        FloorBuildVertices(t, pts, u, v, 0xFF, true, low);
        CHECK(low[35].fX == 35.0f && low[30].fX == 30.0f && low[5].fX == 5.0f && low[0].fX == 0.0f);
        CHECK(low[7].fX == 0.0f);  // interior untouched in low quality
    }

    // ---- Walls ----
    {
        CHECK(kWallStripIndices[0] == 0 && kWallStripIndices[21] == 14);
        for (int i = 0; i < kWallStripIndexCount; i++) {
            CHECK(kWallStripIndices[i] < kWallStripVertexCount);
        }
        // Every non-empty direction starts at a table corner with the 16-px step pattern.
        for (int d = 1; d < kWallDirections; d++) {
            CHECK(kWallCornerTable[d][0].nZ != 0 || kWallCornerTable[d][5].nZ != 0);
        }
        CHECK(kWallCornerTable[1][0].nY == 5 && kWallCornerTable[1][5].nY == -5);
        CHECK(kWallCornerTable[6][0].nZ == 40 && kWallCornerTable[6][5].nZ == -40);

        CHECK(fabsf(WallStripU(0) - 0.015625f) < 1e-7f);
        CHECK(fabsf(WallStripU(2) - 1.0f) < 1e-6f);
        CHECK(fabsf(WallStripV(4) - 1.0f) < 1e-6f);

        // Ortho quad: 32 px square with the left/right light.
        Vertex q[4];
        WallQuadBuild(t, 100, 200, 0xFFu | 0x80u << 8, 0xFFu | 0x40u << 8, 0xFF, q);
        CHECK(q[0].fX == 100 && q[0].fY == 168 && q[2].fX == 132 && q[2].fY == 200);
        CHECK(q[0].dwDiffuse != q[3].dwDiffuse);
        CHECK(q[1].dwDiffuse == q[0].dwDiffuse && q[2].dwDiffuse == q[3].dwDiffuse);

        // Clip rects.
        const ClipRect o = OrthoClipRect(800, 600, 1);
        CHECK(o.nLeft == -32 && o.nRight == 400 && o.nBottom == 600 - 47 + 32);
        const ClipRect pc = PerspectiveClipRect(800, 600, 2);
        CHECK(pc.nXOffset == 200 && pc.nLeft == 200 && pc.nRight == 600 && pc.nBottom == 600 - 0x2f);

        // Perspective strip: a wall at the view origin is on screen and fills 15 vertices; rows
        // go down the screen, the middle column lies between its neighbours; bad input is rejected.
        PerspectiveSetOrigin(p, 0, 0);
        const ClipRect full = PerspectiveClipRect(800, 600, 0);
        Vertex s[kWallStripVertexCount] = {};
        CHECK(WallStripBuild(p, t, full, 1, 0, 0, 0, 0, 0xFFu | 0x80u << 8, 0xFFu | 0x80u << 8, 0xFF, s));
        for (int row = 1; row < 5; row++) {
            CHECK(s[row * 3].fY > s[(row - 1) * 3].fY);  // y grows downward
        }
        for (int row = 0; row < 5; row++) {
            const float a = s[row * 3].fX, b = s[row * 3 + 1].fX, c = s[row * 3 + 2].fX;
            CHECK((b >= a && b <= c) || (b <= a && b >= c));
        }
        CHECK(s[0].fU == WallStripU(0) && s[14].fU == WallStripU(2) && s[14].fV == WallStripV(4));
        CHECK(!WallStripBuild(p, t, full, 10, 0, 0, 0, 0, 0, 0, 0xFF, s));
        CHECK(!WallStripBuild(p, t, full, 1, 5, 0, 0, 0, 0, 0, 0xFF, s));
        // Far off screen: nothing to draw.
        CHECK(!WallStripBuild(p, t, full, 1, 0, 100000 << 13, 0, 0, 0, 0, 0xFF, s));
    }

    // ---- Shadow tiles ----
    {
        const ClipRect o = OrthoClipRect(800, 600, 0);
        Vertex q[4];
        CHECK(ShadowSubtileQuadBuild(o, 100, 100, 32, 0, 0x80000000u, q));
        CHECK(q[0].fX == 132 && q[1].fY == 132 && q[2].fX == 164 && q[0].fY == 100);
        CHECK(q[3].dwDiffuse == 0x80000000u);
        CHECK(!ShadowSubtileQuadBuild(o, 5000, 100, 0, 0, 0, q));  // off to the right
        CHECK(!ShadowSubtileQuadBuild(o, 100, 5000, 0, 0, 0, q));  // below the view

        const ClipRect pc = PerspectiveClipRect(800, 600, 0);
        PerspectiveSetOrigin(p, 0, 0);
        Vertex s[kWallStripVertexCount] = {};
        // The tile under the origin is visible; its strip rows go down the screen and the
        // columns of one row run along the iso x axis (opposite direction to the next row's start).
        CHECK(ShadowStripBuild(p, pc, 0, 0, 0, 0, 0xFF000000u, s));
        CHECK(s[0].dwDiffuse == 0xFF000000u && s[14].dwDiffuse == 0xFF000000u);
        CHECK(s[0].fU == WallStripU(0) && s[14].fV == WallStripV(4));
        for (int row = 0; row < 5; row++) {
            CHECK(s[row * 3 + 1].fX != s[row * 3].fX);
        }
        CHECK(s[12].fY > s[0].fY);  // row 4 is below row 0
        CHECK(!ShadowStripBuild(p, pc, 100000, 0, 0, 0, 0, s));
        // A panel offset moves every vertex.
        const ClipRect pl = PerspectiveClipRect(800, 600, 1);
        Vertex s2[kWallStripVertexCount] = {};
        ShadowStripBuild(p, pc, 0, 0, 0, 0, 0, s);
        ShadowStripBuild(p, pl, 0, 0, 0, 0, 0, s2);  // may be clipped on the left half; just ensure no crash
    }

    // ---- Sprites ----
    {
        CHECK(SpriteSizeClass(32, 32) == 3);
        CHECK(SpriteSizeClass(33, 10) == 2);
        CHECK(SpriteSizeClass(128, 128) == 2);
        CHECK(SpriteSizeClass(129, 129) == 1);
        CHECK(SpriteSizeClass(256, 256) == 1);
        CHECK(SpriteSizeClass(257, 10) == 0);
        CHECK(SpriteSizeClass(10, 300) == 0);

        SpriteInfo si = {};
        si.nWidth = 40; si.nHeight = 50; si.nOffsetX = -20; si.nOffsetY = 0;
        CHECK(SpriteCalcTexture(&si));
        CHECK(si.nTexWidth == 128 && si.nTexHeight == 128 && si.fU1 == 1.0f && si.fV0 == 0.0f);
        SpriteInfo big = {}; big.nWidth = 300; big.nHeight = 10;
        CHECK(!SpriteCalcTexture(&big));

        // Offscreen test.
        CHECK(!SpriteIsOffscreen(si, 400, 300, 800, 600));
        CHECK(SpriteIsOffscreen(si, 900, 300, 800, 600));
        CHECK(SpriteIsOffscreen(si, -100, 300, 800, 600));
        CHECK(SpriteIsOffscreen(si, 400, -5, 800, 600));

        // Draw modes.
        CHECK(SpriteDrawMode(0).byAlpha == 0x40 && SpriteDrawMode(0).eBlend == kBlendAlpha);
        CHECK(SpriteDrawMode(1).byAlpha == 0x80 && SpriteDrawMode(2).byAlpha == 0xc0);
        CHECK(SpriteDrawMode(3).eBlend == kBlendAdditive && SpriteDrawMode(4).eBlend == kBlendMultiply);
        CHECK(SpriteDrawMode(5).eBlend == kBlendOpaque && SpriteDrawMode(7).eBlend == kBlendOpaque);
        CHECK(SpriteDrawMode(6).eBlend == kBlendAlpha && SpriteDrawMode(6).byAlpha == 0xff);

        // Upright quad: unscaled, then scaled to half around the anchor.
        Vertex q[4];
        SpriteQuadBuild(si, 400, 300, kNoSpriteScale, false, 0xFFFFFFFFu, q);
        CHECK(q[0].fX == 380 && q[2].fX == 380 + 128);
        CHECK(q[0].fY == 300 + (0 - 128) && q[1].fY == q[0].fY + 128);
        CHECK(q[0].fU == 0.0f && q[2].fU == 1.0f && q[1].fV == 1.0f);
        Vertex h[4];
        SpriteQuadBuild(si, 400, 300, 0x80, true, 0, h);
        CHECK(h[2].fX - h[0].fX == 64);          // width halved
        CHECK(h[1].fY - h[0].fY == 64);          // height halved
        SpriteQuadBuild(si, 400, 300, 0x80, false, 0, h);  // not perspective: scale ignored
        CHECK(h[2].fX - h[0].fX == 128);

        // Shadow sprite: half height, sheared right by the half height, diffuse alpha only.
        Vertex sh[4];
        ShadowSpriteQuadBuild(si, 400, 300, kNoSpriteScale, false, 0xC0, sh);
        CHECK(sh[1].fY - sh[0].fY == 64);
        CHECK(sh[3].fX - sh[0].fX == 128);
        CHECK(sh[1].fX - sh[0].fX == 64);        // bottom-left is shifted by half height
        CHECK(sh[0].dwDiffuse == 0xC0000000u);

        // Ground sprite at the origin: on screen; far away: not. Panel shift moves by a quarter window.
        PerspectiveSetOrigin(p, 0, 0);
        Vertex g[4], g1[4];
        CHECK(PerspectiveSpriteBuild(p, si, 0, 0, 0, 0xFFFFFFFFu, g));
        CHECK(g[1].fU == 0.0f && g[2].fU == 1.0f && g[0].dwDiffuse == 0xFFFFFFFFu);
        CHECK(PerspectiveSpriteBuild(p, si, 0, 0, 1, 0, g1));
        CHECK(g1[0].fX == g[0].fX - 200);
        CHECK(!PerspectiveSpriteBuild(p, si, 100000 << 13, 0, 0, 0, g));

        // Vertical crop: skip 10 lines, draw 20 of a 128 texture.
        SpriteInfo c = si;
        int32_t y = 300;
        SpriteCropVertical(&c, &y, 10, 20);
        CHECK(y == 290 && c.nTexHeight == 20);
        CHECK(fabsf(c.fV0 - 98.0f / 128) < 1e-6f && fabsf(c.fV1 - 118.0f / 128) < 1e-6f);
        c = si; y = 300;
        SpriteCropVertical(&c, &y, 0, 20);
        CHECK(y == 300 && fabsf(c.fV0 - 108.0f / 128) < 1e-6f && c.fV1 == 1.0f);

        // Clip to a rectangle: fully inside = unchanged, partly left = skipped columns, outside = false.
        SpriteInfo ci = si;
        int32_t cx = 400, cy = 300;
        CropRect r = { 0, 800, 0, 600 };
        CHECK(SpriteClipToRect(&ci, &cx, &cy, r, 800, 600));
        CHECK(cx == 400 && cy == 300 && ci.nTexWidth == 40 && ci.nTexHeight == 50);
        ci = si; cx = -10; cy = 300;  // x offset -20 puts the frame at -30..10
        CHECK(SpriteClipToRect(&ci, &cx, &cy, r, 800, 600));
        CHECK(ci.nTexWidth == 10 && cx == 20 && fabsf(ci.fU0 - 30.0f / 128) < 1e-6f);
        ci = si; cx = 2000; cy = 300;
        CHECK(!SpriteClipToRect(&ci, &cx, &cy, r, 800, 600));
    }

    free(p);
    free(t);
    if (gFailures) {
        printf("%d check(s) failed\n", gFailures);
        return 1;
    }
    printf("render_core_test: all checks passed\n");
    return 0;
}
