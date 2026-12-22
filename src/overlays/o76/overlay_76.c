// RunLink resolves these imports on load. Keep the original header prototypes.
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define camPushModelMtx rl_camPushModelMtx
#define camPopModelMtx rl_camPopModelMtx
#define texDPTextureX rl_texDPTextureX
#define beamScrollFlag rl_beamScrollFlag

#include "camera.h"
#include "common.h"
#include "overlays/beam.h"
#include "runLink.h"
#include "structs.h"
#include "textures.h"

#define BEAM_SCROLL_MASK 0x3FF
#define BEAM_CORNERS 4

typedef enum BeamFlags {
    BEAM_DRAW_FRONT = 1 << 0,
    BEAM_DRAW_OUTSIDE = 1 << 1,
    BEAM_DRAW_INSIDE = 1 << 2
} BeamFlags;

typedef struct BeamSpawn {
    /* 0x00 */ u8 pad0[0xA];
    /* 0x0A */ u16 width;
    /* 0x0C */ u16 height;
    /* 0x0E */ s16 sourceX;
    /* 0x10 */ s16 sourceY;
    /* 0x12 */ s16 sourceZ;
    /* 0x14 */ u8 fadeStart;
    /* 0x15 */ u8 fadeEnd;
    /* 0x16 */ u8 red;
    /* 0x17 */ u8 green;
    /* 0x18 */ u8 blue;
    /* 0x19 */ u8 alpha;
    /* 0x1A */ u16 length;
    /* 0x1C */ u8 scaleX;
    /* 0x1D */ u8 scaleY;
    /* 0x1E */ u8 flags;
    /* 0x1F */ s8 rotationZ;
    /* 0x20 */ s16 rotationY;
    /* 0x22 */ s16 rotationX;
} BeamSpawn;

typedef struct Beam {
    /* 0x00 */ Vertex vertices[2][BEAM_CORNERS * 2]; // The near corners come first in each buffer.
    /* 0xA0 */ Vec3f source;
    /* 0xAC */ f32 width;
    /* 0xB0 */ f32 height;
    /* 0xB4 */ f32 length;
    /* 0xB8 */ f32 scaleX;
    /* 0xBC */ f32 scaleY;
    /* 0xC0 */ f32 fadeStart;
    /* 0xC4 */ f32 fadeEnd;
    /* 0xC8 */ u8 red;
    /* 0xC9 */ u8 green;
    /* 0xCA */ u8 blue;
    /* 0xCB */ u8 alpha;
    /* 0xCC */ u8 flags;
    /* 0xCD */ u8 vertexSet;
    /* 0xCE */ u16 drawFlags;
} Beam;

#define BEAM_TRI(flags, a, b, c, u0, v0, u1, v1, u2, v2) \
    { { { flags, a, b, c } }, { { u0, v0 } }, { { u1, v1 } }, { { u2, v2 } } }

s32 __MODULE00076 = 76;
s16 gBeamScroll = 0;
Triangle gBeamFrontTriangles[2] = {
    BEAM_TRI(BACKFACE_DRAW, 0, 2, 1, 0, 0, 0, 0, 0, 0),
    BEAM_TRI(BACKFACE_DRAW, 0, 3, 2, 0, 0, 0, 0, 0, 0),
};
Triangle gBeamOutsideTriangles[8] = {
    BEAM_TRI(BACKFACE_CULL, 0, 5, 4, 0, 0, 992, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 0, 1, 5, 0, 0, 0, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 1, 6, 5, 0, 0, 992, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 1, 2, 6, 0, 0, 0, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 2, 7, 6, 0, 0, 992, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 2, 3, 7, 0, 0, 0, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 3, 4, 7, 0, 0, 992, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 3, 0, 4, 0, 0, 0, 0, 992, 0),
};
// Each beam triangle takes its three V coordinates from these tables, plus the scroll.
s16 gBeamOutsideV[8][3] = {
    { 0, 1024, 0 }, { 0, 1024, 1024 }, { 0, 1024, 0 }, { 0, 1024, 1024 },
    { 0, 1024, 0 }, { 0, 1024, 1024 }, { 0, 1024, 0 }, { 0, 1024, 1024 },
};
Triangle gBeamInsideTriangles[8] = {
    BEAM_TRI(BACKFACE_CULL, 0, 4, 5, 0, 0, 992, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 0, 5, 1, 0, 0, 992, 0, 0, 0),
    BEAM_TRI(BACKFACE_CULL, 1, 5, 6, 0, 0, 992, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 1, 6, 2, 0, 0, 992, 0, 0, 0),
    BEAM_TRI(BACKFACE_CULL, 2, 6, 7, 0, 0, 992, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 2, 7, 3, 0, 0, 992, 0, 0, 0),
    BEAM_TRI(BACKFACE_CULL, 3, 7, 4, 0, 0, 992, 0, 992, 0),
    BEAM_TRI(BACKFACE_CULL, 3, 4, 0, 0, 0, 992, 0, 0, 0),
};
s16 gBeamInsideV[8][3] = {
    { 0, 0, 1024 }, { 0, 1024, 1024 }, { 0, 0, 1024 }, { 0, 1024, 1024 },
    { 0, 0, 1024 }, { 0, 1024, 1024 }, { 0, 0, 1024 }, { 0, 1024, 1024 },
};

extern s32 rl___MODULE00076; // The same word, reached through the import table.
extern u8 beamScrollFlag;
extern f32 rl_sqrtf(f32 value);
extern void rl_beamControl(Object *obj);

void beamInit(Object *obj, BeamSpawn *spawn, s32 keepState) {
    s32 i;
    s32 j;
    Beam *beam;
    Vertex *vertex;

    obj->segment.trans.rotation.x = spawn->rotationX;
    obj->segment.trans.rotation.y = spawn->rotationY;
    obj->segment.trans.rotation.z = spawn->rotationZ << 6;
    obj->segment.trans.scale = 0.1f;
    beam = (Beam *) obj->racer;
    beam->source.x = spawn->sourceX * 10.0f;
    beam->source.y = spawn->sourceY * 10.0f;
    beam->source.z = spawn->sourceZ * 10.0f;
    beam->width = spawn->width * 10.0f;
    beam->height = spawn->height * 10.0f;
    beam->length = spawn->length * 10.0f;
    beam->scaleX = spawn->scaleX * 0.01f;
    beam->scaleY = spawn->scaleY * 0.01f;
    beam->fadeStart = spawn->fadeStart * 0.01f;
    beam->fadeEnd = spawn->fadeEnd * 0.01f;
    beam->red = spawn->red;
    beam->green = spawn->green;
    beam->blue = spawn->blue;
    beam->alpha = spawn->alpha;
    beam->flags = spawn->flags;
    for (i = 0; i < 2; i++) {
        for (j = 0, vertex = beam->vertices[i]; j < BEAM_CORNERS * 2; j++) {
            if (j < BEAM_CORNERS) {
                vertex->r = 255;
                vertex->g = 255;
                vertex->b = 255;
                vertex->a = spawn->alpha;
            } else {
                vertex->r = spawn->red;
                vertex->g = spawn->green;
                vertex->b = spawn->blue;
                vertex->a = 0;
            }
            vertex++;
        }
    }
    if (keepState == 0) {
        beam->vertexSet = 0;
        beam->drawFlags = 0;
    }
    rl_beamControl(obj);
}

void beamControl(Object *obj) {
    s32 i;
    s32 count;
    f32 halfWidth;
    f32 halfHeight;
    Vertex *vertex;
    f32 length;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 scale;
    Vec3f *point;
    Vec3f points[BEAM_CORNERS * 2];
    Beam *beam;

    runlinkSetDestructTimer(rl___MODULE00076, 2, 2);
    beam = (Beam *) obj->racer;
    beam->vertexSet ^= 1;
    beam->drawFlags = 0;
    halfWidth = beam->width * beam->scaleX * 0.5f;
    halfHeight = beam->height * beam->scaleY * 0.5f;
    if (halfWidth != 0.0f && halfHeight != 0.0f) {
        beamScrollFlag = TRUE;
        points[0].x = -halfWidth;
        points[0].y = halfHeight;
        points[0].z = 0.0f;
        points[1].x = halfWidth;
        points[1].y = halfHeight;
        points[1].z = 0.0f;
        points[2].x = halfWidth;
        points[2].y = -halfHeight;
        points[2].z = 0.0f;
        points[3].x = -halfWidth;
        points[3].y = -halfHeight;
        points[3].z = 0.0f;
        beam->drawFlags |= beam->flags & BEAM_DRAW_FRONT;
        if (beam->flags & BEAM_DRAW_OUTSIDE) {
            scale = beam->scaleX * beam->scaleY;
            if (scale >= beam->fadeStart) {
                scale = (scale - beam->fadeStart) / (beam->fadeEnd - beam->fadeStart);
                if (scale > 1.0f) {
                    scale = 1.0f;
                }
                length = beam->length * scale;
                for (i = 0, point = points; i < BEAM_CORNERS; i++) {
                    dx = point->x - beam->source.x;
                    dy = point->y - beam->source.y;
                    dz = point->z - beam->source.z;
                    scale = (dx * dx) + (dy * dy) + (dz * dz);
                    if (scale != 0.0f) {
                        scale = length / rl_sqrtf(scale);
                    }
                    point[BEAM_CORNERS].x = point->x + (dx * scale);
                    point[BEAM_CORNERS].y = point->y + (dy * scale);
                    point[BEAM_CORNERS].z = point->z + (dz * scale);
                    point++;
                }
                beam->drawFlags |= beam->flags & (BEAM_DRAW_OUTSIDE | BEAM_DRAW_INSIDE);
            }
        }
        count = BEAM_CORNERS;
        if (beam->drawFlags & BEAM_DRAW_OUTSIDE) {
            count = BEAM_CORNERS * 2;
        }
        for (i = 0, point = points, vertex = beam->vertices[beam->vertexSet]; i < count; i++) {
            vertex->x = point->x;
            vertex->y = point->y;
            vertex->z = point->z;
            if (obj->unk88) {
                if (i >= BEAM_CORNERS) {
                    vertex->r = beam->red;
                    vertex->g = beam->green;
                    vertex->b = beam->blue;
                } else {
                    vertex->a = beam->alpha;
                }
            }
            vertex++;
            point++;
        }
    }
    obj->unk88 = 0;
}

void beamScroll(s32 updateRate) {
    s16 i;
    s16 j;
    Triangle *tri;
    s16 *v;

    gBeamScroll = (gBeamScroll + (updateRate * 2)) & BEAM_SCROLL_MASK;
    for (i = 0; i < 3; i++) {
        if (i == 0) {
            tri = gBeamOutsideTriangles;
            v = gBeamOutsideV[0];
        } else {
            tri = gBeamInsideTriangles;
            v = gBeamInsideV[0];
        }
        j = 8;
        while (j--) {
            tri->uv0.v = v[0] + gBeamScroll;
            tri->uv1.v = v[1] + gBeamScroll;
            tri->uv2.v = v[2] + gBeamScroll;
            v += 3;
            tri++;
        }
    }
}

void beamDraw(Gfx **dList, Mtx **mtx, Object *obj) {
    Beam *beam;

    runlinkSetDestructTimer(rl___MODULE00076, 2, 2);
    beam = (Beam *) obj->racer;
    if (beam->flags) {
        camPushModelMtx(dList, mtx, &obj->segment.trans, 1.0f, 0.0f);
        gDPPipeSync((*dList)++);
        gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
        if (beam->drawFlags & BEAM_DRAW_FRONT) {
            texDPTextureX(dList, NULL, 0x17, 0);
            gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 208);
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(beam->vertices[beam->vertexSet]), 4, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(gBeamFrontTriangles), 2, TRIN_DISABLE_TEXTURE);
            gDPPipeSync((*dList)++);
        }
        if (beam->drawFlags & (BEAM_DRAW_OUTSIDE | BEAM_DRAW_INSIDE)) {
            texDPTextureX(dList, (TextureHeader *) obj->sprites[0], 0x17, 0);
            gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(beam->vertices[beam->vertexSet]), 8, 0);
            if (beam->drawFlags & BEAM_DRAW_INSIDE) {
                gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(gBeamInsideTriangles), 8, TRIN_ENABLE_TEXTURE);
            }
            if (beam->drawFlags & BEAM_DRAW_OUTSIDE) {
                gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(gBeamOutsideTriangles), 8, TRIN_ENABLE_TEXTURE);
            }
            gDPPipeSync((*dList)++);
        }
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        camPopModelMtx(dList);
    }
}
