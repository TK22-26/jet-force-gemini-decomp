// RunLink resolves these imports on load. Keep the original header prototypes.
#define frontgfx rl_frontgfx
#define frontmtx rl_frontmtx
#define camStandardOrtho rl_camStandardOrtho
#define texDPInit rl_texDPInit
#define texDPTextureX rl_texDPTextureX

#include "common.h"
#include "camera.h"
#include "f3ddkr.h"
#include "textures.h"

extern Gfx *frontgfx;
extern Mtx *frontmtx;

// Full-screen quad, black at one edge and dark blue at the other.
Vertex gPauseVertices[4] = {
    { -160, -120, 0, 0, 0, 0, 255 },
    { 160, -120, 0, 0, 0, 0, 255 },
    { -160, 120, 0, 0, 0, 80, 255 },
    { 160, 120, 0, 0, 0, 80, 255 },
};
Triangle gPauseTriangles[2] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0 }, { 0 }, { 0 } },
    { { { BACKFACE_DRAW, 2, 3, 1 } }, { 0 }, { 0 }, { 0 } },
};

void pauseClearScreen(void) {
    camStandardOrtho(&frontgfx, &frontmtx);
    texDPInit(&frontgfx);
    texDPTextureX(&frontgfx, NULL, 0, 0);
    gDPSetPrimColor(frontgfx++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(frontgfx++, 0, 0, 0, 255);
    gSPVertexJFG(frontgfx++, OS_K0_TO_PHYSICAL(gPauseVertices), 4, 0);
    gSPPolygon(frontgfx++, OS_K0_TO_PHYSICAL(gPauseTriangles), 2, TRIN_ENABLE_TEXTURE);
}
