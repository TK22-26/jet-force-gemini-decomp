// RunLink resolves these imports on load. Keep the original header prototypes.
#define pointListRPY rl_pointListRPY
#define changeLightIntensity rl_changeLightIntensity
#define mmAlloc rl_mmAlloc
#define addObjectLight rl_addObjectLight
#define sprSetIA2ColOverride rl_sprSetIA2ColOverride
#define camDoSprite rl_camDoSprite
#define sprClearIA2ColOverride rl_sprClearIA2ColOverride
#define camRestoreModelMtx rl_camRestoreModelMtx
#define texDPTextureX rl_texDPTextureX

#include "common.h"
#include "camera.h"
#include "lights.h"
#include "math/math.h"
#include "memory.h"
#include "objects.h"
#include "textures.h"

#define TRAIL_LENGTH 8
#define TRAIL_VERTICES ((TRAIL_LENGTH + 1) * 2)

/* Size: 0x18 bytes. Starts with the ObjectTransform layout. */
typedef struct LightTrail {
    /* 0x00 */ Vec3s rotation;
    /* 0x06 */ s8 life;
    /* 0x07 */ u8 opacity;
    /* 0x08 */ f32 width;
    /* 0x0C */ Vec3f position;
} LightTrail;

typedef struct ShowLight {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ Vec3f position;
} ShowLight;

/* Size: 0x258 bytes. camDoSprite uses the start as an ObjectSegment1. */
typedef struct LightShowSpot {
    /* 0x000 */ Vec3s rotation;
    /* 0x006 */ s16 radius;
    /* 0x008 */ f32 scale;
    /* 0x00C */ Vec3f position;
    /* 0x018 */ s16 trailWidth;
    /* 0x01A */ Vec3s spin;
    /* 0x020 */ u8 red;
    /* 0x021 */ u8 green;
    /* 0x022 */ u8 blue;
    /* 0x023 */ u8 opacity;
    /* 0x024 */ f32 unk24;
    /* 0x028 */ ShowLight *light;
    /* 0x02C */ u8 trailTail;
    /* 0x02D */ u8 trailHead;
    /* 0x02E */ u8 trailCount;
    /* 0x02F */ u8 vertexSet;
    /* 0x030 */ LightTrail trail[TRAIL_LENGTH];
    /* 0x0F0 */ Vertex vertices[2][TRAIL_VERTICES];
} LightShowSpot;

typedef struct LightShow {
    /* 0x00 */ u8 numSpots;
    /* 0x02 */ s16 opacity;
    /* 0x04 */ LightShowSpot *spots;
} LightShow;

/* Size: 0x0E bytes */
typedef struct LightShowSpotEntry {
    /* 0x00 */ s8 rotationX;
    /* 0x01 */ s8 rotationY;
    /* 0x02 */ s8 rotationZ;
    /* 0x03 */ s8 spinX;
    /* 0x04 */ s8 spinY;
    /* 0x05 */ s8 spinZ;
    /* 0x06 */ u8 red;
    /* 0x07 */ u8 green;
    /* 0x08 */ u8 blue;
    /* 0x09 */ u8 scale;
    /* 0x0A */ u8 trailWidth;
    /* 0x0B */ u8 radius;
    /* 0x0C */ u16 lightFlags;
} LightShowSpotEntry;

typedef struct LightShowEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 numSpots;
    /* 0x0B */ u8 opacity;
    /* 0x0C */ LightShowSpotEntry spots[1];
} LightShowEntry;

typedef struct LightShowHeader {
    /* 0x00 */ u8 pad0[0xAC];
    /* 0xAC */ Sprite **sprites;
} LightShowHeader;

// View of Object with the fields used here.
typedef struct LightShowObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x24];
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ LightShowHeader *header;
    /* 0x44 */ u8 pad44[0x24];
    /* 0x68 */ LightShow *show;
    /* 0x6C */ TextureHeader **textures;
} LightShowObject;

Triangle gLightTrailTriangles[TRAIL_LENGTH * 2] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { { { 0, 0 } } }, { { { 0, 480 } } }, { { { 256, 0 } } } },
    { { { BACKFACE_DRAW, 1, 2, 3 } }, { { { 0, 480 } } }, { { { 256, 0 } } }, { { { 256, 480 } } } },
    { { { BACKFACE_DRAW, 2, 3, 4 } }, { { { 256, 0 } } }, { { { 256, 480 } } }, { { { 512, 0 } } } },
    { { { BACKFACE_DRAW, 3, 4, 5 } }, { { { 256, 480 } } }, { { { 512, 0 } } }, { { { 512, 480 } } } },
    { { { BACKFACE_DRAW, 4, 5, 6 } }, { { { 512, 0 } } }, { { { 512, 480 } } }, { { { 768, 0 } } } },
    { { { BACKFACE_DRAW, 5, 6, 7 } }, { { { 512, 480 } } }, { { { 768, 0 } } }, { { { 768, 480 } } } },
    { { { BACKFACE_DRAW, 6, 7, 8 } }, { { { 768, 0 } } }, { { { 768, 480 } } }, { { { 1024, 0 } } } },
    { { { BACKFACE_DRAW, 7, 8, 9 } }, { { { 768, 480 } } }, { { { 1024, 0 } } }, { { { 1024, 480 } } } },
    { { { BACKFACE_DRAW, 8, 9, 10 } }, { { { 1024, 0 } } }, { { { 1024, 480 } } }, { { { 1280, 0 } } } },
    { { { BACKFACE_DRAW, 9, 10, 11 } }, { { { 1024, 480 } } }, { { { 1280, 0 } } }, { { { 1280, 480 } } } },
    { { { BACKFACE_DRAW, 10, 11, 12 } }, { { { 1280, 0 } } }, { { { 1280, 480 } } }, { { { 1536, 0 } } } },
    { { { BACKFACE_DRAW, 11, 12, 13 } }, { { { 1280, 480 } } }, { { { 1536, 0 } } }, { { { 1536, 480 } } } },
    { { { BACKFACE_DRAW, 12, 13, 14 } }, { { { 1536, 0 } } }, { { { 1536, 480 } } }, { { { 1792, 0 } } } },
    { { { BACKFACE_DRAW, 13, 14, 15 } }, { { { 1536, 480 } } }, { { { 1792, 0 } } }, { { { 1792, 480 } } } },
    { { { BACKFACE_DRAW, 14, 15, 16 } }, { { { 1792, 0 } } }, { { { 1792, 480 } } }, { { { 2048, 0 } } } },
    { { { BACKFACE_DRAW, 15, 16, 17 } }, { { { 1792, 480 } } }, { { { 2048, 0 } } }, { { { 2048, 480 } } } },
};

void lightShowAddTrailEdge(Vertex **vertices, LightTrail *trail, s32 opacity) {
    Vec3f points[2];

    points[0].x = -trail->width;
    points[0].y = 0.0f;
    points[0].z = 0.0f;
    points[1].x = trail->width;
    points[1].y = 0.0f;
    points[1].z = 0.0f;
    pointListRPY(2, &trail->rotation, points[0].f, points[0].f);
    points[0].x += trail->position.x;
    points[0].y += trail->position.y;
    points[0].z += trail->position.z;
    points[1].x += trail->position.x;
    points[1].y += trail->position.y;
    points[1].z += trail->position.z;
    (*vertices)->x = points[0].x;
    (*vertices)->y = points[0].y;
    (*vertices)->z = points[0].z;
    (*vertices)->r = 255;
    (*vertices)->g = 255;
    (*vertices)->b = 255;
    (*vertices)->a = opacity;
    (*vertices)++;
    (*vertices)->x = points[1].x;
    (*vertices)->y = points[1].y;
    (*vertices)->z = points[1].z;
    (*vertices)->r = 255;
    (*vertices)->g = 255;
    (*vertices)->b = 255;
    (*vertices)->a = opacity;
    (*vertices)++;
}

void lightShowBuildTrail(LightShowSpot *spot) {
    s32 i;
    f32 scale;
    Vertex *vertices;

    if (spot->trailCount != 0) {
        spot->vertexSet ^= 1;
        vertices = spot->vertices[spot->vertexSet];
        scale = spot->scale;
        spot->scale = spot->trailWidth;
        lightShowAddTrailEdge(&vertices, (LightTrail *) spot, spot->opacity);
        spot->scale = scale;
        i = spot->trailHead;
        do {
            i--;
            if (i < 0) {
                i = TRAIL_LENGTH - 1;
            }
            lightShowAddTrailEdge(&vertices, &spot->trail[i], spot->trail[i].opacity);
        } while (i != spot->trailTail);
    }
}

void lightShowMoveSpot(LightShowObject *obj, LightShowSpot *spot, s32 updateRate) {
    LightShow *show;
    LightTrail *trail;
    ShowLight *light;
    s32 i;

    show = obj->show;
    if (spot->trailCount) {
        i = spot->trailTail;
        do {
            trail = &spot->trail[i];
            i++;
            if (i >= TRAIL_LENGTH) {
                i = 0;
            }
            trail->life--;
            if (trail->life < 0) {
                spot->trailTail = i;
                spot->trailCount--;
            } else {
                trail->opacity = (trail->life * 36 * spot->opacity) >> 8;
            }
        } while (i != spot->trailHead);
    }
    spot->opacity = show->opacity;
    if (spot->trailCount < TRAIL_LENGTH && spot->opacity != 0) {
        trail = &spot->trail[spot->trailHead];
        spot->trailCount++;
        spot->trailHead++;
        if (spot->trailHead >= TRAIL_LENGTH) {
            spot->trailHead = 0;
        }
        trail->rotation.x = spot->rotation.x;
        trail->rotation.y = spot->rotation.y;
        trail->rotation.z = spot->rotation.z;
        trail->life = TRAIL_LENGTH - 1;
        trail->opacity = (trail->life * 36 * spot->opacity) >> 8;
        trail->width = spot->trailWidth;
        trail->position.x = spot->position.x;
        trail->position.y = spot->position.y;
        trail->position.z = spot->position.z;
    }
    spot->rotation.x += spot->spin.x * updateRate;
    spot->rotation.y += spot->spin.y * updateRate;
    spot->rotation.z += spot->spin.z * updateRate;
    spot->position.x = 0.0f;
    spot->position.y = spot->radius;
    spot->position.z = 0.0f;
    pointListRPY(1, &spot->rotation, spot->position.f, spot->position.f);
    spot->position.x += obj->trans.position.x;
    spot->position.y += obj->trans.position.y;
    spot->position.z += obj->trans.position.z;
    light = spot->light;
    if (light != NULL) {
        light->position.x = spot->position.x;
        light->position.y = spot->position.y;
        light->position.z = spot->position.z;
        changeLightIntensity((UnkLight *) light, spot->opacity);
    }
}

void lightShowUpdateSpot(LightShowObject *obj, LightShowSpot *spot, s32 updateRate) {
    lightShowMoveSpot(obj, spot, updateRate);
    lightShowBuildTrail(spot);
}

void lightShowInit(LightShowObject *obj, LightShowEntry *entry) {
    LightShow *show;
    LightShowSpot *spot;
    ObjectHeader48 light;
    LightShowSpotEntry *spotEntry;
    s32 i;

    show = obj->show;
    show->spots = (LightShowSpot *) mmAlloc(entry->numSpots * sizeof(LightShowSpot), COLOUR_TAG_RED);
    if (show->spots != NULL) {
        show->numSpots = entry->numSpots;
        show->opacity = entry->opacity;
        spot = show->spots;
        spotEntry = entry->spots;
        i = entry->numSpots;
        while (i--) {
            spot->rotation.x = spotEntry->rotationX << 8;
            spot->rotation.y = spotEntry->rotationY << 8;
            spot->rotation.z = spotEntry->rotationZ << 8;
            spot->radius = spotEntry->radius << 2;
            spot->scale = spotEntry->scale * 0.1f;
            spot->position.x = 0.0f;
            spot->position.y = spot->radius;
            spot->position.z = 0.0f;
            pointListRPY(1, &spot->rotation, spot->position.f, spot->position.f);
            spot->position.x += obj->trans.position.x;
            spot->position.y += obj->trans.position.y;
            spot->position.z += obj->trans.position.z;
            spot->trailWidth = spotEntry->trailWidth;
            spot->spin.x = spotEntry->spinX << 4;
            spot->spin.y = spotEntry->spinY << 4;
            spot->spin.z = spotEntry->spinZ << 4;
            spot->red = spotEntry->red;
            spot->green = spotEntry->green;
            spot->blue = spotEntry->blue;
            spot->opacity = entry->opacity;
            spot->unk24 = 0.0f;
            if (spotEntry->lightFlags & 1) {
                light.unk0 = 1;
                light.unk1 = 3;
                light.unk2 = spotEntry->lightFlags;
                light.unk3 = -1;
                light.unk4 = 0;
                light.unk6 = 0;
                light.unk8 = 0;
                light.unkA = 0;
                light.unkC = 192;
                light.unkE = 192;
                light.unk10 = spot->red;
                light.unk11 = spot->green;
                light.unk12 = spot->blue;
                light.unk13 = spot->opacity;
                light.unk14 = -1;
                light.unk16 = 0;
                light.unk17 = 0;
                spot->light = (ShowLight *) addObjectLight(NULL, &light);
            } else {
                spot->light = NULL;
            }
            spot->trailTail = 0;
            spot->trailHead = 0;
            spot->trailCount = 0;
            spot->vertexSet = 1;
            spotEntry++;
            spot++;
        }
    } else {
        show->numSpots = 0;
    }
    obj->unk3C = 0;
}

void lightShowControl(LightShowObject *obj, s32 updateRate) {
    LightShow *show;
    LightShowSpot *spot;
    s32 i;

    show = obj->show;
    i = show->numSpots;
    spot = show->spots;
    while (i--) {
        lightShowUpdateSpot(obj, spot++, updateRate);
    }
}

void lightShowDrawTrail(Gfx **dList, LightShowSpot *spot) {
    s32 numVertices;
    s32 numTriangles;

    if (spot->trailCount != 0) {
        // Two triangles for each step, and two more vertices to close the last one.
        numTriangles = spot->trailCount << 1;
        numVertices = numTriangles + 2;
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
        gDPSetEnvColor((*dList)++, spot->red, spot->green, spot->blue, 255);
        gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(spot->vertices[spot->vertexSet]), numVertices, 0);
        gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(gLightTrailTriangles), numTriangles, TRIN_ENABLE_TEXTURE);
    }
}

void lightShowDrawSpot(Gfx **dList, Mtx **mtx, Vertex **vertices, LightShowSpot *spot, Sprite *sprite) {
    if (spot->opacity != 0) {
        sprSetIA2ColOverride(255, 255, 255, spot->red, spot->green, spot->blue);
        camDoSprite(dList, mtx, vertices, (ObjectSegment1 *) spot, sprite, 0xE, spot->opacity);
        sprClearIA2ColOverride();
    }
}

void lightShowDraw(Gfx **dList, Mtx **mtx, Vertex **vertices, LightShowObject *obj) {
    LightShow *show;
    LightShowSpot *spot;
    s32 i;

    show = obj->show;
    camRestoreModelMtx(dList);
    texDPTextureX(dList, obj->textures[0], 0x213, 0);
    i = show->numSpots;
    spot = show->spots;
    while (i--) {
        lightShowDrawTrail(dList, spot++);
    }
    i = show->numSpots;
    spot = show->spots;
    while (i--) {
        lightShowDrawSpot(dList, mtx, vertices, spot++, obj->header->sprites[0]);
    }
    gDPPipeSync((*dList)++);
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
}
