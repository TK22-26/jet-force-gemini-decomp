// RunLink resolves these imports on load. Keep the original header prototypes.
#define texLoadTexture rl_texLoadTexture
#define texLoadSprite rl_texLoadSprite
#define texFreeTexture rl_texFreeTexture
#define texFreeSprite rl_texFreeSprite
#define texAnimateSprite rl_texAnimateSprite
#define texDPTextureX rl_texDPTextureX
#define sprSetIA2ColOverride rl_sprSetIA2ColOverride
#define sprClearIA2ColOverride rl_sprClearIA2ColOverride
#define mathRnd rl_mathRnd
#define Arctanf rl_Arctanf
#define Cosf rl_Cosf
#define Sinf rl_Sinf
#define trackGetTrack rl_trackGetTrack
#define trackNearestIntersection rl_trackNearestIntersection
#define amSndPlayXYZ rl_amSndPlayXYZ
#define camGetProjZ rl_camGetProjZ
#define camDoSpriteDirect rl_camDoSpriteDirect
#define objDrawTracer rl_objDrawTracer
#define rainbowblood rl_rainbowblood

#include "common.h"
#undef sqrtf
#define sqrtf rl_sqrtf
#include "audio.h"
#include "camera.h"
#include "math/math.h"
#include "textures.h"
#include "track.h"
#include "overlays/blood.h"

#define BLOOD_SPURT_COUNT 64
#define BLOOD_HIT_SPRITE_COUNT 5
#define BLOOD_COLOUR_COUNT 8
#ifdef VERSION_pal
#define BLOOD_FADE_TIME 100
#else
#define BLOOD_FADE_TIME 120
#endif
#define BLOOD_SPLAT_SIZE 10.0f
#define BLOOD_SURFACE_NO_SPLAT 3

typedef enum BloodSpurtState {
    BLOOD_SPURT_FREE,
    BLOOD_SPURT_FALLING,
    BLOOD_SPURT_SPLASH,
    BLOOD_SPURT_SPLAT
} BloodSpurtState;

/* Size: 0x54 bytes */
typedef struct BloodSpurt {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ Vec3f lastPosition;
    /* 0x18 */ Vec3f velocity;
    /* 0x24 */ f32 frame;
    /* 0x28 */ f32 scale;
    /* 0x2C */ Vec4f plane; // Surface the spurt landed on
    /* 0x3C */ s16 timer;
    /* 0x3E */ Vec3s corners[2]; // Offsets from the centre of the splat. The other two corners mirror these.
    /* 0x4A */ u8 state;
    /* 0x4B */ u8 tracer;
    /* 0x4C */ s16 brightness; // 0-255 with five fractional bits
    /* 0x4E */ s16 targetBrightness;
    /* 0x50 */ u8 colour;
    /* 0x51 */ u8 splat;
    /* 0x52 */ u8 hasSplat;
} BloodSpurt;

/* Size: 0x18 bytes */
typedef struct BloodHitSprite {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ f32 frame;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ u8 opacity;
    /* 0x15 */ u8 colour;
    /* 0x16 */ u8 active;
} BloodHitSprite;

/* Same layout as TrackNearestResult in track.c. */
typedef struct BloodIntersection {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f position;
    /* 0x10 */ Vec4f plane;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u32 flags;
    /* 0x28 */ u32 surface;
} BloodIntersection;

typedef struct Track {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s16 minY;
} Track;

extern u8 rainbowblood;

extern f32 rl_sqrtf(f32 value);
Track *trackGetTrack(void);
f32 camGetProjZ(f32 x, f32 y, f32 z);
s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
void camDoSpriteDirect(Gfx **dList, Mtx **mtx, Vertex **vtx, TextureSprite *sprite, s16 x, s16 y, s16 z, s16 angle,
                       f32 scale, f32 frame, s32 flags, u8 opacity);
void objDrawTracer(Gfx **dList, Vertex **vtx, TextureHeader *texture, Triangle *triangles, Vec3f *start, Vec3f *end,
                   f32 width, u32 primColour, u32 envColour, s32 flags);

Triangle gBloodTracerTriangles[2] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0, 0x1E0 }, { 0, 0 }, { 0x7E0, 0x200 } },
    { { { BACKFACE_DRAW, 1, 3, 2 } }, { 0, 0 }, { 0x7E0, 0 }, { 0x7E0, 0x200 } },
};
Triangle gBloodTracerTriangles2[2] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0, 0x2A0 }, { 0, 0 }, { 0x5E0, 0x2C0 } },
    { { { BACKFACE_DRAW, 1, 3, 2 } }, { 0, 0 }, { 0x5E0, 0 }, { 0x5E0, 0x2C0 } },
};
Triangle gBloodSplatTriangles[2] = {
    { { { BACKFACE_DRAW, 0, 1, 2 } }, { 0, 0 }, { 0x3E0, 0 }, { 0, 0x3E0 } },
    { { { BACKFACE_DRAW, 2, 3, 1 } }, { 0, 0x3E0 }, { 0x3E0, 0x3E0 }, { 0x3E0, 0 } },
};
s32 gBloodLoaded = FALSE;
s32 gBloodSpurtColours[BLOOD_COLOUR_COUNT * 3] = {
#ifdef VERSION_jpn
    0, 12, 80, 0, 80, 19, 0, 0, 0, 255, 0, 255, 170, 255, 0, 147, 99, 48, 128, 0, 255, 80, 0, 0,
#else
    80, 0, 0, 0, 80, 19, 0, 0, 0, 0, 12, 80, 170, 255, 0, 147, 99, 48, 128, 0, 255, 255, 0, 255,
#endif
};
s32 gBloodHitSpriteColours[BLOOD_COLOUR_COUNT * 3] = {
#ifdef VERSION_jpn
    0, 32, 192, 0, 160, 40, 0, 0, 0, 255, 0, 255, 170, 255, 0, 147, 99, 48, 128, 0, 255, 160, 0, 0,
#else
    160, 0, 0, 0, 160, 40, 0, 0, 0, 0, 32, 192, 170, 255, 0, 147, 99, 48, 128, 0, 255, 255, 0, 255,
#endif
};

s32 gBloodSpurtCount;
s32 gBloodHitSpriteCount;
TextureHeader *gBloodTracerTextures[2];
TextureHeader *gBloodSplatTextures[3];
TextureSprite *gBloodSprite;
BloodSpurt gBloodSpurts[BLOOD_SPURT_COUNT];
BloodHitSprite gBloodHitSprites[BLOOD_HIT_SPRITE_COUNT];
s32 gBloodOddFrame; // Each spurt tests for collision on every other update.

void bloodSpurtInitLib(void) {
    s32 i;
    BloodSpurt *spurt;

    gBloodTracerTextures[0] = texLoadTexture(368);
    gBloodTracerTextures[1] = texLoadTexture(369);
    gBloodSplatTextures[0] = texLoadTexture(370);
    gBloodSplatTextures[1] = texLoadTexture(371);
    gBloodSplatTextures[2] = texLoadTexture(372);
    gBloodSprite = texLoadSprite(67, 1);
    for (i = 0, spurt = gBloodSpurts; TRUE;) {
        i++;
        spurt++;
        spurt[-1].state = BLOOD_SPURT_FREE;
        if (i < BLOOD_SPURT_COUNT) {
            continue;
        }
        break;
    }
    gBloodHitSprites[0].active = FALSE;
    gBloodLoaded = TRUE;
    gBloodSpurtCount = 0;
    gBloodHitSpriteCount = 0;
    gBloodOddFrame = 0;
}

void bloodSpurtFreeLib(void) {
    s32 i;
    BloodSpurt *spurt;

    if (gBloodLoaded) {
        if (gBloodTracerTextures[0] != NULL) {
            texFreeTexture(gBloodTracerTextures[0]);
        }
        if (gBloodTracerTextures[1] != NULL) {
            texFreeTexture(gBloodTracerTextures[1]);
        }
        if (gBloodSplatTextures[0] != NULL) {
            texFreeTexture(gBloodSplatTextures[0]);
        }
        if (gBloodSplatTextures[1] != NULL) {
            texFreeTexture(gBloodSplatTextures[1]);
        }
        if (gBloodSplatTextures[2] != NULL) {
            texFreeTexture(gBloodSplatTextures[2]);
        }
        if (gBloodSprite != NULL) {
            texFreeSprite(gBloodSprite);
        }
        for (i = 0, spurt = gBloodSpurts; TRUE;) {
            i++;
            spurt++;
            spurt[-1].state = BLOOD_SPURT_FREE;
            if (i < BLOOD_SPURT_COUNT) {
                continue;
            }
            break;
        }
        gBloodHitSprites[0].active = FALSE;
    }
    gBloodLoaded = FALSE;
    gBloodSpurtCount = 0;
    gBloodHitSpriteCount = 0;
}

void bloodSpurtAdd(f32 x, f32 y, f32 z, f32 dirX, f32 dirY, f32 dirZ, s32 brightness, s32 colour, f32 scale) {
    BloodSpurt *spurt;
    s32 i;

    if (!gBloodLoaded) {
        bloodSpurtInitLib();
    }
    if (gBloodSpurtCount < BLOOD_SPURT_COUNT) {
        for (i = 0, spurt = gBloodSpurts; i < BLOOD_SPURT_COUNT; i++, spurt++) {
            if (spurt->state == BLOOD_SPURT_FREE) {
                break;
            }
        }
        if (i < BLOOD_SPURT_COUNT) {
            spurt->velocity.x = dirX;
            spurt->velocity.y = dirY;
            spurt->velocity.z = dirZ;
            spurt->scale = scale;
            spurt->frame = 0.0f;
            spurt->state = BLOOD_SPURT_FALLING;
            spurt->timer = 300;
            spurt->lastPosition.x = x;
            spurt->lastPosition.y = y;
            spurt->lastPosition.z = z;
            spurt->position.x = x;
            spurt->position.y = y;
            spurt->position.z = z;
            spurt->tracer = mathRnd(0, 1);
            spurt->targetBrightness = spurt->brightness = brightness << 5;
            if (rainbowblood) {
                spurt->colour = mathRnd(0, 7);
            } else {
                spurt->colour = colour;
            }
            spurt->splat = mathRnd(0, 2);
            gBloodSpurtCount++;
        }
    }
}

void bloodHitSpriteAdd(f32 x, f32 y, f32 z, s32 opacity, s32 colour) {
    s32 i;
    BloodHitSprite *hitSprite;

    if (!gBloodLoaded) {
        bloodSpurtInitLib();
    }
    if (gBloodHitSpriteCount < BLOOD_HIT_SPRITE_COUNT) {
        for (i = 0, hitSprite = gBloodHitSprites; i < BLOOD_HIT_SPRITE_COUNT; i++, hitSprite++) {
            if (!hitSprite->active) {
                break;
            }
        }
        if (i < BLOOD_HIT_SPRITE_COUNT) {
            hitSprite->position.x = x;
            hitSprite->position.y = y;
            hitSprite->position.z = z;
            hitSprite->opacity = opacity;
            hitSprite->colour = colour;
            hitSprite->active = TRUE;
            hitSprite->frame = 0.0f;
            gBloodHitSpriteCount++;
        }
    }
}

void bloodSpurtUpdateAll(s32 updateRate) {
    s32 i;
    BloodSpurt *spurt;
    f32 delta;
    f32 minY;
    f32 sinRoll;
    f32 cosRoll;
    f32 sinPitch;
    f32 cosPitch;
    f32 sinYaw;
    f32 cosYaw;
    f32 x;
    f32 y;
    f32 z;
    BloodHitSprite *hitSprite;
    BloodIntersection hit;
    s32 animFlags;
    s16 pitch;
    s16 yaw;
    s16 roll;
    s32 isFree;
    s32 isOdd;
    Track *track;

    delta = updateRate;
    animFlags = 1;
    track = trackGetTrack();
    minY = track->minY - 1000.0f;
    for (i = 0, spurt = gBloodSpurts; i < BLOOD_SPURT_COUNT; i++, spurt++) {
        switch (spurt->state) {
            case BLOOD_SPURT_FALLING:
#ifdef VERSION_pal
                spurt->position.y +=
                    spurt->velocity.y * delta * 1.2f + (-0.05f * delta * delta * 1.44f);
#elif defined(VERSION_jpn)
                spurt->position.y += spurt->velocity.y * delta + (-0.05f * delta * delta);
#else
                spurt->position.y += spurt->velocity.y * delta;
#endif
                if (spurt->position.y < minY) {
                    spurt->state = BLOOD_SPURT_FREE;
                    gBloodSpurtCount--;
                    break;
                }
#ifdef VERSION_pal
                spurt->position.x += spurt->velocity.x * delta * 1.2f;
                spurt->position.z += spurt->velocity.z * delta * 1.2f;
                spurt->velocity.y += -0.1f * delta * 1.2f;
#elif defined(VERSION_jpn)
                spurt->position.x += spurt->velocity.x * delta;
                spurt->position.z += spurt->velocity.z * delta;
                spurt->velocity.y += -0.1f * delta;
#else
                spurt->position.x += spurt->velocity.x * delta;
                spurt->position.z += spurt->velocity.z * delta;
                spurt->velocity.y -= 0.1f * updateRate;
#endif
                isOdd = i & 1;
                if ((isOdd && gBloodOddFrame) || (!isOdd && !gBloodOddFrame)) {
                    if (trackNearestIntersection(0, &spurt->lastPosition, &spurt->position, &hit, 0x2000, 0)) {
                        spurt->plane.x = hit.plane.x;
                        spurt->plane.y = hit.plane.y;
                        spurt->plane.z = hit.plane.z;
                        spurt->plane.w = hit.plane.w;
                        spurt->position.x = hit.position.x;
                        spurt->position.y = hit.position.y;
                        spurt->position.z = hit.position.z;
                        spurt->targetBrightness = (255 - (((hit.flags >> 22) & 7) << 5)) << 5;
                        spurt->scale *= 2.0f + ((mathRnd(0, 255) - 128) * 0.0078f);
                        amSndPlayXYZ(mathRnd(0, 3) + 170, spurt->position.x, spurt->position.y, spurt->position.z, 4,
                                     NULL);
                        if (hit.unk0 == 0 && hit.surface != BLOOD_SURFACE_NO_SPLAT) {
                            pitch = Arctanf(hit.plane.y, sqrtf((hit.plane.z * hit.plane.z) +
                                                               (hit.plane.x * hit.plane.x))) - 0x4000;
                            yaw = Arctanf(-hit.plane.x, -hit.plane.z);
                            roll = mathRnd(-0x8000, 0x7FFF);
                            cosRoll = Cosf(roll);
                            sinRoll = Sinf(roll);
                            cosPitch = Cosf(-pitch);
                            sinPitch = Sinf(-pitch);
                            cosYaw = Cosf(yaw);
                            sinYaw = Sinf(yaw);
                            x = ((-BLOOD_SPLAT_SIZE * cosRoll) + (BLOOD_SPLAT_SIZE * sinRoll)) * spurt->scale;
                            y = ((BLOOD_SPLAT_SIZE * cosRoll) - (-BLOOD_SPLAT_SIZE * sinRoll)) * spurt->scale;
                            z = y * cosPitch;
                            spurt->corners[0].y = y * sinPitch;
                            spurt->corners[0].x = (x * cosYaw) + (z * sinYaw);
                            spurt->corners[0].z = (z * cosYaw) - (x * sinYaw);
                            x = ((BLOOD_SPLAT_SIZE * cosRoll) + (BLOOD_SPLAT_SIZE * sinRoll)) * spurt->scale;
                            y = ((BLOOD_SPLAT_SIZE * cosRoll) - (BLOOD_SPLAT_SIZE * sinRoll)) * spurt->scale;
                            z = y * cosPitch;
                            spurt->corners[1].y = y * sinPitch;
                            spurt->corners[1].x = (x * cosYaw) + (z * sinYaw);
                            spurt->corners[1].z = (z * cosYaw) - (x * sinYaw);
                            spurt->hasSplat = TRUE;
                        } else {
                            spurt->hasSplat = FALSE;
                        }
                        spurt->state = BLOOD_SPURT_SPLASH;
                    } else {
                        spurt->lastPosition.x = spurt->position.x;
                        spurt->lastPosition.y = spurt->position.y;
                        spurt->lastPosition.z = spurt->position.z;
                    }
                }
                break;
            case BLOOD_SPURT_SPLASH:
                spurt->brightness += (spurt->targetBrightness - spurt->brightness) >> 1;
                if (texAnimateSprite(gBloodSprite, &animFlags, 12, &spurt->frame, updateRate)) {
                    spurt->state = BLOOD_SPURT_SPLAT;
                }
                break;
            case BLOOD_SPURT_SPLAT:
                spurt->timer -= updateRate;
                if (spurt->timer < 0) {
                    spurt->state = BLOOD_SPURT_FREE;
                    gBloodSpurtCount--;
                }
                break;
        }
    }
    gBloodOddFrame ^= 1;
    animFlags = 1;
    for (i = 0, hitSprite = gBloodHitSprites; i < BLOOD_HIT_SPRITE_COUNT; i++, hitSprite++) {
        isFree = (hitSprite->active == 0);
        if (!isFree) {
            if (texAnimateSprite(gBloodSprite, &animFlags, 15, &hitSprite->frame, updateRate)) {
                hitSprite->active = FALSE;
                gBloodHitSpriteCount--;
            }
        }
    }
}

void bloodSpurtsDraw(Gfx **dList, Mtx **mtx, Vertex **vtx) {
    s32 i;
    BloodSpurt *spurt;
    s32 alpha;
    s32 *colour;
    s32 brightness;
    u32 whiteColour;
    u32 bloodColour;
    s32 white;
    s32 red;
    s32 green;
    s32 blue;
    Vec3f end;
    f32 x;
    f32 y;
    f32 z;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 lift;
    f32 distance;
    BloodHitSprite *hitSprite;
    Triangle *triangles;
    Vertex *vertex;
    Vertex *vertices;
    s32 j;
    f32 length;
    s16 rotation[3];
    Gfx *gfx;
    Mtx *matrix;
    f32 *normal;

    gfx = *dList;
    matrix = *mtx;
    vertices = *vtx;
    // Retail clears one halfword on the stack. Its use and the size of the array are uncertain.
    rotation[0] = 0;
    for (i = 0, spurt = gBloodSpurts; i < BLOOD_SPURT_COUNT; i++, spurt++) {
        if (spurt->state != BLOOD_SPURT_FREE) {
            brightness = spurt->brightness;
            whiteColour = (((brightness * 255) >> 5) & 0xFF00) | ((((brightness * 255) >> 5) & 0xFF00) << 8) | ((((brightness * 255) >> 5) & 0xFF00) << 16) | 0xFF;
            colour = &gBloodSpurtColours[spurt->colour * 3];
            bloodColour = (((brightness * colour[0]) << 11) & 0xFF000000) | (((brightness * colour[1]) << 3) & 0xFF0000) |
                          (((colour[2] * brightness) >> 5) & 0xFF00) | 0xFF;
        }
        if ((spurt->state == BLOOD_SPURT_SPLASH || spurt->state == BLOOD_SPURT_SPLAT) && spurt->hasSplat) {
            if (spurt->timer < BLOOD_FADE_TIME) {
                alpha = (spurt->timer * 255) / BLOOD_FADE_TIME;
            } else {
                alpha = 255;
            }
            if (gBloodSplatTextures[spurt->splat] != NULL) {
                texDPTextureX(&gfx, gBloodSplatTextures[spurt->splat], 0x203, 0);
                gDPPipeSync(gfx++);
                gDPSetPrimColorRGBA(gfx++, (whiteColour & ~0xFF) | alpha);
                gDPSetEnvColorRGBA(gfx++, (bloodColour & ~0xFF) | alpha);
                gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(vertices), 4, 0);
                gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(gBloodSplatTriangles), 2, TRIN_ENABLE_TEXTURE);
                // Lift the splat further from the surface in the distance.
                lift = 2.0f;
                distance = -camGetProjZ(spurt->position.x, spurt->position.y, spurt->position.z);
                normal = &spurt->plane.x;
                if (distance < 0.0f) {
                    distance = -distance;
                }
                distance -= 250.0f;
                if (distance < 0.0f) {
                    distance = 0.0f;
                }
                if (distance > 1024.0f) {
                    distance = 1024.0f;
                }
                lift += distance * 0.01f;
                vertex = vertices;
                x = (normal[0] * lift) + spurt->position.x;
                y = (normal[1] * lift) + spurt->position.y;
                z = (normal[2] * lift) + spurt->position.z;
                vertex->x = spurt->corners[0].x + x;
                vertex->y = spurt->corners[0].y + y;
                vertex->z = spurt->corners[0].z + z;
                vertex++;
                vertex->x = spurt->corners[1].x + x;
                vertex->y = spurt->corners[1].y + y;
                vertex->z = spurt->corners[1].z + z;
                vertex++;
                vertex->x = x - spurt->corners[1].x;
                vertex->y = y - spurt->corners[1].y;
                vertex->z = z - spurt->corners[1].z;
                vertex++;
                vertex->x = x - spurt->corners[0].x;
                vertex->y = y - spurt->corners[0].y;
                vertex->z = z - spurt->corners[0].z;
                for (j = 0; j < 4; j++) {
                    vertices->r = 255;
                    vertices->g = 255;
                    vertices->b = 255;
                    vertices->a = 255;
                    vertices++;
                }
            }
        }
        switch (spurt->state) {
            case BLOOD_SPURT_FALLING:
                dx = spurt->velocity.x;
                dy = spurt->velocity.y;
                dz = spurt->velocity.z;
                length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
                if (length == 0.0f) {
                    length = 0.0f;
                } else {
                    length = 40.0f / length;
                }
                length *= spurt->scale;
                dx *= length;
                dy *= length;
                dz *= length;
                end.x = spurt->position.x - dx;
                end.y = spurt->position.y - dy;
                end.z = spurt->position.z - dz;
                if (spurt->tracer == 0) {
                    triangles = gBloodTracerTriangles;
                } else {
                    triangles = gBloodTracerTriangles2;
                }
                objDrawTracer(&gfx, &vertices, gBloodTracerTextures[spurt->tracer], triangles, &spurt->position, &end,
                              spurt->scale * 8.0f, whiteColour, bloodColour, 0x200);
                break;
            case BLOOD_SPURT_SPLASH:
                colour = &gBloodSpurtColours[spurt->colour * 3];
                red = ((colour[0] * brightness) >> 13) & 0xFF;
                green = ((colour[1] * brightness) >> 13) & 0xFF;
                blue = ((colour[2] * brightness) >> 13) & 0xFF;
                white = ((brightness * 255) >> 13) & 0xFF;
                sprSetIA2ColOverride(white, white, white, red, green, blue);
                camDoSpriteDirect(&gfx, &matrix, &vertices, gBloodSprite, spurt->position.x, spurt->position.y,
                                  spurt->position.z, 0, spurt->scale * 1.8f, spurt->frame, 14, 255);
                sprClearIA2ColOverride();
                break;
        }
    }
    for (i = 0, hitSprite = gBloodHitSprites; i < BLOOD_HIT_SPRITE_COUNT; i++, hitSprite++) {
        if (hitSprite->active) {
            brightness = hitSprite->opacity;
            colour = &gBloodHitSpriteColours[hitSprite->colour * 3];
            red = ((colour[0] * brightness) >> 8) & 0xFF;
            green = ((colour[1] * brightness) >> 8) & 0xFF;
            blue = ((colour[2] * brightness) >> 8) & 0xFF;
            white = ((brightness * 255) >> 8) & 0xFF;
            sprSetIA2ColOverride(white, white, white, red, green, blue);
            camDoSpriteDirect(&gfx, &matrix, &vertices, gBloodSprite, hitSprite->position.x, hitSprite->position.y,
                              hitSprite->position.z, 0, 4.0f, hitSprite->frame, 14, 255);
        }
    }
    sprClearIA2ColOverride();
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);
    *dList = gfx;
    *mtx = matrix;
    *vtx = vertices;
}
