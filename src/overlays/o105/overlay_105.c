// RunLink resolves these imports on load. Keep the original header prototypes.
#define hitInitObjectHit rl_hitInitObjectHit
#define Powerf rl_Powerf
#define Sinf rl_Sinf
#define sqrtf rl_sqrtf
#define mathMtxXFMF rl_mathMtxXFMF
#define amSndStopXYZ rl_amSndStopXYZ
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndSetPitchXYZ rl_amSndSetPitchXYZ

#include "common.h"
#include "audio.h"
#include "math/math.h"
#include "models.h"
#include "objects.h"

#define SOUND_BRIDGE_UP 0xBE
#define SOUND_BRIDGE_DOWN 0xBF

#define GRAVITY 9.82f
#define BATCH_FLAGS_NO_COLLISION 0x880
#define FACET_EDGE_SHARED 0x8000

typedef enum HitBridgeState {
    BRIDGE_STILL,
    BRIDGE_FALLING,
    BRIDGE_RISING,
    BRIDGE_SETTLED
} HitBridgeState;

typedef struct HitBridgeEntry {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u8 stiffness;
    /* 0x0B */ u8 weight;
    /* 0x0C */ u8 scale; // 64 = 1.0f
    /* 0x0D */ u8 rotation;
    /* 0x0E */ u8 damping; // 255 = 1.0f
    /* 0x0F */ u8 padF;
    /* 0x10 */ u8 spacing;
} HitBridgeEntry;

/* One joint between two planks. Size: 0x28 bytes */
typedef struct BridgeNode {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ f32 load;
    /* 0x10 */ f32 sag; // Drop below the modelled height at rest
    /* 0x14 */ f32 amplitude;
    /* 0x18 */ f32 height;
    /* 0x1C */ f32 prevHeight;
    /* 0x20 */ f32 drop; // Current drop below the modelled height
    /* 0x24 */ s32 vertexX;
} BridgeNode;

/* State at Object + 0x68. */
typedef struct HitBridge {
    /* 0x00 */ BridgeNode *nodes;
    /* 0x04 */ SoundMask *sound;
    /* 0x08 */ f32 damping;
    /* 0x0C */ f32 nodeLoad;
    /* 0x10 */ f32 time;
    /* 0x14 */ f32 frequency;
    /* 0x18 */ f32 prevWave;
    /* 0x1C */ f32 maxAmplitude;
    /* 0x20 */ f32 weight;
    /* 0x24 */ f32 stiffness;
    /* 0x28 */ f32 pitchDrop;
    /* 0x2C */ s16 spacing;
    /* 0x2E */ s8 state;
    /* 0x2F */ u8 lastNode;
    // The nodes follow, one for each point in the model
} HitBridge;

/* An object standing on the bridge. */
typedef struct BridgeRider {
    /* 0x00 */ Vec3f position;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 velocityY;
} BridgeRider;

/* Collision state at Object + 0x5C. */
typedef struct BridgeCollision {
    /* 0x000 */ Matrix matrix[2];
    /* 0x080 */ Matrix inverse[2];
    /* 0x100 */ f32 unk100;
    /* 0x104 */ f32 minY;
    /* 0x108 */ u8 pad108[0x8];
    /* 0x110 */ f32 maxY;
    /* 0x114 */ u8 pad114[0x17];
    /* 0x12B */ u8 matrixIndex;
    /* 0x12C */ u8 pad12C[0x6];
    /* 0x132 */ u8 numRiders;
    /* 0x133 */ u8 pad133;
    /* 0x134 */ BridgeRider *riders;
} BridgeCollision;

/* ModelInstance_JFG + 0x8C */
typedef struct ModelBounds {
    /* 0x00 */ s16 minX;
    /* 0x02 */ s16 minY;
    /* 0x04 */ s16 minZ;
    /* 0x06 */ s16 maxX;
    /* 0x08 */ s16 maxY;
    /* 0x0A */ s16 maxZ;
} ModelBounds;

/* Size: 0xE bytes */
typedef struct HitFacet {
    /* 0x00 */ u16 plane;
    /* 0x02 */ u16 edgePlanes[3];
    /* 0x08 */ u16 neighbours[3];
} HitFacet;

/* Collision model at ModelInstance_JFG + 0x0C. */
typedef struct HitModel {
    /* 0x00 */ HitFacet *facets;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u8 *flags; // Bits 0-2 are set for concave edges
    /* 0x0C */ f32 *planes; // Four for each plane, the normal and the distance
} HitModel;

typedef struct HitBridgeHeader {
    /* 0x00 */ f32 scale;
} HitBridgeHeader;

#define OBJ_MODEL(obj) (((ModelInstance_JFG **) (obj)->sprites)[((s8 *) (obj))[0x3A]])
#define OBJ_RADIUS(obj) (*(f32 *) &(obj)->segment.pad2C[8])
#define OBJ_COLLISION(obj) ((BridgeCollision *) (obj)->unk5C)
#define MODEL_BOUNDS(modInst) ((ModelBounds *) (modInst)->unk8C)

void hitInitObjectHit(Object *obj, s32 damage, s32 shape, s32 arg3, s16 offsetX, s16 offsetY, s16 offsetZ, f32 radius,
                      f32 height, f32 arg9, f32 argA, u16 flags);
void amSndSetPitchXYZ(SoundMask *soundMask, u8 pitch);
void hitBridgeRebuildPlanes(ModelInstance_JFG *modInst, ObjectModel_JFG *model, HitModel *hitModel);

void hitBridgeInit(Object *obj, HitBridgeEntry *entry) {
    HitBridge *bridge;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    ModelVertex *point;
    ModelVertex *vertex;
    ModelVertex *vertex0;
    ModelVertex *vertex1;
    s32 firstX;
    s32 lastX;
    s16 i;
    s16 j;
    s16 x;
    s16 minY;
    s16 maxX;
    f32 start;
    f32 end;
    f32 middle;
    f32 load;
    f32 scale;
    s32 newLastX;
    s16 offset;

    scale = entry->scale;
    scale /= 64.0f;
    obj->segment.trans.scale = ((HitBridgeHeader *) obj->segment.header)->scale * scale;
    obj->segment.trans.rotation.y_rotation = entry->rotation << 8;
    obj->segment.trans.rotation.x_rotation = 0;
    obj->segment.trans.rotation.z_rotation = 0;
    hitInitObjectHit(obj, -1, 0, 8, 0, 0, 0, 32.0f, 32.0f, -1.0f, 1.0f, 1);
    maxX = 0;
    modInst = OBJ_MODEL(obj);
    bridge = (HitBridge *) obj->racer;
    model = modInst->objModel;
    bridge->lastNode = model->unk2D - 1;
    bridge->weight = entry->weight;
    bridge->damping = entry->damping * 0.003921569f;
    bridge->nodeLoad = (bridge->weight * GRAVITY) / bridge->lastNode;
    bridge->state = BRIDGE_STILL;
    bridge->stiffness = entry->stiffness;
    bridge->sound = NULL;
    bridge->lastNode = model->unk2D - 1;
    bridge->spacing = entry->spacing;
    bridge->nodes = (BridgeNode *) (bridge + 1);
    for (i = 0; i < model->unk2D; i++) {
        point = &model->vertices[(model->unk30 + i)->vertexIndex];
        bridge->nodes[i].vertexX = point->x;
        bridge->nodes[i].position.x = point->x;
        bridge->nodes[i].position.y = point->y;
        bridge->nodes[i].position.z = point->z;
    }
    firstX = bridge->nodes[0].vertexX;
    lastX = bridge->nodes[bridge->lastNode].vertexX;
    newLastX = bridge->spacing * bridge->lastNode + firstX;
    vertex = model->vertices;
    vertex0 = modInst->unk18[0];
    vertex1 = modInst->unk18[1];
    for (j = 0; j < model->numberOfVertices; j++) {
        if (vertex->x > lastX) {
            offset = vertex->x - lastX;
            vertex0->x = offset + newLastX;
            vertex1->x = offset + newLastX;
            if (vertex0->x > maxX) {
                maxX = vertex0->x;
            }
        }
        vertex++;
        vertex0++;
        vertex1++;
    }
    for (i = 1; i <= bridge->lastNode; i++) {
        x = bridge->spacing * i + firstX;
        vertex = model->vertices;
        vertex0 = modInst->unk18[0];
        vertex1 = modInst->unk18[1];
        for (j = 0; j < model->numberOfVertices; j++) {
            if (vertex->x == bridge->nodes[i].vertexX) {
                vertex0->x = x;
                vertex1->x = x;
            }
            vertex++;
            vertex0++;
            vertex1++;
        }
        bridge->nodes[i].vertexX = x;
        bridge->nodes[i].position.x = x;
    }
    start = bridge->nodes[0].position.x;
    end = bridge->nodes[bridge->lastNode].position.x;
    middle = (end - start) * 0.5f + start;
    load = bridge->lastNode;
    for (i = 1; bridge->nodes[i].position.x < middle; i++) {
        bridge->nodes[i].load = bridge->nodeLoad * load;
        bridge->nodes[i].sag = bridge->nodes[i - 1].sag + bridge->nodes[i].load / bridge->stiffness;
        load -= 2.0f;
    }
    load = bridge->lastNode;
    for (i = bridge->lastNode - 1; bridge->nodes[i].position.x >= middle; i--) {
        bridge->nodes[i].load = bridge->nodeLoad * load;
        bridge->nodes[i].sag = bridge->nodes[i + 1].sag + bridge->nodes[i].load / bridge->stiffness;
        load -= 2.0f;
    }
    for (x = 0; x <= bridge->lastNode; x++) {
        bridge->nodes[x].height = bridge->nodes[x].position.y - bridge->nodes[x].sag;
        bridge->nodes[x].prevHeight = bridge->nodes[x].height;
    }
    minY = MODEL_BOUNDS(modInst)->minY;
    firstX = bridge->nodes[0].vertexX;
    lastX = bridge->nodes[bridge->lastNode].vertexX;
    vertex = model->vertices;
    vertex0 = modInst->unk18[0];
    vertex1 = modInst->unk18[1];
    for (i = 0; i < model->numberOfVertices; i++) {
        if (vertex0->x >= firstX && vertex0->x <= lastX) {
            x = (vertex0->x - firstX) / bridge->spacing;
            vertex0->y = vertex->y - (s16) bridge->nodes[x].sag;
            vertex1->y = vertex->y - (s16) bridge->nodes[x].sag;
            if (vertex0->y < minY) {
                minY = vertex0->y;
            }
        }
        vertex++;
        vertex0++;
        vertex1++;
    }
    modInst->unk4 = modInst->unk18[0];
    MODEL_BOUNDS(modInst)->minY = minY;
    MODEL_BOUNDS(modInst)->maxX = maxX;
    OBJ_RADIUS(obj) = maxX * obj->segment.trans.scale;
}

void hitBridgeControl(Object *obj, s32 updateRate) {
    HitBridge *bridge;
    ModelInstance_JFG *modInst;
    ObjectModel_JFG *model;
    HitModel *hitModel;
    BridgeCollision *collision;
    BridgeRider *rider;
    ModelVertex *vertex;
    s32 unused0;
    s32 unused1;
    f32 position;
    f32 wave;
    f32 speed;
    f32 distance;
    s32 firstX;
    s32 lastX;
    s16 i;
    s16 minY;
    s16 maxY;
    s16 j;
    s16 index;

    bridge = (HitBridge *) obj->racer;
    modInst = OBJ_MODEL(obj);
    model = modInst->objModel;
    hitModel = (HitModel *) modInst->unkC;
    collision = OBJ_COLLISION(obj);
    rider = collision->riders;
    for (i = 0; i <= bridge->lastNode; i++) {
        bridge->nodes[i].prevHeight = bridge->nodes[i].height;
    }
    if (bridge->state == BRIDGE_STILL && collision->numRiders != 0) {
        if (bridge->nodes[0].position.x < rider->position.x &&
            rider->position.x < bridge->nodes[bridge->lastNode].position.x && rider->velocityY < 0.0f) {
            bridge->state = BRIDGE_FALLING;
            speed = -rider->velocityY / updateRate;
            bridge->time = 0.0f;
            bridge->frequency = 50.0f / bridge->weight * -rider->velocityY;
            bridge->prevWave = 0.0f;
            bridge->maxAmplitude = 1.0f;
            position = (rider->position.x - bridge->nodes[0].position.x) / bridge->spacing;
            j = position;
            for (i = 1; i < bridge->lastNode; i++) {
                distance = j - i;
                if (distance < 0.0f) {
                    distance = -distance;
                } else if (distance == 0.0f) {
                    distance = 1.0f;
                }
                bridge->nodes[i].load = Powerf(0.9f, distance) * (50.0f * speed);
                bridge->nodes[i].amplitude = bridge->nodes[i].sag * bridge->nodes[i].load / bridge->stiffness;
            }
            if (bridge->sound != NULL) {
                amSndStopXYZ(bridge->sound);
            }
            amSndPlayXYZ(SOUND_BRIDGE_UP, obj->segment.trans.x_position, obj->segment.trans.y_position,
                         obj->segment.trans.z_position, 4, &bridge->sound);
            if (bridge->sound != NULL) {
                bridge->pitchDrop = bridge->frequency * 2.0f;
                amSndSetPitchXYZ(bridge->sound, 100.0f - bridge->pitchDrop);
            }
        }
    }
    if (bridge->state == BRIDGE_FALLING || bridge->state == BRIDGE_RISING) {
        if (bridge->maxAmplitude == 0.0f) {
            bridge->state = BRIDGE_SETTLED;
        } else {
            modInst->unkB ^= 1;
            modInst->unk4 = modInst->unk18[modInst->unkB];
#ifdef VERSION_pal
            bridge->time += updateRate / 50.0f;
#else
            bridge->time += updateRate / 60.0f;
#endif
            bridge->maxAmplitude = 0.0f;
            wave = Sinf(bridge->frequency * bridge->time / 6.283185f * 65536.0f);
            for (j = 1; j < bridge->lastNode; j++) {
                if (wave >= 0.0f && bridge->state == BRIDGE_RISING) {
                    bridge->nodes[j].amplitude *= Powerf(bridge->damping, updateRate);
                }
                if (bridge->nodes[j].amplitude < 1.0f) {
                    bridge->nodes[j].amplitude = 0.0f;
                }
                if (bridge->nodes[j].amplitude > bridge->maxAmplitude) {
                    bridge->maxAmplitude = bridge->nodes[j].amplitude;
                }
                bridge->nodes[j].drop = bridge->nodes[j].sag + bridge->nodes[j].amplitude * wave;
                bridge->nodes[j].height = bridge->nodes[j].position.y - bridge->nodes[j].drop;
            }
            minY = MODEL_BOUNDS(modInst)->minY;
            maxY = MODEL_BOUNDS(modInst)->maxY;
            firstX = bridge->nodes[0].vertexX;
            lastX = bridge->nodes[bridge->lastNode].vertexX;
            for (i = 0; i < model->numberOfVertices; i++) {
                vertex = &modInst->unk4[i];
                if (vertex->x >= firstX && vertex->x <= lastX) {
                    index = (vertex->x - firstX) / bridge->spacing;
                    vertex->y = model->vertices[i].y - (s16) bridge->nodes[index].drop;
                    if (vertex->y < minY) {
                        minY = vertex->y;
                    } else if (vertex->y > maxY) {
                        maxY = vertex->y;
                    }
                }
            }
            collision->minY = minY * obj->segment.trans.scale + obj->segment.trans.y_position;
            collision->maxY = maxY * obj->segment.trans.scale + obj->segment.trans.y_position;
            if (bridge->maxAmplitude > 4.0f) {
                if (wave >= 0.0f && bridge->prevWave < 0.0f) {
                    if (bridge->sound != NULL) {
                        amSndStopXYZ(bridge->sound);
                    }
                    amSndPlayXYZ(SOUND_BRIDGE_UP, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, &bridge->sound);
                    if (bridge->sound != NULL) {
                        bridge->pitchDrop *= Powerf(bridge->damping, updateRate);
                        amSndSetPitchXYZ(bridge->sound, 100.0f - bridge->pitchDrop);
                    }
                } else if (wave < bridge->prevWave && bridge->state == BRIDGE_FALLING) {
                    if (bridge->sound != NULL) {
                        amSndStopXYZ(bridge->sound);
                    }
                    amSndPlayXYZ(SOUND_BRIDGE_DOWN, obj->segment.trans.x_position, obj->segment.trans.y_position,
                                 obj->segment.trans.z_position, 4, &bridge->sound);
                    if (bridge->sound != NULL) {
                        bridge->pitchDrop *= Powerf(bridge->damping, updateRate);
                        amSndSetPitchXYZ(bridge->sound, 100.0f - bridge->pitchDrop);
                    }
                }
            }
            if (wave <= bridge->prevWave) {
                bridge->state = BRIDGE_RISING;
            } else if (wave > bridge->prevWave) {
                bridge->state = BRIDGE_FALLING;
            }
            bridge->prevWave = wave;
            hitBridgeRebuildPlanes(modInst, model, hitModel);
        }
    } else if (bridge->state == BRIDGE_SETTLED && collision->numRiders == 0) {
        bridge->state = BRIDGE_STILL;
    }
}

void hitBridgeMoveY(Object *obj, f32 *x, f32 *y, f32 *z) {
    BridgeCollision *collision;
    HitBridge *bridge;
    s32 index;
    f32 offset;
    f32 fraction;
    f32 localX;
    f32 localY;
    f32 localZ;
    f32 prevHeight;
    f32 height;
    f32 spacing;
    f32 delta;

    bridge = (HitBridge *) obj->racer;
    collision = OBJ_COLLISION(obj);
    spacing = bridge->spacing;
    mathMtxXFMF(collision->matrix[collision->matrixIndex], *x, *y, *z, &localX, &localY, &localZ);
    if (localX > bridge->nodes[0].position.x && localX < bridge->nodes[bridge->lastNode].position.x) {
        index = (localX - bridge->nodes[0].position.x) / spacing;
        offset = localX - bridge->nodes[index].position.x;
        fraction = offset / spacing;
        delta = bridge->nodes[index + 1].prevHeight - bridge->nodes[index].prevHeight;
        prevHeight = bridge->nodes[index].prevHeight + fraction * delta;
        delta = bridge->nodes[index + 1].height - bridge->nodes[index].height;
        height = bridge->nodes[index].height + fraction * delta;
        if (localY > prevHeight && bridge->state == BRIDGE_RISING) {
            localY += (height - prevHeight) + 1.0f;
        } else if (localY < prevHeight && bridge->state == BRIDGE_FALLING) {
            localY += (height - prevHeight) - 1.0f;
        }
    }
    mathMtxXFMF(collision->inverse[collision->matrixIndex], localX, localY, localZ, x, y, z);
}

void hitBridgeMoveWith(Object *obj, f32 *x, f32 *y, f32 *z, f32 *outX, f32 *outY, f32 *outZ) {
    BridgeCollision *collision;
    HitBridge *bridge;
    f32 prevHeight;
    f32 height;
    s32 index;
    f32 offset;
    f32 fraction;
    f32 spacing;
    f32 delta;

    bridge = (HitBridge *) obj->racer;
    collision = OBJ_COLLISION(obj);
    spacing = bridge->spacing;
    if (*x > bridge->nodes[0].position.x && *x < bridge->nodes[bridge->lastNode].position.x) {
        index = (*x - bridge->nodes[0].position.x) / spacing;
        offset = *x - bridge->nodes[index].position.x;
        fraction = offset / spacing;
        delta = bridge->nodes[index + 1].prevHeight - bridge->nodes[index].prevHeight;
        prevHeight = bridge->nodes[index].prevHeight + fraction * delta;
        delta = bridge->nodes[index + 1].height - bridge->nodes[index].height;
        height = bridge->nodes[index].height + fraction * delta;
        *y += height - prevHeight;
    }
    mathMtxXFMF(collision->inverse[collision->matrixIndex], *x, *y, *z, outX, outY, outZ);
}

/**
 * Rebuild the facet planes and edge bisector planes after the vertices move.
 */
void hitBridgeRebuildPlanes(ModelInstance_JFG *modInst, ObjectModel_JFG *model, HitModel *hitModel) {
    s32 j;
    s32 k;
    s32 planeOffset;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
    f32 z2;
    f32 normalX;
    f32 normalY;
    f32 normalZ;
    f32 length;
    f32 distance;
    f32 edgeX;
    f32 edgeY;
    f32 edgeZ;
    s32 face;
    s32 firstFace;
    ModelVertex *vertex;
    s32 lastFace;
    s32 verticesOffset;
    s32 i;
    s32 vertexA;
    s32 vertexB;
    s32 plane;
    s32 neighbour;
    s32 numPlanes;
    f32 *planeA;
    f32 *planeB;
    s32 numFacets;
    s32 neighbourOffset;

    numPlanes = 0;
    for (i = 0; i < model->numberOfBatches; i++) {
        verticesOffset = model->batches[i].verticesOffset;
        firstFace = model->batches[i].facesOffset;
        lastFace = model->batches[i + 1].facesOffset;
        for (face = firstFace; face < lastFace; face++) {
            vertex = &modInst->unk4[model->unk20[face].vi0 + verticesOffset];
            x0 = vertex->x;
            y0 = vertex->y;
            z0 = vertex->z;
            vertex = &modInst->unk4[model->unk20[face].vi1 + verticesOffset];
            x1 = vertex->x;
            y1 = vertex->y;
            z1 = vertex->z;
            vertex = &modInst->unk4[model->unk20[face].vi2 + verticesOffset];
            x2 = vertex->x;
            y2 = vertex->y;
            z2 = vertex->z;
            normalX = (y1 - y0) * (z2 - z1) - (z1 - z0) * (y2 - y1);
            normalY = (z1 - z0) * (x2 - x1) - (x1 - x0) * (z2 - z1);
            normalZ = (x1 - x0) * (y2 - y1) - (y1 - y0) * (x2 - x1);
            length = sqrtf(normalX * normalX + normalY * normalY + normalZ * normalZ);
            if (length > 0.0f) {
                normalX /= length;
                normalY /= length;
                normalZ /= length;
            }
            hitModel->planes[(numPlanes << 2) + 0] = normalX;
            hitModel->planes[(numPlanes << 2) + 1] = normalY;
            hitModel->planes[(numPlanes << 2) + 2] = normalZ;
            hitModel->planes[(numPlanes << 2) + 3] = -(x0 * normalX + y0 * normalY + z0 * normalZ);
            numPlanes++;
            hitModel->facets[face].edgePlanes[0] = hitModel->facets[face].neighbours[0];
            hitModel->facets[face].edgePlanes[1] = hitModel->facets[face].neighbours[1];
            hitModel->facets[face].edgePlanes[2] = hitModel->facets[face].neighbours[2];
            hitModel->flags[face] &= 0xF8;
        }
    }
    numFacets = numPlanes;
    for (i = 0; i < model->numberOfBatches; i++) {
        verticesOffset = model->batches[i].verticesOffset;
        firstFace = model->batches[i].facesOffset;
        lastFace = model->batches[i + 1].facesOffset;
        if (model->batches[i].flags & BATCH_FLAGS_NO_COLLISION) {
            lastFace = firstFace - 1;
        }
        for (face = firstFace; face < lastFace; face++) {
            plane = hitModel->facets[face].plane;
            planeOffset = plane << 2;
            planeA = &hitModel->planes[planeOffset];
            normalX = hitModel->planes[planeOffset + 0];
            normalY = hitModel->planes[planeOffset + 1];
            normalZ = hitModel->planes[planeOffset + 2];
            for (j = 0; j < 3; j++) {
                neighbour = j + 1;
                if (neighbour >= 3) {
                    neighbour = 0;
                }
                vertexA = model->unk20[face].verticesArray[j + 1] + verticesOffset;
                vertexB = model->unk20[face].verticesArray[neighbour + 1] + verticesOffset;
                neighbour = hitModel->facets[face].edgePlanes[j];
                if (neighbour < numFacets) {
                    neighbourOffset = neighbour << 2;
                    planeB = &hitModel->planes[neighbourOffset];
                    edgeX = hitModel->planes[neighbourOffset + 0] + normalX;
                    edgeY = hitModel->planes[neighbourOffset + 1] + normalY;
                    edgeZ = hitModel->planes[neighbourOffset + 2] + normalZ;
                    vertex = &modInst->unk4[vertexA];
                    x0 = vertex->x;
                    y0 = vertex->y;
                    z0 = vertex->z;
                    vertex = &modInst->unk4[vertexB];
                    x1 = vertex->x;
                    y1 = vertex->y;
                    z1 = vertex->z;
                    x2 = edgeX * 10.0f + x0;
                    y2 = edgeY * 10.0f + y0;
                    z2 = edgeZ * 10.0f + z0;
                    edgeX = (y1 - y0) * (z2 - z1) - (z1 - z0) * (y2 - y1);
                    edgeY = (z1 - z0) * (x2 - x1) - (x1 - x0) * (z2 - z1);
                    edgeZ = (x1 - x0) * (y2 - y1) - (y1 - y0) * (x2 - x1);
                    length = sqrtf(edgeX * edgeX + edgeY * edgeY + edgeZ * edgeZ);
                    if (length > 0.0f) {
                        edgeX /= length;
                        edgeY /= length;
                        edgeZ /= length;
                    }
                    distance = x0 * edgeX + y0 * edgeY + z0 * edgeZ;
                    distance = -distance;
                    if (neighbour != plane) {
                        for (k = 0; k < 3; k++) {
                            if (hitModel->facets[neighbour].edgePlanes[k] == plane) {
                                hitModel->facets[neighbour].edgePlanes[k] = numPlanes | FACET_EDGE_SHARED;
                            }
                        }
                    }
                    hitModel->facets[face].edgePlanes[j] = numPlanes;
                    if (planeA[0] != planeB[0] || planeA[1] != planeB[1] || planeA[2] != planeB[2]) {
                        x1 = planeB[0] * 5.0f + x0;
                        y1 = planeB[1] * 5.0f + y0;
                        z1 = planeB[2] * 5.0f + z0;
                        x0 += planeA[0] * 5.0f;
                        y0 += planeA[1] * 5.0f;
                        z0 += planeA[2] * 5.0f;
                        // Signed distances of the two offset points from the edge plane.
                        x2 = x0 * edgeX + y0 * edgeY + z0 * edgeZ + distance;
                        y2 = -(x1 * edgeX + y1 * edgeY + z1 * edgeZ + distance);
                        if (x2 < 0.0f && y2 < 0.0f) {
                            hitModel->flags[face] |= 1 << j;
                        }
                    } else if (planeA == planeB) {
                        hitModel->flags[face] |= 1 << j;
                    }
                    hitModel->planes[(numPlanes << 2) + 0] = edgeX;
                    hitModel->planes[(numPlanes << 2) + 1] = edgeY;
                    hitModel->planes[(numPlanes << 2) + 2] = edgeZ;
                    hitModel->planes[(numPlanes << 2) + 3] = distance;
                    numPlanes++;
                }
            }
        }
    }
}
