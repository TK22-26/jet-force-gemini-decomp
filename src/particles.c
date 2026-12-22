#include "camera.h"
#include "common.h"
#include "math/math.h"
#include "memory.h"
#include "models.h"
#include "pi.h"
#include "textures.h"
#include "track.h"

const char D_800AD5E0_AE1E0[] = "Triangle";
const char D_800AD5EC_AE1EC[] = "Rectangle";
const char D_800AD5F8_AE1F8[] = "Sprite";
const char D_800AD600_AE200[] = "Points";
const char D_800AD608_AE208[] = "Models";
const char D_800AE1C0[] = "\n\nUnknown trigger type in partInitTrigger %d, Max %d.\n\n";
const char D_800AE1F8[] = "\n\nUnknown trigger type in partInitTrigger %d, Max %d.\n\n";
const char D_800AE230[] = "\n\nUnknown particle type in partInitTriggerPos %d, Max %d.\n\n";
const char D_800AE26C[] = "\n\nUnknown trigger type in partInitTriggerPos %d, Max %d.\n\n";
const char D_800AE2A8[] = "particle warning: Object %s has SP emitter, but matrices not generated\n";
const char D_800AE2F0[] = "allocParticle: Illegal particle type %d\n";
const char D_800AE31C[] = "%s particle buffer full\n";
const char D_800AE338[] = "\n\nParticle of type %d has been freed twice, this is Super Safe, Honest!\n";
const char D_800AE384[] = "freeParticle: Unknown particle type %d\n";
const char D_800AE3AC[] = "%s particle buffer is empty\n";

#define PARTICLE_ASSET_TABLE 0x3C
#define PARTICLE_ASSET_MASK 0xC000
#define PARTICLE_ASSET_MODEL 0
#define PARTICLE_ASSET_SPRITE 0x8000
#define PARTICLE_ASSET_TEXTURE 0xC000

#define PARTICLE_FLAG_CYCLE_COLOURS 0x400
#define PARTICLE_FLAG_BRIGHTNESS 0x800
#define PARTICLE_FLAG_BOUNCE 0x10000
#define PARTICLE_FLAG_AT_REST 0x20000
#define PARTICLE_FLAG_NEW 0x80000
#define PARTICLE_FLAG_SKIP_UPDATE 0x200000

#define TRIGGER_POINTSTREAM 0x400
#define TRIGGER_RANDOM_FRAME 0x800
#define TRIGGER_LINE 0x4000
#define TRIGGER_ACTIVE 0x8000

#define PARTICLE_NO_STREAM 0xFF
#define PARTICLE_VTX_BATCH 24

/* How a particle moves, see partUpdateParticleState. */
#define PARTICLE_MOVE_ACCELERATE 2
#define PARTICLE_MOVE_ORBIT 3
#define PARTICLE_MOVE_ATTACHED 4
#define PARTICLE_MOVE_HOMING 5

typedef enum ParticleKind {
    PARTICLE_TRIANGLE,
    PARTICLE_RECTANGLE,
    PARTICLE_SPRITE,
    PARTICLE_MODEL,
    PARTICLE_POINT,
    PARTICLE_LINE,
    PARTICLE_FREE = 0x80
} ParticleKind;

typedef union ParticleColour {
    u32 word;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    };
} ParticleColour;

/* Size: 0x78 bytes */
typedef struct Particle {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ f32 scaleVel;
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ f32 texFrame;
    /* 0x2C */ s16 kind;
    /* 0x2E */ u8 movement;
    /* 0x2F */ u8 bounces;
    /* 0x30 */ Vec3f offset;
    /* 0x3C */ f32 speed;
    /* 0x40 */ f32 gravity;
    /* 0x44 */ ParticleColour *colours;
    /* 0x48 */ struct ParticleObject *parent;
    /* 0x4C */ union {
        TextureHeader *texture;
        TextureSprite *sprite;
        ModelInstance_JFG *model;
    } gfx;
    /* 0x50 */ s32 flags;
    /* 0x54 */ s32 rotationFlags;
    /* 0x58 */ struct ParticleTrigger *childTrigger;
    /* 0x5C */ s16 life;
    /* 0x5E */ Vec3s angularVel;
    /* 0x64 */ s16 opacity;
    /* 0x66 */ s16 opacityVel;
    /* 0x68 */ s16 opacityDelay;
    /* 0x6A */ s16 colourTimer;
    /* 0x6C */ s16 colourDelay;
    /* 0x6E */ u8 numColours;
    /* 0x6F */ u8 brightness;
    /* 0x70 */ u8 colourMode;
    /* 0x71 */ u8 r;
    /* 0x72 */ u8 g;
    /* 0x73 */ u8 b;
    /* 0x74 */ u8 r2;
    /* 0x75 */ u8 g2;
    /* 0x76 */ u8 b2;
    /* 0x77 */ u8 animSpeed;
} Particle;

typedef struct ParticleList {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ s32 numVertices;
    /* 0x08 */ s32 numTriangles;
    /* 0x0C */ Vec2s *shape;
    /* 0x10 */ u8 pad10[0x4];
    /* 0x14 */ Particle *particles;
    /* 0x18 */ s32 count;
    /* 0x1C */ s32 active;
    /* 0x20 */ s32 *freeMask;
    /* 0x24 */ s32 lastMaskWord;
    /* 0x28 */ s32 full;
    /* 0x2C */ Triangle *triangles64;
    /* 0x30 */ Triangle *triangles32;
    /* 0x34 */ Triangle *triangles16;
} ParticleList;

/* The two sprite tint colours used by sprSetIA2ColOverride. */
typedef struct ParticleSprite {
    /* 0x00 */ u8 numFrames;
    /* 0x01 */ u8 pad1[0x5];
    /* 0x06 */ s16 flags;
    /* 0x08 */ u8 r;
    /* 0x09 */ u8 g;
    /* 0x0A */ u8 b;
    /* 0x0B */ u8 r2;
    /* 0x0C */ u8 g2;
    /* 0x0D */ u8 b2;
    /* 0x10 */ TextureHeader **frames;
} ParticleSprite;

typedef struct ParticleModel {
    /* 0x00 */ ObjectModel_JFG *objModel;
    /* 0x04 */ Vertex *vertices;
    /* 0x08 */ u8 pad8[0x2];
    /* 0x0A */ s8 unkA;
    /* 0x0B */ s8 matrixIndex;
    /* 0x0C */ u8 padC[0x4];
    /* 0x10 */ Mtx *matrices[2];
    /* 0x18 */ u8 pad18[0x50];
    /* 0x68 */ Vec3f *spPositions;
} ParticleModel;

/* An attachment point in an object model. */
typedef struct ParticleModelSP {
    /* 0x00 */ u8 pad0[0x2];
    /* 0x02 */ u16 matrixIndex;
} ParticleModelSP;

typedef struct ParticleObjModel {
    /* 0x00 */ u8 pad0[0x30];
    /* 0x30 */ ParticleModelSP *spPoints;
    /* 0x34 */ u8 pad34[0x1A];
    /* 0x4E */ s8 unk4E;
} ParticleObjModel;

/* PartTrigTab entry */
typedef struct ParticleTriggerType {
    /* 0x00 */ s32 flags;
    /* 0x04 */ f32 x;
    /* 0x08 */ f32 y;
    /* 0x0C */ f32 z;
    /* 0x10 */ f32 distance;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ s16 unk20;
    /* 0x22 */ s16 unk22;
    /* 0x24 */ s16 unk24;
    /* 0x26 */ s16 unk26;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ Vec3f velocity;
    /* 0x3C */ f32 launchSpeed;
    /* 0x40 */ s16 interval;
    /* 0x42 */ s16 count;
    /* 0x44 */ Vec3s rotation;
    /* 0x4A */ Vec3s angularVel;
    /* 0x50 */ f32 scale;
    /* 0x54 */ f32 scaleVel;
    /* 0x58 */ f32 speed;
    /* 0x5C */ s32 randomFlags;
    /* 0x60 */ s32 distanceRange;
    /* 0x64 */ s16 unk64;
    /* 0x66 */ s16 unk66;
    /* 0x68 */ s16 unk68;
    /* 0x6A */ s16 unk6A;
    /* 0x6C */ s16 unk6C;
    /* 0x70 */ s32 launchSpeedRange;
    /* 0x74 */ Vec3i velocityRange;
    /* 0x80 */ Vec3s rotationRange;
    /* 0x86 */ Vec3s angularVelRange;
    /* 0x8C */ s32 scaleRange;
    /* 0x90 */ s32 scaleVelRange;
    /* 0x94 */ s32 speedRange;
    /* 0x98 */ u8 rRange;
    /* 0x99 */ u8 gRange;
    /* 0x9A */ u8 bRange;
} ParticleTriggerType;

/* PartTab entry */
typedef struct ParticleType {
    /* 0x00 */ s32 flags;
    /* 0x04 */ u32 kind : 4;
    /* 0x04 */ u32 movement : 4;
    /* 0x05 */ u32 numPoints : 4;
    /* 0x05 */ u32 orientation : 4;
    /* 0x06 */ s16 textureId;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 life;
    /* 0x0C */ s16 lifeRange;
    /* 0x0E */ u8 opacityStart;
    /* 0x0F */ u8 opacityEnd;
    /* 0x10 */ s16 opacityDelay;
    /* 0x12 */ s16 colourDelay;
    /* 0x14 */ f32 scale;
    /* 0x18 */ u8 colourMode;
    /* 0x19 */ u8 r;
    /* 0x1A */ u8 g;
    /* 0x1B */ u8 b;
    /* 0x1C */ u8 r2;
    /* 0x1D */ u8 g2;
    /* 0x1E */ u8 b2;
    /* 0x1F */ u8 numColours;
    /* 0x20 */ ParticleColour *colours;
    /* 0x24 */ u8 pad24[0x2];
    /* 0x26 */ u8 childParticleType;
    /* 0x27 */ u8 childTriggerType;
} ParticleType;

/* Size: 0x24 bytes */
typedef struct ParticleTrigger {
    /* 0x00 */ ParticleTriggerType *type;
    /* 0x04 */ s32 flags;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ s16 particleType;
    /* 0x0C */ s16 timer;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 x;
    /* 0x1C */ s16 y;
    /* 0x1E */ s16 z;
    /* 0x20 */ s16 unk20;
    /* 0x22 */ u8 streamIndex;
    /* 0x23 */ s8 spIndex;
} ParticleTrigger;

/* Size: 0x28 bytes */
typedef struct ParticleChildTrigger {
    /* 0x00 */ ParticleTrigger trigger;
    /* 0x24 */ u8 inUse;
} ParticleChildTrigger;

#define PARTICLE_LINE_SEGMENTS 9
#define PARTICLE_STREAM_POINTS 15

/* Size: 0x1C bytes */
typedef struct ParticleLineSegment {
    /* 0x00 */ Vec3s start;
    /* 0x06 */ Vec3s end;
    /* 0x0C */ s16 opacityDelay;
    union {
        /* 0x0E */ s16 opacity; /* 8.8 fixed point */
        /* 0x0E */ u8 opacityInt;
    };
    /* 0x10 */ s16 colourDelay;
    /* 0x12 */ s16 colourTimer;
    /* 0x14 */ s16 life;
    /* 0x16 */ s16 opacityVel;
    /* 0x18 */ u8 r;
    /* 0x19 */ u8 g;
    /* 0x1A */ u8 b;
} ParticleLineSegment;

/* Size: 0x148 bytes */
typedef struct ParticleLine {
    /* 0x000 */ s32 numSegments;
    /* 0x004 */ ParticleLineSegment *segments[PARTICLE_LINE_SEGMENTS];
    /* 0x028 */ ParticleLineSegment segmentData[PARTICLE_LINE_SEGMENTS];
    /* 0x124 */ u8 state;
    /* 0x128 */ TextureHeader *texture;
    /* 0x12C */ ParticleTriggerType *triggerType;
    /* 0x130 */ ParticleColour *colours;
    /* 0x134 */ s16 numColours;
    /* 0x138 */ s32 typeFlags;
    /* 0x13C */ s32 triggerFlags;
    /* 0x140 */ f32 texFrame;
    /* 0x144 */ s16 unk144;
} ParticleLine;

/* Size: 0xC0 bytes */
typedef struct ParticlePointStream {
    /* 0x00 */ Particle *particles[PARTICLE_STREAM_POINTS];
    /* 0x3C */ s32 numParticles;
    /* 0x40 */ s32 numPoints;
    /* 0x44 */ Vec3f points[8];
    /* 0xA4 */ u8 state;
    /* 0xA8 */ s32 typeFlags;
    /* 0xAC */ s32 triggerFlags;
    /* 0xB0 */ f32 texFrame;
    /* 0xB4 */ s16 unkB4;
    /* 0xB8 */ TextureHeader *texture;
    /* 0xBC */ ParticleTrigger *trigger;
} ParticlePointStream;

/* The parts of an object, its header and its entry that carry particle triggers. */
typedef struct ParticleModelEmitter {
    /* 0x00 */ s16 triggerType;
    /* 0x02 */ s16 particleType;
    /* 0x04 */ s16 textureId;
} ParticleModelEmitter;

typedef struct ParticleObjHeader {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ s16 behaviorId;
    /* 0x1E */ s8 unk1E;
    /* 0x1F */ u8 pad1F[0x3];
    /* 0x22 */ s8 numTriggers;
    /* 0x23 */ u8 pad23[0x8D];
    /* 0xB0 */ ParticleModelEmitter *modelEmitters;
} ParticleObjHeader;

typedef struct ParticleObjExplosionType {
    /* 0x00 */ u8 pad0[0x30];
    /* 0x30 */ u8 numTriggers;
} ParticleObjExplosionType;

typedef struct ParticleObjExplosion {
    /* 0x00 */ u8 pad0[0x20];
    /* 0x20 */ ParticleObjExplosionType *type;
} ParticleObjExplosion;

typedef struct ParticleObject {
    /* 0x00 */ ObjectTransform trans;
    /* 0x18 */ u8 pad18[0x2];
    /* 0x1A */ s16 activeTriggers;
    /* 0x1C */ Vec3f velocity;
    /* 0x28 */ u8 pad28[0x12];
    /* 0x3A */ s8 modelIndex;
    /* 0x3B */ u8 pad3B[0x5];
    /* 0x40 */ ParticleObjHeader *header;
    /* 0x44 */ u8 pad44[0x4];
    /* 0x48 */ s16 behaviorId;
    /* 0x4A */ u8 pad4A[0xA];
    /* 0x54 */ f32 *brightness;
    /* 0x58 */ u8 pad58[0x10];
    /* 0x68 */ ParticleObjExplosion *explosion;
    /* 0x6C */ ParticleModel **models;
    /* 0x70 */ ParticleTrigger *triggers;
    /* 0x74 */ u8 pad74[0xC];
    /* 0x80 */ ParticleTrigger *modelTriggers;
    /* 0x84 */ u32 triggerMask;
    /* 0x88 */ u8 pad88[0x9];
    /* 0x91 */ u8 numModelTriggers;
    /* 0x92 */ u8 pad92[0x10];
    /* 0xA2 */ u8 unkA2;
} ParticleObject;

/* A bouncing particle and where it was before this update. */
typedef struct ParticleBounce {
    /* 0x00 */ Particle *particle;
    /* 0x04 */ Vec3f oldPosition;
} ParticleBounce;

#define PARTICLE_MAX_BOUNCES 5

// trackGetIntersect clears this block through 0x27.
typedef struct TrackIntersect {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f normal;
    /* 0x10 */ f32 unk10[4];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
} TrackIntersect;

#define PARTICLE_BEHAVIOR_EXPLOSION 0x27

extern void **partgraphics;
extern s32 partlistsize;
extern s32 maxlines;
extern s32 maxpointstreams;
extern ParticleLine *lines;
extern ParticlePointStream *pointstreams;
extern Vertex *partvertices[2];
extern ParticleType **PartTab;
extern s32 notrigtypes;
extern ParticleTriggerType **PartTrigTab;
extern ParticleChildTrigger *trigdatbuffers;
extern s32 maxchildtriggerparticles;
extern s32 D_800A5DB4_A69B4;
extern f32 D_800A5DDC_A69DC;
extern Triangle *pointpolys[][2];
extern Triangle D_A5DE8[];
extern Vec2f *D_800A5F78_A6B78[];
extern Vertex *pointvtxinit;
extern ParticleList *partlists[5];
extern f32 D_800A5DB8_A69B8[];
extern s32 D_800A5DD8_A69D8;
extern u8 D_800A5DE0_A69E0;
extern f32 D_801008F4_B1764;
extern f32 D_801008F8_B1768;
extern f32 D_801008FC_B176C;
extern s32 D_80100900_B1770;
extern ParticleBounce D_80100908_B1778[PARTICLE_MAX_BOUNCES];

void partFreeGraphics(void);
void partFreeParticlePools(void);
void partFreeVertexBuffers(void);
void partFreeParticleList(ParticleList **listPtr);
void partInitTriggerPos(ParticleTrigger *trigger, s32 triggerType, s32 particleType, s16 x, s16 y, s16 z);
s32 partClaimPointStream(ParticleType *type, ParticleTriggerType *triggerType, ParticleTrigger *trigger);
s32 partClaimLine(ParticleType *type, ParticleTriggerType *triggerType);
void partDeactivateTrigger(ParticleObject *obj, s32 index);
void partEmitFromTrigger(ParticleObject *obj, ParticleTrigger *trigger);
Particle *partCreateParticle(ParticleObject *obj, ParticleTrigger *trigger, s32 textureId);
Particle *allocParticle(s32 kind, s32 textureId);
void freeParticle(Particle *particle);
s32 partUpdateParticleState(Particle *particle, s32 updateRate);
void partAddLineSegment(ParticleObject *obj, ParticleTrigger *trigger);
void partAddPointStreamParticle(ParticleObject *obj, ParticleTrigger *trigger);
void partMoveAttachedParticle(Particle *particle);
void partMoveOrbitingParticle(Particle *particle);
void partMoveAcceleratingParticle(Particle *particle);
void partMoveBallisticParticle(Particle *particle);
void partMoveParticleForward(Particle *particle);
s32 texAnimateSprite(TextureSprite *sprite, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
s32 texAnimateTexSprite(TextureHeader *texture, s32 *flags, s32 animFlags, f32 *animValue, s32 updateRate);
ModelInstance_JFG *modLoadModel(s32 modelId, s32 flags);
s32 trackGetIntersect(ParticleObject *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);

/* gSPPolygon with the byte count written as a shift. The line drawing code only matches this form. */
#define gSPPolygonShift(dl, ptr, numTris, texEnabled) { \
    Gfx *_g = (Gfx *)(dl); \
    _g->words.w0 = _SHIFTL((((numTris) - 1) << 4) | (texEnabled), 16, 8) | _SHIFTL(G_POL, 24, 8) | \
                   _SHIFTL(((numTris) << 4), 0, 16); \
    _g->words.w1 = (unsigned int)(ptr); \
}

/* gSPVertexJFG with a destination index in bits 9 and up of the length field. */
#define gSPVertexOffset(pkt, v, n, v0) \
    gDma1p(pkt, G_VTX, v, ((((n) << 3) + ((n) << 1)) + 8) | ((v0) << 9), ((n) << 3) | ((u32) (v) & 6))

/* mathRnd over a 16.16 fixed point range. */
#define PARTICLE_RND_FIXED(range) (mathRnd(-(range), (range)) * (1.0f / 65536.0f))

void partFreeLib(void) {
    partFreeParticlePools();
    partFreeVertexBuffers();
    partFreeGraphics();
}

void partFreeGraphics(void) {
    s32 i;
    s16 *assets;

    if (partgraphics != NULL) {
        assets = (s16 *) piRomLoad(PARTICLE_ASSET_TABLE);
        for (i = 0; i < partlistsize; i++) {
            switch (assets[i] & PARTICLE_ASSET_MASK) {
                case PARTICLE_ASSET_SPRITE:
                    texFreeSprite(partgraphics[i]);
                    break;
                case PARTICLE_ASSET_TEXTURE:
                    texFreeTexture(partgraphics[i]);
                    break;
                case PARTICLE_ASSET_MODEL:
                    modFreeModel(partgraphics[i]);
                    break;
            }
        }
        mmFree(assets);
        mmFree(partgraphics);
        partgraphics = NULL;
    }
}

void partFreeParticlePools(void) {
    s32 i;
    ParticleLine *line;
    ParticlePointStream *stream;

    for (i = 0; i < 5; i++) {
        partFreeParticleList(&partlists[i]);
    }
    D_800A5DB4_A69B4 = 0;
    if (lines != NULL) {
        line = lines;
        for (i = 0; i < maxlines; i++, line++) {
            if (line->state != 0 && line->texture != NULL) {
                texFreeTexture(line->texture);
            }
        }
        mmFree(lines);
        lines = NULL;
    }
    if (pointstreams != NULL) {
        stream = pointstreams;
        for (i = 0; i < maxpointstreams; i++, stream++) {
            if (stream->state != 0 && stream->texture != NULL) {
                texFreeTexture(stream->texture);
            }
        }
        mmFree(pointstreams);
        pointstreams = NULL;
    }
    if (pointpolys[0][0] != NULL) {
        mmFree(pointpolys[0][0]);
        pointpolys[0][0] = NULL;
    }
    if (pointvtxinit != NULL) {
        mmFree(pointvtxinit);
        pointvtxinit = NULL;
    }
    if (trigdatbuffers != NULL) {
        mmFree(trigdatbuffers);
        trigdatbuffers = NULL;
        maxchildtriggerparticles = 0;
    }
}

void partFreeVertexBuffers(void) {
    if (partvertices[0] != NULL) {
        mmFree(partvertices[0]);
        partvertices[0] = NULL;
        partvertices[1] = NULL;
    }
}

void partFreeParticleList(ParticleList **listPtr) {
    s32 i;
    ParticleList *list;
    Particle *particle;

    list = *listPtr;
    if (list != NULL) {
        for (i = 0, particle = list->particles; i < list->count; i++, particle++) {
            switch (particle->kind) {
                case PARTICLE_SPRITE:
                    texFreeSprite(particle->gfx.sprite);
                    break;
                case PARTICLE_TRIANGLE:
                case PARTICLE_RECTANGLE:
                    texFreeTexture(particle->gfx.texture);
                    break;
                case PARTICLE_MODEL:
                    modFreeModel(particle->gfx.model);
                    break;
            }
        }
        mmFree(list);
        *listPtr = NULL;
    }
}

void partDrawSpriteParticles(Gfx **dList, Mtx **mtx, Vertex **vtx, ParticleList *list) {
    s32 i;
    s32 r, g, b;
    s32 r2, g2, b2;
    s32 alpha;
    s32 flags;
    Particle *particle;
    ParticleSprite *sprite;

    if (list == NULL) {
        return;
    }
    particle = list->particles;
    for (i = 0; i < list->count; i++, particle++) {
        if (particle->kind == PARTICLE_SPRITE) {
            flags = 2;
            sprite = (ParticleSprite *) particle->gfx.sprite;
            r = particle->r;
            g = particle->g;
            b = particle->b;
            if (particle->colourMode != 0) {
                r2 = particle->r2;
                g2 = particle->g2;
                b2 = particle->b2;
            }
            alpha = (particle->opacity >> 8) & 0xFF;
            if (particle->flags & PARTICLE_FLAG_BRIGHTNESS) {
                r = (r * particle->brightness) >> 8;
                g = (g * particle->brightness) >> 8;
                b = (b * particle->brightness) >> 8;
                if (particle->colourMode != 0) {
                    r2 = (r2 * particle->brightness) >> 8;
                    g2 = (g2 * particle->brightness) >> 8;
                    b2 = (b2 * particle->brightness) >> 8;
                }
            }
            if (sprite->flags & 0x200) {
                if (particle->colourMode == 0) {
                    r2 = (sprite->r2 * r) >> 8;
                    g2 = (sprite->g2 * g) >> 8;
                    b2 = (sprite->b2 * b) >> 8;
                    r = (sprite->r * r) >> 8;
                    g = (sprite->g * g) >> 8;
                    b = (sprite->b * b) >> 8;
                }
                if (particle->colourMode != 2) {
                    sprSetIA2ColOverride(r, g, b, r2, g2, b2);
                } else {
                    sprSetIA2ColOverride(r2, g2, b2, r, g, b);
                }
            } else if ((r << 24) | (g << 16) | (b << 8) | alpha) {
                gDPPipeSync((*dList)++);
                gDPSetPrimColor((*dList)++, 0, 0, r, g, b, alpha);
            }
            if (alpha != 255) {
                flags = 6;
            }
            camDoSprite(dList, mtx, vtx, (ObjectSegment1 *) particle, (Sprite *) sprite, flags, alpha);
            if (sprite->flags & 0x200) {
                sprClearIA2ColOverride();
            }
        }
    }
    gDPPipeSync((*dList)++);
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor((*dList)++, 255, 255, 255, 255);
}

#define gSPDmaOffsets(pkt, mtxOffset, vtxOffset)                                       \
    {                                                                                  \
        Gfx *_g = (Gfx *) (pkt);                                                       \
        _g->words.w0 = _SHIFTL(G_DMAOFFSETS, 24, 8) | _SHIFTL((mtxOffset), 0, 24);     \
        _g->words.w1 = (unsigned int) (vtxOffset);                                     \
    }

void partDrawModelParticles(Gfx **dList, Mtx **mtx, Vertex **vtx, ParticleList *list) {
    s32 i;
    Particle *particle;
    ObjectTransform trans;
    ParticleModel *model;
    s32 r, g, b;

    if (list == NULL) {
        return;
    }
    particle = list->particles;
    gDPPipeSync((*dList)++);
    for (i = 0; i < list->count; i++, particle++) {
        if (particle->kind == PARTICLE_MODEL) {
            model = (ParticleModel *) particle->gfx.model;
            trans.rotation.z_rotation = particle->trans.rotation.z_rotation;
            trans.rotation.x_rotation = particle->trans.rotation.x_rotation;
            trans.rotation.y_rotation = particle->trans.rotation.y_rotation;
            trans.x_position = particle->trans.x_position;
            trans.y_position = particle->trans.y_position;
            trans.z_position = particle->trans.z_position;
            trans.scale = particle->trans.scale;
            camPushModelMtx(dList, mtx, &trans, 1.0f, 0.0f);
            gDPPipeSync((*dList)++);
            if (particle->flags & PARTICLE_FLAG_BRIGHTNESS) {
                r = (particle->r * particle->brightness) >> 8;
                g = (particle->g * particle->brightness) >> 8;
                b = (particle->b * particle->brightness) >> 8;
                gDPSetPrimColor((*dList)++, 0, 0, r, g, b, 255);
            } else {
                gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
            }
            gSPDmaOffsets((*dList)++, OS_K0_TO_PHYSICAL(model->matrices[model->matrixIndex]),
                          OS_K0_TO_PHYSICAL(model->vertices));
            gSPDisplayList((*dList)++, OS_K0_TO_PHYSICAL(model->objModel->unk74));
            gSPDmaOffsets((*dList)++, 0, 0);
        }
    }
    gDPPipeSync((*dList)++);
    gDPSetPrimColor((*dList)++, 0, 0, 255, 255, 255, 255);
    camRestoreModelMtx(dList);
}

void partDrawPolygonParticles(Gfx **dList, Vertex **vtxList, ParticleList *list) {
    s32 numVerts;
    s32 numTris;
    s32 i;
    s32 j;
    s32 first;
    s32 a;
    s32 r, g, b;
    s32 vertsPerParticle;
    s32 trisPerParticle;
    f32 x, y, z;
    f32 cosY, sinY;
    f32 cosA;
    f32 pos[3];
    f32 sinA;
    Vec2s *shape;
    Particle *particle;
    f32 texFrame;
    f32 lastTexFrame;
    Vertex *vtx;
    s32 texOffset;
    s16 alpha;
    s16 lastAlpha;
    Gfx *gfx;
    TextureHeader *texture;
    TextureHeader *lastTexture;
    Vertex *batchVerts;
    Triangle *tris;

    lastAlpha = 255;
    lastTexture = NULL;
    lastTexFrame = 0.0f;
    if (list == NULL) {
        return;
    }
    if (list->active == 0) {
        return;
    }
    gfx = *dList;
    vtx = *vtxList;
    particle = list->particles;
    first = 0;
    while (first < list->count && particle->kind == PARTICLE_FREE) {
        first++;
        particle++;
    }
    trisPerParticle = list->numTriangles;
    vertsPerParticle = list->numVertices;
    texDPTextureX(&gfx, NULL, 0x12, 0);
    tris = list->triangles64;
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);
    i = first;
    if (i < list->count) {
        texture = particle->gfx.texture;
        texFrame = particle->texFrame;
        alpha = (particle->opacity >> 8) & 0xFF;
        batchVerts = vtx;
        numVerts = 0;
        numTris = 0;
        while (i < list->count) {
            if (particle->kind == PARTICLE_FREE || texture != particle->gfx.texture ||
                texFrame != particle->texFrame || numVerts + vertsPerParticle >= PARTICLE_VTX_BATCH ||
                alpha != ((particle->opacity >> 8) & 0xFF)) {
                if (alpha != lastAlpha) {
                    gDPPipeSync(gfx++);
                    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, alpha);
                    lastAlpha = alpha;
                }
                if (texture != lastTexture || texFrame != lastTexFrame) {
                    texOffset = texFrame * 65536.0f;
                    texDPTextureX(&gfx, texture, 0x12, texOffset);
                    lastTexture = texture;
                    lastTexFrame = texFrame;
                }
                if (texture != NULL) {
                    switch (texture->width) {
                        default:
                            tris = list->triangles16;
                            break;
                        case 64:
                            tris = list->triangles64;
                            break;
                        case 32:
                            tris = list->triangles32;
                            break;
                    }
                }
                gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(batchVerts), numVerts, 0);
                gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(tris), numTris, TRIN_ENABLE_TEXTURE);
                numVerts = 0;
                numTris = 0;
                while (i < list->count && particle->kind == PARTICLE_FREE) {
                    i++;
                    particle++;
                }
                if (i < list->count) {
                    texture = particle->gfx.texture;
                    texFrame = particle->texFrame;
                    alpha = (particle->opacity >> 8) & 0xFF;
                    batchVerts = vtx;
                }
            } else {
                shape = list->shape;
                if (particle->flags & PARTICLE_FLAG_BRIGHTNESS) {
                    r = (particle->r * particle->brightness) >> 8;
                    g = (particle->g * particle->brightness) >> 8;
                    b = (particle->b * particle->brightness) >> 8;
                } else {
                    r = particle->r;
                    g = particle->g;
                    b = particle->b;
                }
                a = particle->opacity >> 8;
                numVerts += vertsPerParticle;
                if (particle->rotationFlags & 1) {
                    cosA = Cosf(particle->trans.rotation.z_rotation);
                    sinA = Sinf(particle->trans.rotation.z_rotation);
                    cosY = Cosf(particle->trans.rotation.y_rotation);
                    sinY = Sinf(particle->trans.rotation.y_rotation);
                    for (j = 0; j < vertsPerParticle; j++) {
                        x = shape->x * particle->trans.scale;
                        y = shape->y * particle->trans.scale;
                        z = -x * sinY;
                        x = x * cosY;
                        vtx->x = (x * cosA) - (y * sinA) + particle->trans.x_position;
                        vtx->y = (y * cosA) + (x * sinA) + particle->trans.y_position;
                        vtx->z = particle->trans.z_position + z;
                        vtx->r = r;
                        vtx->g = g;
                        vtx->b = b;
                        vtx->a = a;
                        shape++;
                        vtx++;
                    }
                } else if (particle->rotationFlags & 2) {
                    cosA = Cosf(particle->trans.rotation.x_rotation);
                    sinA = Sinf(particle->trans.rotation.x_rotation);
                    cosY = Cosf(particle->trans.rotation.y_rotation);
                    sinY = Sinf(particle->trans.rotation.y_rotation);
                    for (j = 0; j < vertsPerParticle; j++) {
                        x = shape->x * particle->trans.scale;
                        y = shape->y * particle->trans.scale;
                        z = -x * sinY;
                        x = x * cosY;
                        vtx->x = particle->trans.x_position + x;
                        vtx->y = (y * cosA) - (z * sinA) + particle->trans.y_position;
                        vtx->z = (z * cosA) + (y * sinA) + particle->trans.z_position;
                        vtx->r = r;
                        vtx->g = g;
                        vtx->b = b;
                        vtx->a = a;
                        shape++;
                        vtx++;
                    }
                } else if (particle->rotationFlags & 4) {
                    cosA = Cosf(particle->trans.rotation.y_rotation);
                    sinA = Sinf(particle->trans.rotation.y_rotation);
                    for (j = 0; j < vertsPerParticle; j++) {
                        x = shape->x * particle->trans.scale;
                        vtx->x = (x * cosA) + particle->trans.x_position;
                        vtx->y = (shape->y * particle->trans.scale) + particle->trans.y_position;
                        vtx->z = (-x * sinA) + particle->trans.z_position;
                        vtx->r = r;
                        vtx->g = g;
                        vtx->b = b;
                        vtx->a = a;
                        shape++;
                        vtx++;
                    }
                } else {
                    for (j = 0; j < vertsPerParticle; j++) {
                        pos[0] = shape->x * particle->trans.scale;
                        pos[1] = shape->y * particle->trans.scale;
                        pos[2] = 0.0f;
                        shape++;
                        pointListRPY(1, &particle->trans.rotation, pos, pos);
                        vtx->x = particle->trans.x_position + pos[0];
                        vtx->y = particle->trans.y_position + pos[1];
                        vtx->z = particle->trans.z_position + pos[2];
                        vtx->r = r;
                        vtx->g = g;
                        vtx->b = b;
                        vtx->a = a;
                        vtx++;
                    }
                }
                numTris += trisPerParticle;
                particle++;
                i++;
            }
        }
        if (numTris != 0) {
            if (alpha != lastAlpha) {
                gDPPipeSync(gfx++);
                gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, alpha);
            }
            if (texture != lastTexture || texFrame != lastTexFrame) {
                texOffset = texFrame * 65536.0f;
                texDPTextureX(&gfx, texture, 0x12, texOffset);
            }
            if (texture != NULL) {
                switch (texture->width) {
                    default:
                        tris = list->triangles16;
                        break;
                    case 64:
                        tris = list->triangles64;
                        break;
                    case 32:
                        tris = list->triangles32;
                        break;
                }
            }
            gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(batchVerts), numVerts, 0);
            gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(tris), numTris, TRIN_ENABLE_TEXTURE);
        }
        gDPPipeSync(gfx++);
    }
    *dList = gfx;
    *vtxList = vtx;
}

void partInitTrigger(ParticleTrigger *trigger, s32 triggerType, s32 particleType) {
    ParticleTriggerType *type;

    if (triggerType < notrigtypes) {
        type = PartTrigTab[triggerType];
        partInitTriggerPos(trigger, triggerType, particleType, type->x, type->y, type->z);
    }
}

void partInitTriggerSPPos(ParticleTrigger *trigger, s32 triggerType, s32 particleType, s32 spIndex) {
    if (triggerType < notrigtypes) {
        partInitTriggerPos(trigger, triggerType, particleType, 0, 0, 0);
        trigger->spIndex = spIndex;
    }
}

void partInitTriggerPos(ParticleTrigger *trigger, s32 triggerType, s32 particleType, s16 x, s16 y, s16 z) {
    ParticleTriggerType *type;

    type = PartTrigTab[triggerType];
    trigger->type = type;
    trigger->particleType = particleType;
    trigger->timer = 0;
    trigger->x = x;
    trigger->y = y;
    trigger->z = z;
    trigger->unk20 = 0;
    trigger->spIndex = -1;
    if (type->flags & TRIGGER_LINE) {
        trigger->flags = TRIGGER_LINE;
        trigger->streamIndex = PARTICLE_NO_STREAM;
    } else if (type->flags & TRIGGER_POINTSTREAM) {
        trigger->flags = TRIGGER_POINTSTREAM;
        trigger->streamIndex = PARTICLE_NO_STREAM;
    } else {
        trigger->flags = 0;
        trigger->unkE = type->unk14;
        trigger->unk10 = type->unk16;
        trigger->unk12 = type->unk18;
        trigger->unk14 = type->unk22;
        trigger->unk16 = type->unk24;
        trigger->unk18 = type->unk26;
        trigger->streamIndex = 0;
    }
}

ParticleTrigger *partAllocChildTrigger(s32 triggerType, s32 particleType) {
    s32 i;
    ParticleChildTrigger *child;

    for (i = 0, child = trigdatbuffers; i < maxchildtriggerparticles; i++, child++) {
        if (child->inUse == 0) {
            child->inUse = 1;
            child->trigger.timer = 0;
            partInitTriggerPos(&child->trigger, triggerType, particleType, 0, 0, 0);
            return &child->trigger;
        }
    }
    return NULL;
}

void partActivateTrigger(ParticleObject *obj, s32 index) {
    ParticleTriggerType *triggerType;
    ParticleTrigger *trigger;
    ParticleType *type;

    trigger = &obj->triggers[index];
    type = PartTab[trigger->particleType];
    triggerType = trigger->type;
    trigger->timer = 0;
    if (trigger->flags & TRIGGER_LINE) {
        trigger->streamIndex = partClaimLine(type, triggerType);
    } else {
        if (triggerType->flags & 1) {
            trigger->unk8 = 0;
            trigger->unkE = triggerType->unk14;
            trigger->unk10 = triggerType->unk16;
            trigger->unk12 = triggerType->unk18;
        }
        if (triggerType->flags & 4) {
            trigger->unk9 = 0;
            trigger->unk14 = triggerType->unk22;
            trigger->unk16 = triggerType->unk24;
            trigger->unk18 = triggerType->unk26;
        }
    }
    if (trigger->flags & TRIGGER_POINTSTREAM) {
        trigger->streamIndex = partClaimPointStream(type, triggerType, trigger);
    }
    trigger->flags |= TRIGGER_ACTIVE;
    obj->activeTriggers++;
}

s32 partClaimPointStream(ParticleType *type, ParticleTriggerType *triggerType, ParticleTrigger *trigger) {
    s32 index;
    s32 i;
    s32 j;
    s32 k;
    ParticlePointStream *stream;
    Vec2f *src;
    Vec3f *dest;

    if (pointstreams == NULL) {
        return PARTICLE_NO_STREAM;
    }
    stream = pointstreams;
    index = PARTICLE_NO_STREAM;
    for (i = 0; i < maxpointstreams; i++, stream++) {
        if (stream->trigger == trigger && stream->state == 1) {
            stream->state = 2;
            return i;
        }
    }
    // No stream is using this trigger, so take a free one.
    if (index == PARTICLE_NO_STREAM) {
        stream = pointstreams;
        for (j = 0; j < maxpointstreams; j++) {
            if (stream->state == 0) {
                index = j;
                j = maxpointstreams;
            } else {
                stream++;
            }
        }
    }
    if (index != PARTICLE_NO_STREAM) {
        stream->state = 2;
        stream->numPoints = type->numPoints;
        src = D_800A5F78_A6B78[type->numPoints];
        dest = stream->points;
        for (k = 0; k < stream->numPoints; k++) {
            dest->x = src->x;
            dest->y = src->y;
            dest->z = 0.0f;
            src++;
            dest++;
        }
        stream->typeFlags = type->flags;
        stream->triggerFlags = triggerType->flags;
        if (type->textureId == -1) {
            stream->texture = NULL;
            stream->unkB4 = 0;
            stream->texFrame = 0.0f;
        } else {
            stream->texture = texLoadTexture(type->textureId);
            stream->unkB4 = type->unk8;
            j = stream->texture->numOfTextures >> 8;
            if (triggerType->flags & TRIGGER_RANDOM_FRAME) {
                stream->texFrame = mathRnd(0, j - 1);
            } else if ((stream->typeFlags & 1) == 2) { // Never true, but the original performs this test.
                stream->texFrame = j - 0.01f;
            } else {
                stream->texFrame = 0.0f;
            }
        }
        stream->trigger = trigger;
    }
    return index;
}

s32 partClaimLine(ParticleType *type, ParticleTriggerType *triggerType) {
    s32 index;
    s32 i;
    s32 numFrames;
    ParticleLine *line;

    if (lines == NULL) {
        return PARTICLE_NO_STREAM;
    }
    line = lines;
    index = PARTICLE_NO_STREAM;
    for (i = 0; i < maxlines; i++) {
        if (line->state == 0) {
            line->state = 2;
            line->triggerType = triggerType;
            line->colours = NULL;
            index = i;
            i = maxlines;
        } else {
            line++;
        }
    }
    if (index != PARTICLE_NO_STREAM) {
        line->typeFlags = type->flags;
        line->triggerFlags = triggerType->flags;
        if (type->textureId == -1) {
            line->texture = NULL;
            line->unk144 = 0;
            line->texFrame = 0.0f;
        } else {
            line->texture = texLoadTexture(type->textureId);
            line->unk144 = type->unk8;
            numFrames = line->texture->numOfTextures >> 8;
            if (triggerType->flags & TRIGGER_RANDOM_FRAME) {
                line->texFrame = mathRnd(0, numFrames - 1);
            } else if ((line->typeFlags & 1) == 2) { // Never true, but the original performs this test.
                line->texFrame = numFrames - 0.01f;
            } else {
                line->texFrame = 0.0f;
            }
        }
    }
    return index;
}

void partDeactivateTrigger(ParticleObject *obj, s32 index) {
    ParticleTrigger *trigger;
    ParticleLine *line;
    ParticlePointStream *stream;

    trigger = &obj->triggers[index];
    trigger->flags &= ~TRIGGER_ACTIVE;
    obj->activeTriggers--;
    if (obj->triggers[index].flags & TRIGGER_LINE) {
        line = &lines[trigger->streamIndex];
        trigger->streamIndex = PARTICLE_NO_STREAM;
        line->state = 1;
    } else if (obj->triggers[index].flags & TRIGGER_POINTSTREAM) {
        stream = &pointstreams[trigger->streamIndex];
        trigger->streamIndex = PARTICLE_NO_STREAM;
        stream->state = 1;
    }
}

void partObjFreeTriggers(ParticleObject *obj) {
    s32 i;
    s32 numTriggers;
    ParticleObjExplosionType *explosionType;

    if (obj->header->behaviorId == PARTICLE_BEHAVIOR_EXPLOSION) {
        explosionType = obj->explosion->type;
        numTriggers = explosionType->numTriggers;
    } else {
        numTriggers = obj->header->numTriggers;
    }
    for (i = 0; i < numTriggers; i++) {
        if (obj->triggers[i].flags & TRIGGER_ACTIVE) {
            partDeactivateTrigger(obj, i);
        }
    }
}

void partAdjustScaling(f32 scale) {
    D_800A5DDC_A69DC = scale;
}

void partUpdateTriggers(ParticleObject *obj, s32 updateRate) {
    s32 i;
    s32 numTriggers;
    u32 mask;
    ParticleObjExplosionType *explosionType;

    mask = obj->triggerMask;
    i = 0;
    if (obj->behaviorId == PARTICLE_BEHAVIOR_EXPLOSION) {
        explosionType = obj->explosion->type;
        numTriggers = explosionType->numTriggers;
    } else {
        numTriggers = obj->header->numTriggers;
    }
    for (; i < numTriggers; i++) {
        if (mask & 1) {
            if (!(obj->triggers[i].flags & TRIGGER_ACTIVE)) {
                partActivateTrigger(obj, i);
            }
            if (obj->triggers[i].flags & TRIGGER_LINE) {
                obj->triggers[i].timer += updateRate;
                partEmitFromTrigger(obj, &obj->triggers[i]);
            } else if (obj->triggers[i].flags & TRIGGER_POINTSTREAM) {
                obj->triggers[i].timer += updateRate;
                partEmitFromTrigger(obj, &obj->triggers[i]);
            } else {
                obj->triggers[i].timer += updateRate;
                if (obj->triggers[i].timer >= obj->triggers[i].type->interval) {
                    partEmitFromTrigger(obj, &obj->triggers[i]);
                }
            }
        } else if (obj->triggers[i].flags & TRIGGER_ACTIVE) {
            partDeactivateTrigger(obj, i);
        }
        mask >>= 1;
    }
    D_800A5DDC_A69DC = 0.0f;
}

void partEmitFromTrigger(ParticleObject *obj, ParticleTrigger *trigger) {
    s32 i;
    ParticleTriggerType *type;
    Particle *particle;

    type = trigger->type;
    if (trigger->flags & TRIGGER_LINE) {
        if (trigger->timer >= type->interval) {
            trigger->timer -= type->interval;
            partAddLineSegment(obj, trigger);
        }
    } else if (trigger->flags & TRIGGER_POINTSTREAM) {
        if (trigger->timer >= type->interval) {
            trigger->timer -= type->interval;
            partAddPointStreamParticle(obj, trigger);
        }
    } else {
        while (trigger->timer >= type->interval) {
            trigger->timer -= type->interval;
            for (i = 0; i < type->count; i++) {
                particle = partCreateParticle(obj, trigger, -1);
                if (particle != NULL) {
                    if (trigger->timer != 0) {
                        particle->velocity.x -= D_801008F4_B1764;
                        particle->velocity.y -= D_801008F8_B1768;
                        particle->velocity.z -= D_801008FC_B176C;
                        partUpdateParticleState(particle, trigger->timer);
                        particle->velocity.x += D_801008F4_B1764;
                        particle->velocity.y += D_801008F8_B1768;
                        particle->velocity.z += D_801008FC_B176C;
                    }
                    particle->flags |= PARTICLE_FLAG_NEW;
                }
            }
        }
    }
}

void partInitParticleVelocity(Particle *particle, ParticleObject *obj, ParticleTrigger *trigger,
                         ParticleTriggerType *type) {
    s32 randomFlags;
    Vec3f velocity;
    Vec3s rotation;
    ParticleModel *model;
    ParticleObjModel *objModel;
    f32 length;
    f32 speed;
    f32 scale;

    if (type->flags & 0x70) {
        particle->velocity.x = type->velocity.x;
        particle->velocity.y = type->velocity.y;
        particle->velocity.z = type->velocity.z;
    } else {
        particle->velocity.x = 0;
        particle->velocity.y = 0;
        particle->velocity.z = 0;
    }
    randomFlags = type->randomFlags & 0x700;
    if (randomFlags) {
        if (randomFlags & 0x100) {
            particle->velocity.x += PARTICLE_RND_FIXED(type->velocityRange.x);
        }
        if (randomFlags & 0x200) {
            particle->velocity.y += PARTICLE_RND_FIXED(type->velocityRange.y);
        }
        if (randomFlags & 0x400) {
            particle->velocity.z += PARTICLE_RND_FIXED(type->velocityRange.z);
        }
    }
    switch (type->flags & 0x70) {
        case 0x10:
            particle->velocity.x += obj->velocity.x;
            particle->velocity.y += obj->velocity.y;
            particle->velocity.z += obj->velocity.z;
            break;
        case 0x40:
            particle->velocity.x *= obj->velocity.x;
            particle->velocity.y *= obj->velocity.y;
            particle->velocity.z *= obj->velocity.z;
            break;
    }
    D_801008F4_B1764 = particle->velocity.x;
    D_801008F8_B1768 = particle->velocity.y;
    D_801008FC_B176C = particle->velocity.z;
    if (type->flags & 4) {
        randomFlags = type->randomFlags;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = -type->launchSpeed;
        if (randomFlags & 0x10) {
            velocity.z += PARTICLE_RND_FIXED(type->launchSpeedRange);
        }
        speed = -velocity.z;
        if (randomFlags & 0x60) {
            rotation.x = trigger->unk14;
            if (randomFlags & 0x20) {
                rotation.x += mathRnd(-type->unk6A, type->unk6A);
            }
            rotation.y = trigger->unk16;
            if (randomFlags & 0x40) {
                rotation.y += mathRnd(-type->unk6C, type->unk6C);
            }
        } else {
            rotation.x = trigger->unk14;
            rotation.y = trigger->unk16;
        }
        mathOneFloatPY(&rotation, &velocity);
        if (obj->header->unk1E) {
            model = obj->models[obj->modelIndex];
        } else {
            model = NULL;
        }
        if (trigger->spIndex != -1 && model != NULL && ((ParticleObjModel *) model->objModel)->unk4E) {
            objModel = (ParticleObjModel *) model->objModel;
            if (model->unkA) {
                velocity.x = 0.0f;
                velocity.y = 0.0f;
                velocity.z = 0.0f;
            } else {
                mathMtxFastXFMF((Matrix *) &model->matrices[model->matrixIndex]
                                                           [objModel->spPoints[trigger->spIndex].matrixIndex & 0xFFFF],
                                velocity.f, velocity.f);
                length = sqrtf((velocity.f[0] * velocity.f[0]) + (velocity.f[1] * velocity.f[1]) +
                               (velocity.f[2] * velocity.f[2]));
                if (length == 0.0f) {
                    scale = speed;
                } else {
                    scale = speed / length;
                }
                velocity.x *= scale;
                velocity.y *= scale;
                velocity.z *= scale;
            }
        } else if (particle->parent != NULL) {
            pointListRPY(1, &particle->parent->trans.rotation, velocity.f, velocity.f);
        }
        particle->velocity.x += velocity.x;
        particle->velocity.y += velocity.y;
        particle->velocity.z += velocity.z;
    }
}

void partInitParticlePosition(Particle *particle, ParticleObject *obj, ParticleTrigger *trigger,
                         ParticleTriggerType *type) {
    s32 randomFlags;
    Vec3f offset;
    Vec3s rotation;
    ParticleModel *model;

    if (trigger->spIndex == -1) {
        particle->offset.x = trigger->x;
        particle->offset.y = trigger->y;
        particle->offset.z = trigger->z;
    } else {
        if (obj->header->unk1E == 0) {
            model = obj->models[obj->modelIndex];
        } else {
            model = NULL;
        }
        if (model != NULL && model->spPositions != NULL) {
            particle->offset.x = model->spPositions[trigger->spIndex].x;
            particle->offset.y = model->spPositions[trigger->spIndex].y;
            particle->offset.z = model->spPositions[trigger->spIndex].z;
            if (model->objModel->unk4E == 0) {
                particle->offset.x *= obj->trans.scale;
                particle->offset.y *= obj->trans.scale;
                particle->offset.z *= obj->trans.scale;
                pointListRPY(1, &obj->trans.rotation, particle->offset.f, particle->offset.f);
            } else {
                particle->offset.x -= obj->trans.x_position;
                particle->offset.y -= obj->trans.y_position;
                particle->offset.z -= obj->trans.z_position;
            }
        } else {
            particle->offset.x = 0.0f;
            particle->offset.y = 0.0f;
            particle->offset.z = 0.0f;
        }
    }
    particle->speed = type->speed;
    if (type->randomFlags & 0x80000) {
        particle->speed += PARTICLE_RND_FIXED(type->speedRange);
    }
    if (type->flags & 1) {
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = -type->distance;
        randomFlags = type->randomFlags;
        if (randomFlags & 1) {
            offset.z += PARTICLE_RND_FIXED(type->distanceRange);
        }
        if (randomFlags & 6) {
            rotation.x = trigger->unkE;
            if (randomFlags & 2) {
                rotation.x += mathRnd(-type->unk64, type->unk64);
            }
            rotation.y = trigger->unk10;
            if (randomFlags & 4) {
                rotation.y += mathRnd(-type->unk66, type->unk66);
            }
            mathOneFloatPY(&rotation, &offset);
        } else {
            pointListRPY(1, (Vec3s *) &trigger->unkE, offset.f, offset.f);
        }
        particle->offset.x += offset.x;
        particle->offset.y += offset.y;
        particle->offset.z += offset.z;
    }
    if (particle->movement != PARTICLE_MOVE_ATTACHED && trigger->spIndex == -1) {
        pointListRPY(1, &obj->trans.rotation, particle->offset.f, particle->offset.f);
    }
    particle->trans.x_position = particle->offset.x;
    particle->trans.y_position = particle->offset.y;
    particle->trans.z_position = particle->offset.z;
    if (particle->movement == PARTICLE_MOVE_ATTACHED) {
        pointListRPY(1, &obj->trans.rotation, particle->trans.position.f, particle->trans.position.f);
    }
    particle->trans.x_position += obj->trans.x_position;
    particle->trans.y_position += obj->trans.y_position;
    particle->trans.z_position += obj->trans.z_position;
}

void partModelObjEmitModelPart(ParticleObject *obj, f32 x, f32 y, f32 z, s32 index) {
    ParticleTrigger *trigger;
    ParticleTriggerType *type;
    Particle *particle;

    if (index < obj->numModelTriggers) {
        trigger = &obj->modelTriggers[index];
        type = PartTrigTab[obj->header->modelEmitters[index].triggerType];
        trigger->type = type;
        trigger->particleType = obj->header->modelEmitters[index].particleType;
        trigger->flags = 0;
        trigger->timer = 0;
        trigger->x = 0;
        trigger->y = 0;
        trigger->z = 0;
        trigger->unk20 = 0;
        trigger->unkE = type->unk14;
        trigger->unk10 = type->unk16;
        trigger->unk12 = type->unk18;
        trigger->unk14 = type->unk22;
        trigger->unk16 = type->unk24;
        trigger->unk18 = type->unk26;
        trigger->spIndex = -1;
        particle = partCreateParticle(obj, trigger, obj->header->modelEmitters[index].textureId);
        if (particle != NULL && (x != 0.0f || y != 0.0f || z != 0.0f)) {
            particle->velocity.x = x;
            particle->velocity.y = y;
            particle->velocity.z = z;
        }
    }
}

Particle *partCreateParticle(ParticleObject *obj, ParticleTrigger *trigger, s32 textureId) {
    s32 randomFlags;
    ParticleType *type;
    s32 kind;
    s32 pad;
    f32 value;
    Particle *particle;
    ParticleTriggerType *triggerType;
    TextureHeader *texture;

    type = PartTab[trigger->particleType];
    kind = type->kind;
    if (kind == PARTICLE_LINE) {
        return NULL;
    }
    if (textureId == -1) {
        textureId = type->textureId;
    }
    triggerType = trigger->type;
    particle = allocParticle(kind, textureId);
    if (particle == NULL) {
        return particle;
    }
    particle->movement = type->movement;
    particle->flags = type->flags;
    particle->bounces = 0;
    particle->parent = obj;
    particle->colours = type->colours;
    particle->numColours = type->numColours;
    if ((particle->flags & PARTICLE_FLAG_BRIGHTNESS) && obj->brightness != NULL) {
        particle->brightness = (s32) (*obj->brightness * 255.0f);
    } else {
        particle->brightness = 255;
    }
    value = triggerType->scale;
    if (triggerType->randomFlags & 0x20000) {
        value += PARTICLE_RND_FIXED(triggerType->scaleRange);
    }
    particle->trans.scale = type->scale * value;
    value = triggerType->scaleVel;
    if (triggerType->randomFlags & 0x40000) {
        value += PARTICLE_RND_FIXED(triggerType->scaleVelRange);
    }
    if (triggerType->flags & 0x1000) {
        particle->scaleVel = sqrtf((obj->velocity.x * obj->velocity.x) + (obj->velocity.y * obj->velocity.y) +
                                   (obj->velocity.z * obj->velocity.z)) * value * 0.1f;
    } else {
        particle->scaleVel = type->scale * value;
    }
    if (D_800A5DDC_A69DC != 0.0f) {
        particle->trans.scale *= D_800A5DDC_A69DC;
        particle->scaleVel *= D_800A5DDC_A69DC;
    }
    particle->life = type->life + mathRnd(-type->lifeRange, type->lifeRange);
    particle->colourMode = type->colourMode;
    if (particle->flags & PARTICLE_FLAG_CYCLE_COLOURS) {
        particle->r = (particle->colours->word & 0xFF000000) >> 24;
        particle->g = (particle->colours->word & 0xFF0000) >> 16;
        particle->b = (particle->colours->word & 0xFF00) >> 8;
    } else {
        particle->r = type->r;
        particle->g = type->g;
        particle->b = type->b;
    }
    particle->r2 = type->r2;
    particle->g2 = type->g2;
    particle->b2 = type->b2;
    randomFlags = triggerType->randomFlags & 0xF00000;
    if (randomFlags) {
        if (randomFlags & 0x100000) {
            particle->r += mathRnd(-triggerType->rRange, triggerType->rRange);
        }
        if (randomFlags & 0x200000) {
            particle->g += mathRnd(-triggerType->gRange, triggerType->gRange);
        }
        if (randomFlags & 0x400000) {
            particle->b += mathRnd(-triggerType->bRange, triggerType->bRange);
        }
    }
    particle->opacityDelay = type->opacityDelay;
    particle->colourDelay = type->colourDelay;
    particle->colourTimer = 0;
    particle->opacity = type->opacityStart << 8;
    if (particle->life > particle->opacityDelay) {
        particle->opacityVel = ((type->opacityEnd - type->opacityStart) << 8) /
                               (particle->life - particle->opacityDelay);
    } else {
        particle->opacityVel = 0;
    }
    particle->animSpeed = type->unk8;
    if (particle->kind == PARTICLE_SPRITE) {
        particle->gfx.sprite = texLoadSprite(textureId, 0);
        if (particle->gfx.sprite != NULL) {
            if (((ParticleSprite *) particle->gfx.sprite)->frames[0]->flags & 4) {
                if (particle->flags & 0x1000) {
                    particle->trans.flags |= 8;
                } else {
                    particle->trans.flags |= 4;
                }
            }
            if (triggerType->flags & TRIGGER_RANDOM_FRAME) {
                particle->texFrame = mathRnd(0, ((ParticleSprite *) particle->gfx.sprite)->numFrames - 1);
            } else if ((particle->flags & 1) == 2) { // Never true, but the original performs this test.
                particle->texFrame = ((ParticleSprite *) particle->gfx.sprite)->numFrames - 0.01f;
            } else {
                particle->texFrame = 0.0f;
            }
        }
    } else if (particle->kind == PARTICLE_RECTANGLE || particle->kind == PARTICLE_TRIANGLE) {
        if (textureId < 0) {
            particle->gfx.texture = NULL;
        } else {
            texture = texLoadTexture(textureId);
            if (texture->flags & 4) {
                if (particle->flags & 0x1000) {
                    particle->trans.flags |= 8;
                } else {
                    particle->trans.flags |= 4;
                }
            }
            particle->gfx.texture = texture;
            particle->texFrame = 0.0f;
        }
    } else if (particle->kind == PARTICLE_MODEL) {
        particle->gfx.model = modLoadModel(textureId, 0);
    }
    partInitParticlePosition(particle, obj, trigger, triggerType);
    if (triggerType->flags & 0x80) {
        particle->trans.rotation.x = triggerType->rotation.x;
        particle->trans.rotation.y = triggerType->rotation.y;
        particle->trans.rotation.z = triggerType->rotation.z;
    } else {
        particle->trans.rotation.x = obj->trans.rotation.x + triggerType->rotation.x;
        particle->trans.rotation.y = obj->trans.rotation.y + triggerType->rotation.y;
        particle->trans.rotation.z = obj->trans.rotation.z + triggerType->rotation.z;
    }
    randomFlags = triggerType->randomFlags & 0x3800;
    if (randomFlags) {
        if (randomFlags & 0x800) {
            particle->trans.rotation.x += mathRnd(-triggerType->rotationRange.x, triggerType->rotationRange.x);
        }
        if (randomFlags & 0x1000) {
            particle->trans.rotation.y += mathRnd(-triggerType->rotationRange.y, triggerType->rotationRange.y);
        }
        if (randomFlags & 0x2000) {
            particle->trans.rotation.z += mathRnd(-triggerType->rotationRange.z, triggerType->rotationRange.z);
        }
    }
    particle->angularVel.x = triggerType->angularVel.x;
    particle->angularVel.y = triggerType->angularVel.y;
    particle->angularVel.z = triggerType->angularVel.z;
    randomFlags = triggerType->randomFlags & 0x1C000;
    if (randomFlags) {
        if (randomFlags & 0x4000) {
            particle->angularVel.x += mathRnd(-triggerType->angularVelRange.x, triggerType->angularVelRange.x);
        }
        if (randomFlags & 0x8000) {
            particle->angularVel.y += mathRnd(-triggerType->angularVelRange.y, triggerType->angularVelRange.y);
        }
        if (randomFlags & 0x10000) {
            particle->angularVel.z += mathRnd(-triggerType->angularVelRange.z, triggerType->angularVelRange.z);
        }
    }
    partInitParticleVelocity(particle, obj, trigger, triggerType);
    particle->gravity = D_800A5DB8_A69B8[(particle->flags >> 4) & 7];
    if (particle->flags & 0x80) {
        particle->gravity = -particle->gravity;
    }
    if (particle->movement == PARTICLE_MOVE_HOMING) {
        particle->speed = sqrtf((particle->velocity.x * particle->velocity.x) +
                                (particle->velocity.y * particle->velocity.y) +
                                (particle->velocity.z * particle->velocity.z));
    }
    if (type->flags & 0x40000) {
        particle->childTrigger = partAllocChildTrigger(type->childTriggerType, type->childParticleType);
    } else {
        particle->childTrigger = NULL;
    }
    if (triggerType->flags & 2) {
        trigger->unk8++;
        if (trigger->unk8 >= triggerType->unk1A) {
            trigger->unkE += triggerType->unk1C;
            trigger->unk10 += triggerType->unk1E;
            // The original adds the starting angle here, not the step at 0x20.
            trigger->unk12 += triggerType->unk18;
            trigger->unk8 -= triggerType->unk1A;
        }
    }
    if (triggerType->flags & 8) {
        trigger->unk9++;
        if (trigger->unk9 >= triggerType->unk28) {
            trigger->unk14 += triggerType->unk2A;
            trigger->unk16 += triggerType->unk2C;
            trigger->unk18 += triggerType->unk2E;
            trigger->unk9 -= triggerType->unk28;
        }
    }
    if (particle->gfx.texture == NULL && particle->kind != PARTICLE_POINT) {
        freeParticle(particle);
        return NULL;
    }
    particle->rotationFlags = 8;
    if (triggerType->flags & 0x10000) {
        particle->flags |= PARTICLE_FLAG_SKIP_UPDATE;
    }
    if (particle->movement == PARTICLE_MOVE_ORBIT) {
        obj->unkA2 = 1;
    }
    return particle;
}

Particle *allocParticle(s32 kind, s32 textureId) {
    s32 word;
    s32 bit;
    Particle *particle;
    ParticleList *list;

    particle = NULL;
    word = 0;
    if (kind >= 5) {
        return NULL;
    }
    list = partlists[kind];
    if (list != NULL) {
        if (list->active >= list->count) {
            if (!list->full) {
                list->full = TRUE;
            }
        } else {
            if (textureId == -1) {
                while (list->freeMask[word] == 0 && word <= list->lastMaskWord) {
                    word++;
                }
                if (word > list->lastMaskWord) {
                    return NULL;
                }
                bit = 0;
                while (!(list->freeMask[word] & (1 << bit))) {
                    bit++;
                }
                list->freeMask[word] &= ~(1 << bit);
                word = (word << 5) + bit;
            } else {
                word = list->lastMaskWord;
                while (word > 0 && list->freeMask[word] == 0) {
                    word--;
                }
                if (list->freeMask[word] == 0) {
                    return NULL;
                }
                bit = 31;
                while (!(list->freeMask[word] & (1 << bit))) {
                    bit--;
                }
                list->freeMask[word] &= ~(1 << bit);
                word = (word << 5) + bit;
            }
            if (word >= list->count) {
                return NULL;
            }
            particle = &list->particles[word];
            particle->kind = kind;
            list->active++;
        }
    }
    return particle;
}

void freeParticle(Particle *particle) {
    s32 index;
    ParticleList *list;

    switch (particle->kind) {
        case PARTICLE_SPRITE:
            if (particle->gfx.sprite != NULL) {
                texFreeSprite(particle->gfx.sprite);
                particle->gfx.sprite = NULL;
            }
            break;
        case PARTICLE_MODEL:
            if (particle->gfx.model != NULL) {
                modFreeModel(particle->gfx.model);
                particle->gfx.model = NULL;
            }
            break;
        case PARTICLE_TRIANGLE:
        case PARTICLE_RECTANGLE:
        case PARTICLE_POINT:
            break;
        case PARTICLE_FREE: // Already freed, see D_800AE338.
            return;
        default: // Unknown type, see D_800AE384.
            return;
    }
    if (particle->childTrigger != NULL) {
        ((ParticleChildTrigger *) particle->childTrigger)->inUse = FALSE;
    }
    list = partlists[particle->kind];
    if (list->active > 0) {
        if (particle->gfx.texture != NULL) {
            texFreeTexture(particle->gfx.texture);
        }
        list->active--;
        index = particle - list->particles;
        particle->kind = PARTICLE_FREE;
        list->freeMask[index >> 5] |= 1 << (index & 31);
    }
}

s32 partUpdateParticleState(Particle *particle, s32 updateRate) {
    Vec3f oldPosition;
    s32 i;
    s32 replace;

    if (particle->flags & PARTICLE_FLAG_SKIP_UPDATE) {
        particle->flags &= ~PARTICLE_FLAG_SKIP_UPDATE;
        return FALSE;
    }
    D_80100900_B1770 = updateRate;
    if (particle->flags & PARTICLE_FLAG_NEW) {
        particle->flags ^= PARTICLE_FLAG_NEW;
        if (particle->movement == PARTICLE_MOVE_ORBIT) {
            D_80100900_B1770 = 0;
            partMoveOrbitingParticle(particle);
            D_80100900_B1770 = updateRate;
        }
    } else if (particle->kind != PARTICLE_LINE) {
        particle->life -= D_80100900_B1770;
        if (particle->life <= 0) {
            freeParticle(particle);
            return TRUE;
        }
        if (particle->kind == PARTICLE_SPRITE && (particle->flags & 1)) {
            texAnimateSprite(particle->gfx.sprite, &particle->flags, particle->animSpeed, &particle->texFrame,
                             D_80100900_B1770);
        } else if ((particle->kind == PARTICLE_RECTANGLE || particle->kind == PARTICLE_TRIANGLE) &&
                   particle->gfx.texture != NULL) {
            texAnimateTexSprite(particle->gfx.texture, &particle->flags, particle->animSpeed, &particle->texFrame,
                                D_80100900_B1770);
        }
        if (!(particle->flags & PARTICLE_FLAG_AT_REST)) {
            if (particle->flags & PARTICLE_FLAG_BOUNCE) {
                oldPosition.x = particle->trans.x_position;
                oldPosition.y = particle->trans.y_position;
                oldPosition.z = particle->trans.z_position;
            }
            if (particle->movement == PARTICLE_MOVE_ACCELERATE) {
                partMoveAcceleratingParticle(particle);
            } else if (particle->movement == PARTICLE_MOVE_ORBIT) {
                partMoveOrbitingParticle(particle);
            } else if (particle->movement == PARTICLE_MOVE_ATTACHED) {
                partMoveAttachedParticle(particle);
            } else if (particle->movement == PARTICLE_MOVE_HOMING) {
                partMoveParticleForward(particle);
            } else {
                partMoveBallisticParticle(particle);
            }
            if (particle->flags & PARTICLE_FLAG_BOUNCE) {
                replace = FALSE;
                if (D_80100908_B1778[D_800A5DE0_A69E0].particle != NULL) {
                    if (particle->bounces < D_80100908_B1778[D_800A5DE0_A69E0].particle->bounces ||
                        D_80100908_B1778[D_800A5DE0_A69E0].particle->life < particle->life) {
                        replace = TRUE;
                    }
                } else {
                    replace = TRUE;
                }
                if (replace) {
                    D_80100908_B1778[D_800A5DE0_A69E0].particle = particle;
                    D_80100908_B1778[D_800A5DE0_A69E0].oldPosition.x = oldPosition.x;
                    D_80100908_B1778[D_800A5DE0_A69E0].oldPosition.y = oldPosition.y;
                    D_80100908_B1778[D_800A5DE0_A69E0].oldPosition.z = oldPosition.z;
                    D_800A5DE0_A69E0 = 0;
                    for (i = 1; i < PARTICLE_MAX_BOUNCES; i++) {
                        if (D_80100908_B1778[i].particle != NULL) {
                            if (D_80100908_B1778[D_800A5DE0_A69E0].particle->bounces <
                                D_80100908_B1778[i].particle->bounces) {
                                D_800A5DE0_A69E0 = i;
                            }
                        } else {
                            D_800A5DE0_A69E0 = i;
                            i = PARTICLE_MAX_BOUNCES;
                        }
                    }
                }
            }
        }
        if (particle->flags & PARTICLE_FLAG_CYCLE_COLOURS) {
            if (particle->colourDelay == 0) {
                particle->colourTimer += D_80100900_B1770;
                while (particle->colourTimer >= particle->numColours) {
                    particle->colourTimer -= particle->numColours;
                }
                particle->r = particle->colours[particle->colourTimer].r;
                particle->g = particle->colours[particle->colourTimer].g;
                particle->b = particle->colours[particle->colourTimer].b;
            } else {
                particle->colourDelay -= D_80100900_B1770;
                if (particle->colourDelay < 0) {
                    particle->colourTimer -= particle->colourDelay;
                }
            }
        }
        if (particle->opacityDelay == 0) {
            particle->opacity += D_80100900_B1770 * particle->opacityVel;
        } else {
            particle->opacityDelay -= D_80100900_B1770;
            if (particle->opacityDelay < 0) {
                particle->opacity -= particle->opacityDelay * particle->opacityVel;
                particle->opacityDelay = 0;
            }
        }
        if (particle->childTrigger != NULL) {
            particle->childTrigger->timer += updateRate;
            partEmitFromTrigger((ParticleObject *) particle, particle->childTrigger);
        }
    }
    return FALSE;
}

void partAddLineSegment(ParticleObject *obj, ParticleTrigger *trigger) {
    ParticleType *type;
    ParticleLine *line;
    ParticleLineSegment *segment;
    f32 temp;
    f32 scale;
    ParticleTriggerType *triggerType;
    Vec3f position;
    Vec3f direction;
    s32 orientation;

    type = PartTab[trigger->particleType];
    if (type->kind != PARTICLE_LINE) {
        return;
    }
    if (trigger->streamIndex == PARTICLE_NO_STREAM) {
        return;
    }
    line = &lines[trigger->streamIndex];
    if (line->numSegments == PARTICLE_LINE_SEGMENTS) {
        return;
    }
    triggerType = trigger->type;
    scale = type->scale * triggerType->scale;
    segment = line->segments[line->numSegments];
    line->numSegments++;
    segment->life = type->life;
    if (type->flags & PARTICLE_FLAG_CYCLE_COLOURS) {
        if (line->colours == NULL) {
            line->numColours = type->numColours;
            line->colours = type->colours;
        }
        segment->r = (line->colours->word & 0xFF000000) >> 24;
        segment->g = (line->colours->word & 0xFF0000) >> 16;
        segment->b = (line->colours->word & 0xFF00) >> 8;
    } else {
        segment->r = type->r;
        segment->g = type->g;
        segment->b = type->b;
    }
    segment->opacityDelay = type->opacityDelay;
    segment->colourDelay = type->colourDelay;
    segment->colourTimer = 0;
    segment->opacity = type->opacityStart << 8;
    if (segment->life > segment->opacityDelay) {
        segment->opacityVel = ((type->opacityEnd - type->opacityStart) << 8) /
                              (segment->life - segment->opacityDelay);
    } else {
        segment->opacityVel = 0;
    }
    position.x = trigger->x;
    position.y = trigger->y;
    position.z = trigger->z;
    pointListRPY(1, &obj->trans.rotation, position.f, position.f);
    position.x += obj->trans.x_position;
    position.y += obj->trans.y_position;
    position.z += obj->trans.z_position;
    if (trigger->type->flags & 0x1000) {
        temp = sqrtf((obj->velocity.x * obj->velocity.x) + (obj->velocity.y * obj->velocity.y) +
                     (obj->velocity.z * obj->velocity.z));
        scale = scale * temp * 0.1f;
    }
    orientation = type->orientation;
    if (!(type->flags & 0x4000)) {
        direction.x = 0.0f;
        direction.y = 0.0f;
        direction.z = 0.0f;
        switch (orientation) {
            default:
                direction.x = scale;
                break;
            case 2:
                direction.z = scale;
                break;
            case 1:
                direction.y = scale;
                break;
        }
        pointListRPY(1, &obj->trans.rotation, direction.f, direction.f);
    } else {
        direction.x = obj->velocity.x;
        direction.y = obj->velocity.y;
        direction.z = obj->velocity.z;
        temp = (direction.f[0] * direction.f[0]) + (direction.f[1] * direction.f[1]) +
               (direction.f[2] * direction.f[2]);
        if (temp < 0.01f) {
            temp = 1.0f;
        } else {
            temp = scale / sqrtf(temp);
        }
        direction.x *= temp;
        direction.y *= temp;
        direction.z *= temp;
        switch (orientation) {
            case 0:
                temp = direction.x;
                direction.x = -direction.z;
                direction.z = temp;
                break;
            case 1:
                temp = direction.y;
                direction.y = -direction.z;
                direction.z = temp;
                break;
        }
    }
    segment->start.x = direction.x + position.x;
    segment->start.y = direction.y + position.y;
    segment->start.z = direction.z + position.z;
    segment->end.x = position.x - direction.x;
    segment->end.y = position.y - direction.y;
    segment->end.z = position.z - direction.z;
}

void partUpdateLine(ParticleLine *line, s32 updateRate) {
    s32 i;
    s32 j;
    ParticleLineSegment *segment;
    ParticleLineSegment *expired[PARTICLE_LINE_SEGMENTS];

    i = 0;
    while (i < line->numSegments && line->segments[i]->life < updateRate) {
        i++;
    }
    if (i > 0) {
        line->numSegments -= i;
        for (j = 0; j < i; j++) {
            expired[j] = line->segments[j];
        }
        for (j = 0; i < PARTICLE_LINE_SEGMENTS; j++, i++) {
            line->segments[j] = line->segments[i];
        }
        for (i = 0; j < PARTICLE_LINE_SEGMENTS; j++, i++) {
            line->segments[j] = expired[i];
        }
    }
    if (line->state == 1 && line->numSegments == 0) {
        line->state = 0;
        if (line->texture != NULL) {
            texFreeTexture(line->texture);
        }
    } else {
        for (i = 0; i < line->numSegments; i++) {
            segment = line->segments[i];
            segment->life -= updateRate;
            if (line->colours != NULL) {
                if (segment->colourDelay == 0) {
                    segment->colourTimer += updateRate;
                    if (segment->colourTimer >= line->numColours) {
                        segment->colourTimer -= line->numColours;
                    }
                    segment->r = (line->colours[segment->colourTimer].word & 0xFF000000) >> 24;
                    segment->g = (line->colours[segment->colourTimer].word & 0xFF0000) >> 16;
                    segment->b = (line->colours[segment->colourTimer].word & 0xFF00) >> 8;
                } else {
                    segment->colourDelay -= updateRate;
                    if (segment->colourDelay < 0) {
                        segment->colourTimer -= segment->colourDelay;
                    }
                }
            }
            if (segment->opacityDelay == 0) {
                segment->opacity += updateRate * segment->opacityVel;
            } else {
                segment->opacityDelay -= updateRate;
                if (segment->opacityDelay < 0) {
                    segment->opacity -= segment->opacityDelay * segment->opacityVel;
                    segment->opacityDelay = 0;
                }
            }
        }
        if (line->state != 0) {
            if (line->triggerFlags & TRIGGER_RANDOM_FRAME) {
                line->texFrame = mathRnd(0, (line->texture->numOfTextures >> 8) - 1);
            } else {
                texAnimateTexSprite(line->texture, &line->typeFlags, line->unk144, &line->texFrame, updateRate);
            }
        }
    }
}

void partUpdatePointStream(ParticlePointStream *stream, s32 updateRate) {
    s32 i;
    s32 j;
    s32 found;
    s32 expired;
    TextureHeader *texture;

    expired = FALSE;
    for (i = 0; i < stream->numParticles; i++) {
        if (partUpdateParticleState(stream->particles[i], updateRate)) {
            stream->particles[i] = NULL;
            expired = TRUE;
        }
    }
    if (expired) {
        stream->numParticles = 0;
        for (i = 0; i < PARTICLE_STREAM_POINTS; i++) {
            found = FALSE;
            for (j = i; j < PARTICLE_STREAM_POINTS; j++) {
                if (stream->particles[j] != NULL) {
                    found = TRUE;
                    if (i != j) {
                        stream->particles[i] = stream->particles[j];
                        stream->particles[j] = NULL;
                    }
                    stream->numParticles++;
                    j = PARTICLE_STREAM_POINTS;
                }
            }
            if (!found) {
                stream->particles[i] = NULL;
            }
        }
    }
    if (stream->state == 1 && stream->numParticles == 0) {
        texture = stream->texture;
        stream->state = 0;
        if (texture != NULL) {
            texFreeTexture(texture);
            stream->texture = NULL;
        }
    }
    if (stream->state != 0) {
        texture = stream->texture;
        if (stream->triggerFlags & TRIGGER_RANDOM_FRAME) {
            stream->texFrame = mathRnd(0, (texture->numOfTextures >> 8) - 1);
        } else {
            texAnimateTexSprite(texture, &stream->typeFlags, stream->unkB4, &stream->texFrame, updateRate);
        }
    }
}

void partDrawPointStream(Gfx **dList, Vertex **vtxList, ParticlePointStream *stream) {
    Gfx *gfx;
    Vertex *vtx;
    Vertex *batchVerts;
    Vec3f rotated[8];
    f32 points[8 * 3];
    Vec3f *point;
    s32 i;
    s32 j;
    s32 side;
    s32 numTris;
    s32 first;
    s32 numPoints;
    Triangle *tris[2];
    Particle *particle;
    u8 r, g, b, a;

    if (stream->numParticles >= 2) {
        gfx = *dList;
        numPoints = stream->numPoints;
        vtx = *vtxList;
        tris[0] = pointpolys[numPoints - 2][0];
        tris[1] = pointpolys[numPoints - 2][1];
        if (stream->numPoints == 2) {
            numTris = 2;
        } else {
            numTris = stream->numPoints * 2;
        }
        side = 0;
        first = 0;
        texDPTextureX(&gfx, stream->texture, 0x12, stream->texFrame * 65536.0f);
        for (i = 0; i < stream->numParticles; i++) {
            particle = stream->particles[i];
            j = 0;
            point = rotated;
            batchVerts = vtx;
            for (; j < numPoints; j++) {
                points[j * 3] = ((f32 *) stream->points)[j * 3] * particle->trans.scale;
                points[j * 3 + 1] = ((f32 *) stream->points)[j * 3 + 1] * particle->trans.scale;
                points[j * 3 + 2] = ((f32 *) stream->points)[j * 3 + 2] * particle->trans.scale;
            }
            r = particle->r;
            g = particle->g;
            b = particle->b;
            a = (particle->opacity >> 8) & 0xFF;
            pointListRPY(numPoints, &particle->trans.rotation, points, rotated[0].f);
            for (j = 0; j < numPoints; j++) {
                vtx->x = point->x + particle->trans.x_position;
                vtx->y = point->y + particle->trans.y_position;
                vtx->z = point->z + particle->trans.z_position;
                vtx->r = r;
                vtx->g = g;
                vtx->b = b;
                vtx->a = a;
                point++;
                vtx++;
            }
            gSPVertexOffset(gfx++, OS_K0_TO_PHYSICAL(batchVerts), numPoints, first);
            if (i > 0) {
                gSPPolygon(gfx++, OS_K0_TO_PHYSICAL(tris[side]), numTris, TRIN_ENABLE_TEXTURE);
                side ^= 1;
            }
            if (first == 0) {
                first = numPoints;
            } else {
                first = 0;
            }
        }
        *dList = gfx;
        *vtxList = vtx;
    }
}

void partDrawAllPointStreams(Gfx **dList, Vertex **vtxList) {
    s32 i;
    ParticlePointStream *stream;

    if (pointstreams != NULL) {
        stream = pointstreams;
        for (i = 0; i < maxpointstreams; i++, stream++) {
            if (stream->state != 0) {
                partDrawPointStream(dList, vtxList, stream);
            }
        }
    }
}

void partDrawAllLines(Gfx **dList, Vertex **vtxList) {
    s32 i;
    s32 j;
    ParticleLine *line;
    ParticleLineSegment *segment;
    Gfx *gfx;
    Vertex *vtx;
    Vertex *batchVerts;
    s32 numVerts;

    if (lines != NULL) {
        gfx = *dList;
        vtx = *vtxList;
        line = lines;
        for (i = 0; i < maxlines; i++, line++) {
            if (line->state != 0 && line->numSegments >= 2) {
                batchVerts = vtx;
                for (j = 0; j < line->numSegments; j++) {
                    segment = line->segments[j];
                    vtx->x = segment->start.x;
                    vtx->y = segment->start.y;
                    vtx->z = segment->start.z;
                    vtx->r = segment->r;
                    vtx->g = segment->g;
                    vtx->b = segment->b;
                    vtx->a = segment->opacityInt;
                    vtx++;
                    vtx->x = segment->end.x;
                    vtx->y = segment->end.y;
                    vtx->z = segment->end.z;
                    vtx->r = segment->r;
                    vtx->g = segment->g;
                    vtx->b = segment->b;
                    vtx->a = segment->opacityInt;
                    vtx++;
                }
                texDPTextureX(&gfx, line->texture, 0x12, line->texFrame * 65536.0f);
                numVerts = line->numSegments * 2;
                gSPVertexJFG(gfx++, OS_K0_TO_PHYSICAL(batchVerts), numVerts, 0);
                gSPPolygonShift(gfx++, D_A5DE8, numVerts - 2, TRIN_ENABLE_TEXTURE);
            }
        }
        gDPPipeSync(gfx++);
        *dList = gfx;
        *vtxList = vtx;
    }
}

void partAddPointStreamParticle(ParticleObject *obj, ParticleTrigger *trigger) {
    ParticleType *type;
    ParticlePointStream *stream;
    Particle *particle;

    type = PartTab[trigger->particleType];
    if (trigger->streamIndex != PARTICLE_NO_STREAM && type->kind == PARTICLE_POINT) {
        stream = &pointstreams[trigger->streamIndex];
        if (stream->numParticles != PARTICLE_STREAM_POINTS) {
            particle = partCreateParticle(obj, trigger, -1);
            if (particle != NULL) {
                stream->particles[stream->numParticles] = particle;
                stream->numParticles++;
            }
        }
    }
}

void partMoveAttachedParticle(Particle *particle) {
    s32 ticks;

    ticks = D_80100900_B1770;
    while (ticks-- > 0) {
        particle->offset.x += particle->velocity.x;
        particle->offset.y += particle->velocity.y;
        particle->velocity.y -= particle->gravity;
        particle->offset.z += particle->velocity.z;
        particle->trans.rotation.x += particle->angularVel.x;
        particle->trans.rotation.y += particle->angularVel.y;
        particle->trans.rotation.z += particle->angularVel.z;
        particle->trans.scale += particle->scaleVel;
    }
    particle->trans.x_position = particle->offset.x;
    particle->trans.y_position = particle->offset.y;
    particle->trans.z_position = particle->offset.z;
    if (particle->parent != NULL) {
        particle->trans.x_position += particle->parent->trans.x_position;
        particle->trans.y_position += particle->parent->trans.y_position;
        particle->trans.z_position += particle->parent->trans.z_position;
    }
}

void partMoveOrbitingParticle(Particle *particle) {
    s32 ticks;

    ticks = D_80100900_B1770;
    while (ticks-- > 0) {
        particle->trans.rotation.x += particle->angularVel.x;
        particle->trans.rotation.y += particle->angularVel.y;
        particle->trans.rotation.z += particle->angularVel.z;
        particle->trans.scale += particle->scaleVel;
    }
    particle->trans.x_position = 0.0f;
    particle->trans.y_position = -particle->speed;
    particle->trans.z_position = 0.0f;
    pointListRPY(1, &particle->trans.rotation, particle->trans.position.f, particle->trans.position.f);
    particle->trans.x_position += particle->offset.x;
    particle->trans.y_position += particle->offset.y;
    particle->trans.z_position += particle->offset.z;
    if (particle->parent != NULL) {
        particle->trans.x_position += particle->parent->trans.x_position;
        particle->trans.y_position += particle->parent->trans.y_position;
        particle->trans.z_position += particle->parent->trans.z_position;
    }
}

void partMoveAcceleratingParticle(Particle *particle) {
    s32 tick;
    Vec3f acceleration;

    tick = 0;
    while (tick++ < D_80100900_B1770) {
        particle->trans.x_position += particle->velocity.x;
        particle->trans.y_position += particle->velocity.y;
        particle->trans.z_position += particle->velocity.z;
        particle->trans.scale += particle->scaleVel;
        particle->trans.rotation.x += particle->angularVel.x;
        particle->trans.rotation.y += particle->angularVel.y;
        particle->trans.rotation.z += particle->angularVel.z;
        acceleration.x = 0.0f;
        acceleration.y = -particle->speed;
        acceleration.z = 0.0f;
        pointListRPY(1, &particle->trans.rotation, acceleration.f, acceleration.f);
        particle->velocity.x += acceleration.x;
        particle->velocity.y += acceleration.y;
        particle->velocity.y -= particle->gravity;
        particle->velocity.z += acceleration.z;
    }
}

void partMoveBallisticParticle(Particle *particle) {
    s32 tick;

    tick = 0;
    while (tick++ < D_80100900_B1770) {
        particle->trans.x_position += particle->velocity.x;
        particle->trans.y_position += particle->velocity.y;
        particle->velocity.y -= particle->gravity;
        particle->trans.z_position += particle->velocity.z;
        particle->trans.scale += particle->scaleVel;
        particle->trans.rotation.x += particle->angularVel.x;
        particle->trans.rotation.y += particle->angularVel.y;
        particle->trans.rotation.z += particle->angularVel.z;
    }
}

void partMoveParticleForward(Particle *particle) {
    s32 tick;

    tick = 0;
    while (tick++ < D_80100900_B1770) {
        particle->velocity.x = 0.0f;
        particle->velocity.y = 0.0f;
        particle->velocity.z = -particle->speed;
        mathOneFloatPY(&particle->trans.rotation, &particle->velocity);
        particle->trans.x_position += particle->velocity.x;
        particle->trans.y_position += particle->velocity.y - particle->gravity;
        particle->trans.z_position += particle->velocity.z;
        particle->trans.scale += particle->scaleVel;
        particle->trans.rotation.x += particle->angularVel.x;
        particle->trans.rotation.y += particle->angularVel.y;
        particle->trans.rotation.z += particle->angularVel.z;
    }
}

void partUpdateParticles(s32 updateRate) {
    s32 i;
    s32 j;
    ParticleList *list;
    ParticleLine *line;
    ParticlePointStream *stream;
    Particle *particle;
    f32 speed;
    f32 dot;
    f32 pad1;
    f32 pad2;
    f32 radius;
    TrackIntersect intersect;

    D_800A5DE0_A69E0 = 0;
    for (i = 0; i < PARTICLE_MAX_BOUNCES; i++) {
        D_80100908_B1778[i].particle = NULL;
    }
    for (j = 0; j < 4; j++) {
        list = partlists[j];
        i = 0;
        if (list != NULL) {
            particle = list->particles;
            for (; i < list->count; i++, particle++) {
                if (particle->kind != PARTICLE_FREE) {
                    partUpdateParticleState(particle, updateRate);
                }
            }
        }
    }
    i = 0;
    if (lines != NULL) {
        line = lines;
        for (; i < maxlines; i++, line++) {
            if (line->state != 0) {
                partUpdateLine(line, updateRate);
            }
        }
    }
    i = 0;
    if (pointstreams != NULL) {
        stream = pointstreams;
        for (; i < maxpointstreams; i++, stream++) {
            if (stream->state != 0) {
                partUpdatePointStream(stream, updateRate);
            }
        }
    }
    for (i = 0; i < PARTICLE_MAX_BOUNCES; i++) {
        particle = D_80100908_B1778[i].particle;
        if (particle != NULL) {
            radius = 5.0f;
            trackMakePolylist(1, &D_80100908_B1778[i].oldPosition, &particle->trans.position, &radius, 0xCE002000, 0,
                              0);
            if (trackGetIntersect(NULL, &D_80100908_B1778[i].oldPosition, &particle->trans.position, radius, 1,
                                  &intersect)) {
                if (intersect.normal.f[1] > 0.75f) {
                    particle->bounces++;
                }
                speed = sqrtf((particle->velocity.x * particle->velocity.x) +
                              (particle->velocity.y * particle->velocity.y) +
                              (particle->velocity.z * particle->velocity.z));
                if (speed != 0.0f) {
                    particle->velocity.x /= -speed;
                    particle->velocity.y /= -speed;
                    particle->velocity.z /= -speed;
                }
                if (speed < 0.8f && intersect.normal.f[1] > 0.75f) {
                    particle->velocity.x = 0.0f;
                    particle->velocity.y = 0.0f;
                    particle->velocity.z = 0.0f;
                    particle->flags |= PARTICLE_FLAG_AT_REST;
                } else {
                    dot = (intersect.normal.f[0] * particle->velocity.x) +
                          (intersect.normal.f[1] * particle->velocity.y) +
                          (intersect.normal.f[2] * particle->velocity.z);
                    speed *= 0.66f;
                    particle->velocity.x = ((intersect.normal.f[0] * (2 * dot)) - particle->velocity.x) * speed;
                    particle->velocity.y = ((intersect.normal.f[1] * (2 * dot)) - particle->velocity.y) * speed;
                    particle->velocity.z = ((intersect.normal.f[2] * (2 * dot)) - particle->velocity.z) * speed;
                }
            }
        }
    }
}

void partDraw(Gfx **dList, Mtx **mtx) {
    Vertex *vtx;

    vtx = partvertices[D_800A5DD8_A69D8];
    gDPPipeSync((*dList)++);
    camSetNo(0);
    camSetView(dList, mtx);
    partDrawPolygonParticles(dList, &vtx, partlists[PARTICLE_TRIANGLE]);
    partDrawPolygonParticles(dList, &vtx, partlists[PARTICLE_RECTANGLE]);
    partDrawAllLines(dList, &vtx);
    partDrawAllPointStreams(dList, &vtx);
    partDrawSpriteParticles(dList, mtx, &vtx, partlists[PARTICLE_SPRITE]);
    partDrawModelParticles(dList, mtx, &vtx, partlists[PARTICLE_MODEL]);
    D_800A5DD8_A69D8 ^= 1;
}

#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
void partNullifyCircularParticleParents(ParticleObject *obj) {
    s32 i;
    s32 j;
    ParticleList *list;
    Particle *particle;

    for (i = 0; i < 5; i++) {
        list = partlists[i];
        particle = list->particles;
        for (j = 0; j < list->count; j++, particle++) {
            if (particle->kind != PARTICLE_FREE && particle->movement == PARTICLE_MOVE_ORBIT) {
                particle->offset.x += obj->trans.x_position;
                particle->offset.y += obj->trans.y_position;
                particle->offset.z += obj->trans.z_position;
                particle->parent = NULL;
            }
        }
    }
}
#endif
