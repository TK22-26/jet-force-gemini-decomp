// RunLink resolves these imports on load. Keep the original header prototypes.
#define texLoadSprite rl_texLoadSprite
#define texLoadTexture rl_texLoadTexture
#define texFreeSprite rl_texFreeSprite
#define texFreeTexture rl_texFreeTexture
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define levelGetLevel rl_levelGetLevel
#define sprSetIA2ColOverride rl_sprSetIA2ColOverride
#define camDoSprite rl_camDoSprite
#define sprClearIA2ColOverride rl_sprClearIA2ColOverride
#define texDPTextureX rl_texDPTextureX
#define camGetPtr rl_camGetPtr

#include "common.h"
#include "camera.h"
#include "level.h"
#include "runLink.h"
#include "textures.h"

#define DROPLET_COUNT 32

typedef enum DropletState {
    DROPLET_FREE,
    DROPLET_FALLING,
    DROPLET_SPLASH
} DropletState;

// camDoSprite uses the ObjectSegment1 layout through the frame at 0x28.
typedef struct Droplet {
    /* 0x00 */ Vec3s rotation;
    /* 0x06 */ u8 state;
    /* 0x07 */ u8 opacity;
    /* 0x08 */ f32 scale;
    /* 0x0C */ Vec3f position;
    /* 0x18 */ f32 groundY;
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ f32 frame;
    /* 0x2C */ s32 vertexSet;
    /* 0x30 */ Vertex vertices[2][4];
} Droplet;

Triangle gDropletTriangles[2] = {
    { { { BACKFACE_DRAW, 0, 1, 3 } }, { 0 }, { 0 }, { 0 } },
    { { { BACKFACE_DRAW, 0, 3, 2 } }, { 0 }, { 0 }, { 0 } },
};
TextureSprite *gDropletSprite = NULL;
TextureSprite *gSplashSprite = NULL;
TextureHeader *gRippleTexture = NULL;
s32 gDropletCount = 0;

Droplet gDroplets[DROPLET_COUNT];
s32 gDropletsLoaded;

// These two exported functions are also called through the import table.
extern void rl_dropletUpdate(Droplet *droplet, s32 updateRate);
extern void rl_dropletFreeLib(void);

void dropletInitLib(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 width;
    s32 height;
    Droplet *droplet;

    gDropletSprite = texLoadSprite(72, 0);
    gSplashSprite = texLoadSprite(69, 0);
    gRippleTexture = texLoadTexture(428);
    for (i = 0, droplet = gDroplets; i < DROPLET_COUNT; i++, droplet++) {
        droplet->state = DROPLET_FREE;
        for (j = 0; j < 2; j++) {
            for (k = 0; k < 4; k++) {
                droplet->vertices[j][k].r = 255;
                droplet->vertices[j][k].g = 255;
                droplet->vertices[j][k].b = 255;
                droplet->vertices[j][k].a = 255;
            }
        }
    }
    gDropletCount = 0;
    if (gRippleTexture != NULL) {
        width = (gRippleTexture->width - 1) << 5;
        height = (gRippleTexture->height - 1) << 5;
        gDropletTriangles[0].uv1.u = width;
        gDropletTriangles[0].uv2.u = width;
        gDropletTriangles[0].uv2.v = height;
        gDropletTriangles[1].uv1.u = width;
        gDropletTriangles[1].uv1.v = height;
        gDropletTriangles[1].uv2.v = height;
    }
    gDropletsLoaded = TRUE;
}

void dropletFreeLib(void) {
    if (gDropletSprite != NULL) {
        texFreeSprite(gDropletSprite);
    }
    if (gSplashSprite != NULL) {
        texFreeSprite(gSplashSprite);
    }
    if (gRippleTexture != NULL) {
        texFreeTexture(gRippleTexture);
    }
    gDropletsLoaded = FALSE;
}

Droplet *dropletAdd(f32 scale, f32 x, f32 y, f32 z, f32 groundY, f32 velX, f32 velY, f32 velZ) {
    s32 i;
    Droplet *droplet;

    if (!gDropletsLoaded) {
        dropletInitLib();
    }
    if (gDropletCount >= DROPLET_COUNT) {
        return NULL;
    }
    for (i = 0, droplet = gDroplets; i < DROPLET_COUNT; i++, droplet++) {
        if (droplet->state == DROPLET_FREE) {
            break;
        }
    }
    if (i < DROPLET_COUNT) {
        droplet->rotation.z_rotation = 0;
        droplet->state = DROPLET_FALLING;
        droplet->opacity = 128;
        droplet->scale = scale;
        droplet->position.x = x;
        droplet->position.y = y;
        droplet->position.z = z;
        droplet->groundY = groundY;
        droplet->velocity.x = velX;
        droplet->velocity.y = velY;
        droplet->velocity.z = velZ;
        droplet->frame = 0.0f;
        droplet->vertexSet = 1;
        gDropletCount++;
    }
    return droplet;
}

void dropletUpdate(Droplet *droplet, s32 updateRate) {
    Vertex *vertex;
    f32 size;
    s16 groundY;

    runlinkSetDestructTimer(1, 50, 10);
    if (droplet->state == DROPLET_FALLING) {
        while (updateRate--) {
            droplet->position.x += droplet->velocity.x;
            droplet->position.y += droplet->velocity.y;
            droplet->position.z += droplet->velocity.z;
            droplet->velocity.y -= 0.3f;
            if (droplet->position.y < droplet->groundY) {
                droplet->position.y = droplet->groundY;
                droplet->state = DROPLET_SPLASH;
                break;
            }
        }
    }
    if (droplet->state == DROPLET_SPLASH) {
        while (updateRate--) {
            droplet->frame += 0.5f;
            droplet->opacity -= 2;
            if (droplet->opacity == 0) {
                droplet->state = DROPLET_FREE;
                gDropletCount--;
                break;
            }
        }
        if (droplet->state != DROPLET_FREE) {
            droplet->vertexSet = 1 - droplet->vertexSet;
            vertex = droplet->vertices[droplet->vertexSet];
            size = droplet->scale * (24.0f - (0.1875f * droplet->opacity));
            groundY = droplet->groundY;
            vertex->x = droplet->position.x - size;
            vertex->y = groundY;
            vertex->z = droplet->position.z + size;
            vertex++;
            vertex->x = droplet->position.x + size;
            vertex->y = groundY;
            vertex->z = droplet->position.z + size;
            vertex++;
            vertex->x = droplet->position.x - size;
            vertex->y = groundY;
            vertex->z = droplet->position.z - size;
            vertex++;
            vertex->x = droplet->position.x + size;
            vertex->y = groundY;
            vertex->z = droplet->position.z - size;
        }
    }
}

void dropletUpdateAll(s32 updateRate) {
    s32 i;
    Droplet *droplet;

    if (gDropletCount != 0) {
        droplet = gDroplets;
        for (i = 0; i < DROPLET_COUNT; i++, droplet++) {
            if (droplet->state != DROPLET_FREE) {
                rl_dropletUpdate(droplet, updateRate);
            }
        }
    }
}

void dropletDraw(Droplet *droplet, Gfx **dList, Mtx **mtx, Vertex **vtx) {
    f32 scale;
    LevelHeader *level;

    if ((droplet->state == DROPLET_FALLING && gDropletSprite != NULL) || droplet->state == DROPLET_SPLASH) {
        level = levelGetLevel();
        scale = droplet->scale;
        if (droplet->state != DROPLET_SPLASH) {
            sprSetIA2ColOverride(255, 255, 255, level->dropletRed, level->dropletGreen, level->dropletBlue);
            droplet->scale = scale;
            camDoSprite(dList, mtx, vtx, (ObjectSegment1 *) droplet, (Sprite *) gDropletSprite, 6, 255);
            sprClearIA2ColOverride();
        } else {
            texDPTextureX(dList, gRippleTexture, 14, 0);
            if (droplet->opacity < 32) {
                gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, droplet->opacity << 3);
            }
            gSPVertexJFG((*dList)++, OS_K0_TO_PHYSICAL(droplet->vertices[droplet->vertexSet]), 4, 0);
            gSPPolygon((*dList)++, OS_K0_TO_PHYSICAL(gDropletTriangles), 2, TRIN_ENABLE_TEXTURE);
            if (gSplashSprite != NULL && droplet->frame < *(u8 *) gSplashSprite) {
                droplet->scale = scale * 0.6f;
                gDPSetPrimColor((*dList)++, 0, 0, level->dropletRed, level->dropletGreen, level->dropletBlue, 160);
                gDPSetEnvColor((*dList)++, 255, 255, 255, 0);
                camDoSprite(dList, mtx, vtx, (ObjectSegment1 *) droplet, (Sprite *) gSplashSprite, 14, 0);
            }
        }
        droplet->scale = scale;
        gDPPipeSync((*dList)++);
        gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
        gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    }
}

void dropletDrawAll(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    s32 i;
    s32 sorted;
    s32 tempIndex;
    s32 count;
    s32 indices[DROPLET_COUNT];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distances[DROPLET_COUNT];
    Camera *camera;
    Droplet *droplet;

    if (gDropletsLoaded && gDropletCount) {
        camera = camGetPtr();
        droplet = gDroplets;
        for (i = 0, count = 0; i < DROPLET_COUNT; i++, droplet++) {
            if (droplet->state != DROPLET_FREE) {
                dx = droplet->position.x - camera->trans.x_position;
                dy = droplet->position.y - camera->trans.y_position;
                dz = droplet->position.z - camera->trans.z_position;
                indices[count] = i;
                distances[count] = dx * dx + dy * dy + dz * dz;
                count++;
            }
        }
        if (count >= 2) {
            do {
                sorted = TRUE;
                for (i = 0; i < count - 1; i++) {
                    if (distances[i + 1] < distances[i]) {
                        dx = distances[i];
                        distances[i] = distances[i + 1];
                        distances[i + 1] = dx;
                        tempIndex = indices[i];
                        indices[i] = indices[i + 1];
                        indices[i + 1] = tempIndex;
                        sorted = FALSE;
                    }
                }
            } while (!sorted);
        }
        for (i = 0; i < count; i++) {
            dropletDraw(&gDroplets[indices[i]], dList, mtx, vtx);
        }
    }
}

void _AutoExit00001(void) {
    rl_dropletFreeLib();
}
