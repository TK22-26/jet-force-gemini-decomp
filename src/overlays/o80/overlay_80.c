// RunLink resolves these imports on load. Keep the original header prototypes.
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define sqrtf rl_sqrtf
#define mathRnd rl_mathRnd
#define objGetObjList rl_objGetObjList

#include "common.h"
#include "math/math.h"
#include "objects.h"

#define BEHAVIOR_BUTTERFLY_TARGET 0x32

#define BUTTERFLY_NUM_TRIANGLES 8
#define BUTTERFLY_NUM_VERTICES 6

#define BUTTERFLY_TYPE_LARGE 2

typedef enum ButterflyState {
    BUTTERFLY_RESTING,
    BUTTERFLY_RETURNING,
    BUTTERFLY_RETURNING_FAR,
    BUTTERFLY_CHASING,
    BUTTERFLY_CIRCLING,
    BUTTERFLY_DYING
} ButterflyState;

typedef struct ButterflySpawn {
    /* 0x00 */ LevelObjectEntryCommon common;
    /* 0x0A */ u16 radius;
    /* 0x0C */ u8 type;
    /* 0x0D */ u8 scale;
} ButterflySpawn;

typedef struct ButterflyPoint {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
} ButterflyPoint;

typedef struct ButterflyTexture {
    /* 0x00 */ u8 width;
    /* 0x01 */ u8 height;
} ButterflyTexture;

typedef struct ButterflyHeader {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ s8 numTextures;
} ButterflyHeader;

/* Size: 0x118 bytes */
typedef struct Butterfly {
    /* 0x000 */ Triangle triangles[BUTTERFLY_NUM_TRIANGLES];
    /* 0x080 */ Vertex vertices[2 * BUTTERFLY_NUM_VERTICES];
    /* 0x0F8 */ ButterflyTexture *texture;
    /* 0x0FC */ u8 vertexSet;
    /* 0x0FD */ u8 state;
    /* 0x0FE */ u8 rising;
    /* 0x100 */ Object *target;
    /* 0x104 */ u16 timer;
    /* 0x106 */ s16 turnSpeed;
    /* 0x108 */ f32 speed;
    /* 0x10C */ f32 dyingScale;
    /* 0x110 */ s32 brightness;
    /* 0x114 */ s32 opacity;
} Butterfly;

extern u16 rl_Arctanf(f32 x, f32 z);
extern s32 rl_hitPlayer(f32 x, f32 y, f32 z, f32 radius, s32 ignoreY, Object **players);
extern void rl_objMoveXYZnocheck(void);
extern s32 rl_objMoveXYZ(Object *obj, f32 x, f32 y, f32 z);
extern void rl_partUpdateTriggers(Object *obj, s32 updateRate);
extern void rl_objFreeObject(Object *obj);

Object *butterflyFindTarget(f32 x, f32 y, f32 z, f32 radius, s32 ignoreY);

Triangle gButterflyTriangles[BUTTERFLY_NUM_TRIANGLES] = {
    { { { BACKFACE_CULL, 0, 3, 1 } }, { { { 0, 0 } } }, { { { -1, -1 } } }, { { { 0, -1 } } } },
    { { { BACKFACE_CULL, 0, 2, 3 } }, { { { 0, 0 } } }, { { { -1, 0 } } }, { { { -1, -1 } } } },
    { { { BACKFACE_CULL, 2, 5, 3 } }, { { { -1, 0 } } }, { { { 0, -1 } } }, { { { -1, -1 } } } },
    { { { BACKFACE_CULL, 2, 4, 5 } }, { { { -1, 0 } } }, { { { 0, 0 } } }, { { { 0, -1 } } } },
    { { { BACKFACE_CULL, 0, 1, 3 } }, { { { 0, 0 } } }, { { { 0, -1 } } }, { { { -1, -1 } } } },
    { { { BACKFACE_CULL, 0, 3, 2 } }, { { { 0, 0 } } }, { { { -1, -1 } } }, { { { -1, 0 } } } },
    { { { BACKFACE_CULL, 2, 3, 5 } }, { { { -1, 0 } } }, { { { -1, -1 } } }, { { { 0, -1 } } } },
    { { { BACKFACE_CULL, 2, 5, 4 } }, { { { -1, 0 } } }, { { { 0, -1 } } }, { { { 0, 0 } } } },
};

ButterflyPoint gButterflyVertices[BUTTERFLY_NUM_VERTICES] = {
    { -64, 0, 32 }, { -64, 0, -32 }, { 0, 0, 32 }, { 0, 0, -32 }, { 64, 0, 32 }, { 64, 0, -32 },
};

void butterflyInit(Object *obj, ButterflySpawn *spawn, s32 keepState) {
    Butterfly *butterfly;
    s32 i;
    s32 j; // Vertex index, then the mask for U.
    s32 maskV;

    butterfly = (Butterfly *) obj->racer;
    if (!keepState) {
        obj->segment.unk20 = 0.0f;
        butterfly->rising = FALSE;
        butterfly->target = NULL;
        butterfly->timer = 0;
        butterfly->state = BUTTERFLY_RESTING;
        butterfly->turnSpeed = 0x180;
        butterfly->speed = 0.0f;
        for (i = 0; i < BUTTERFLY_NUM_TRIANGLES; i++) {
            butterfly->triangles[i].flags = gButterflyTriangles[i].flags;
            butterfly->triangles[i].vi0 = gButterflyTriangles[i].vi0;
            butterfly->triangles[i].vi1 = gButterflyTriangles[i].vi1;
            butterfly->triangles[i].vi2 = gButterflyTriangles[i].vi2;
        }
        j = 0;
        for (i = 0; i < BUTTERFLY_NUM_VERTICES; i++) {
            butterfly->vertices[j].x = gButterflyVertices[j].x;
            butterfly->vertices[j].y = gButterflyVertices[j].y;
            butterfly->vertices[j].z = gButterflyVertices[j].z;
            butterfly->vertices[j].r = 255;
            butterfly->vertices[j].g = 255;
            butterfly->vertices[j].b = 255;
            butterfly->vertices[j].a = 255;
            butterfly->vertices[j + BUTTERFLY_NUM_VERTICES].x = gButterflyVertices[j].x;
            butterfly->vertices[j + BUTTERFLY_NUM_VERTICES].y = gButterflyVertices[j].y;
            butterfly->vertices[j + BUTTERFLY_NUM_VERTICES].z = gButterflyVertices[j].z;
            butterfly->vertices[j + BUTTERFLY_NUM_VERTICES].r = 255;
            butterfly->vertices[j + BUTTERFLY_NUM_VERTICES].g = 255;
            butterfly->vertices[j + BUTTERFLY_NUM_VERTICES].b = 255;
            butterfly->vertices[j + BUTTERFLY_NUM_VERTICES].a = 255;
            j++;
        }
        butterfly->vertexSet = 1;
    }
    obj->segment.trans.scale = spawn->scale * 0.01f;
    if (spawn->type < ((ButterflyHeader *) obj->segment.header)->numTextures) {
        butterfly->texture = (ButterflyTexture *) obj->sprites[spawn->type];
    } else {
        butterfly->texture = (ButterflyTexture *) obj->sprites[0];
    }
    maskV = 0;
    if (butterfly->texture != NULL) {
        j = (butterfly->texture->width - 1) << 5;
        maskV = (butterfly->texture->height - 1) << 5;
    } else {
        j = 0;
    }
    for (i = 0; i < BUTTERFLY_NUM_TRIANGLES; i++) {
        butterfly->triangles[i].uv0.u = gButterflyTriangles[i].uv0.u & j;
        butterfly->triangles[i].uv0.v = gButterflyTriangles[i].uv0.v & maskV;
        butterfly->triangles[i].uv1.u = gButterflyTriangles[i].uv1.u & j;
        butterfly->triangles[i].uv1.v = gButterflyTriangles[i].uv1.v & maskV;
        butterfly->triangles[i].uv2.u = gButterflyTriangles[i].uv2.u & j;
        butterfly->triangles[i].uv2.v = gButterflyTriangles[i].uv2.v & maskV;
    }
    butterfly->dyingScale = 1.0f;
    butterfly->brightness = 0x100;
    butterfly->opacity = 0x100;
}

void butterflyControl(Object *obj, s32 updateRate) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 radius;
    f32 limit;
    f32 dt;
    f32 accel;
    f32 maxSpeed;
    f32 flapScale;
    s16 angle;
    s16 count;
    s16 turn;
    s32 wingX;
    s32 wingY;
    s32 isLarge;
    Object *players[8];
    Vertex *vertices;
    Butterfly *butterfly;
    ButterflySpawn *spawn;

    spawn = (ButterflySpawn *) obj->segment.unk3C;
    butterfly = (Butterfly *) obj->racer;
    isLarge = spawn->type == BUTTERFLY_TYPE_LARGE;
    dt = updateRate;
    turn = butterfly->turnSpeed;
    if (turn < 0) {
        turn = -turn;
    }
    turn *= updateRate;
    accel = 0.1f;
    if (isLarge) {
        accel *= 1.6f;
    }
    maxSpeed = 3.0f;
    if (isLarge) {
        maxSpeed *= 1.6f;
    }
    switch (butterfly->state) {
        case BUTTERFLY_RESTING:
            butterfly->speed = 0.0f;
            radius = spawn->radius;
            count = rl_hitPlayer(spawn->common.x, 0.0f, spawn->common.z, radius, TRUE, players);
            if (count > 0) {
                butterfly->target = players[0];
                butterfly->timer = 240;
                butterfly->state = BUTTERFLY_CHASING;
            } else {
                butterfly->target = butterflyFindTarget(spawn->common.x, 0.0f, spawn->common.z, radius, TRUE);
                if (butterfly->target != NULL) {
                    butterfly->timer = 240;
                    butterfly->state = BUTTERFLY_CHASING;
                }
            }
            obj->segment.unk28 += dt * 0.004f;
            if (obj->segment.unk28 >= 1.0f) {
                obj->segment.unk28 -= 1.0f;
            }
            if (isLarge) {
                obj->segment.unk28 = 0.48f;
            }
            break;
        case BUTTERFLY_RETURNING:
        case BUTTERFLY_RETURNING_FAR:
            if (butterfly->turnSpeed < 0x480) {
                butterfly->turnSpeed += updateRate * 16;
                if (butterfly->turnSpeed > 0x480) {
                    butterfly->turnSpeed = 0x480;
                }
            }
            dx = obj->segment.trans.x_position - spawn->common.x;
            dz = obj->segment.trans.z_position - spawn->common.z;
            angle = rl_Arctanf(dx, dz);
            angle -= obj->segment.trans.rotation.x;
            if (angle < 0) {
                if (-turn < angle) {
                    obj->segment.trans.rotation.x += angle;
                } else {
                    obj->segment.trans.rotation.x -= turn;
                }
            } else if (angle > 0) {
                if (angle < turn) {
                    obj->segment.trans.rotation.x += angle;
                } else {
                    obj->segment.trans.rotation.x += turn;
                }
            }
            distance = spawn->common.y - obj->segment.trans.y_position;
            if (distance < 0.0f) {
                obj->segment.unk20 -= accel * dt;
                if (obj->segment.unk20 < distance) {
                    obj->segment.unk20 = distance;
                }
            } else if (distance > 0.0f) {
                obj->segment.unk20 += accel * dt;
                if (obj->segment.unk20 > distance) {
                    obj->segment.unk20 = distance;
                }
            } else {
                obj->segment.unk20 = 0.0f;
            }
            if (butterfly->state == BUTTERFLY_RETURNING) {
                radius = spawn->radius;
                count = rl_hitPlayer(spawn->common.x, 0.0f, spawn->common.z, radius, TRUE, players);
                if (count > 0) {
                    butterfly->target = players[0];
                    butterfly->timer = 120;
                    butterfly->state = BUTTERFLY_CHASING;
                } else {
                    butterfly->target = butterflyFindTarget(spawn->common.x, 0.0f, spawn->common.z, radius, TRUE);
                    if (butterfly->target != NULL) {
                        butterfly->timer = 240;
                        butterfly->state = BUTTERFLY_CHASING;
                    }
                }
            }
            if (butterfly->state != BUTTERFLY_CHASING) {
                dy = obj->segment.trans.y_position - spawn->common.y;
                if (sqrtf(dx * dx + dy * dy + dz * dz) < 4.0f) {
                    rl_objMoveXYZnocheck();
                    rl_objMoveXYZ(obj, -dx, -dy, -dz);
                    obj->segment.unk20 = 0.0f;
                    butterfly->state = BUTTERFLY_RESTING;
                    butterfly->speed = 0.0f;
                }
            }
            obj->segment.unk28 += 0.064f * dt;
            if (obj->segment.unk28 >= 1.0f) {
                obj->segment.unk28 -= 1.0f;
            }
            break;
        case BUTTERFLY_CHASING:
            if (butterfly->turnSpeed < 0x480) {
                butterfly->turnSpeed += updateRate * 16;
                if (butterfly->turnSpeed > 0x480) {
                    butterfly->turnSpeed = 0x480;
                }
            }
            dx = butterfly->target->unk4C->unkC - spawn->common.x;
            dz = butterfly->target->unk4C->unk14 - spawn->common.z;
            distance = spawn->radius * 2;
            distance *= distance;
            if (dx * dx + dz * dz > distance) {
                butterfly->target = NULL;
                radius = spawn->radius;
                count = rl_hitPlayer(spawn->common.x, 0.0f, spawn->common.z, radius, TRUE, players);
                if (count > 0) {
                    butterfly->target = players[0];
                    butterfly->timer = 240;
                } else {
                    butterfly->target = butterflyFindTarget(spawn->common.x, 0.0f, spawn->common.z, radius, TRUE);
                    if (butterfly->target != NULL) {
                        butterfly->timer = 240;
                    }
                }
            }
            if (butterfly->target != NULL) {
                dx = obj->segment.trans.x_position - butterfly->target->unk4C->unkC;
                dz = obj->segment.trans.z_position - butterfly->target->unk4C->unk14;
                angle = rl_Arctanf(dx, dz);
                angle -= obj->segment.trans.rotation.x;
                if (angle < 0) {
                    if (-turn < angle) {
                        obj->segment.trans.rotation.x += angle;
                    } else {
                        obj->segment.trans.rotation.x -= turn;
                    }
                } else if (angle > 0) {
                    if (angle < turn) {
                        obj->segment.trans.rotation.x += angle;
                    } else {
                        obj->segment.trans.rotation.x += turn;
                    }
                }
                distance = butterfly->target->unk4C->unk10 - obj->segment.trans.y_position;
                if (distance < 0.0f) {
                    obj->segment.unk20 -= accel * dt;
                    if (obj->segment.unk20 < distance) {
                        obj->segment.unk20 = distance;
                    }
                } else if (distance > 0.0f) {
                    obj->segment.unk20 += accel * dt;
                    if (obj->segment.unk20 > distance) {
                        obj->segment.unk20 = distance;
                    }
                }
                if (dx * dx + dz * dz < 256.0f) {
                    butterfly->state = BUTTERFLY_CIRCLING;
                }
            } else {
                butterfly->state = BUTTERFLY_RETURNING;
            }
            obj->segment.unk28 += 0.064f * dt;
            if (obj->segment.unk28 >= 1.0f) {
                obj->segment.unk28 -= 1.0f;
            }
            break;
        case BUTTERFLY_CIRCLING:
            if (butterfly->turnSpeed > 0x180) {
                butterfly->turnSpeed -= updateRate * 16;
                if (butterfly->turnSpeed < 0x180) {
                    butterfly->turnSpeed = 0x180;
                }
            }
            dx = obj->segment.trans.x_position - spawn->common.x;
            dz = obj->segment.trans.z_position - spawn->common.z;
            distance = spawn->radius * 2;
            distance *= distance;
            if (dx * dx + dz * dz > distance) {
                butterfly->state = BUTTERFLY_RETURNING_FAR;
            } else {
                if (butterfly->timer > updateRate) {
                    butterfly->timer -= updateRate;
                } else {
                    butterfly->timer = 0;
                    count = rl_hitPlayer(obj->segment.trans.x_position, 0.0f, obj->segment.trans.z_position, 150.0f, TRUE, players);
                    if (count == 0) {
                        butterfly->target = NULL;
                        butterfly->state = BUTTERFLY_RETURNING;
                    } else {
                        if (count > 1) {
                            count = mathRnd(1, count);
                        }
                        count--;
                        butterfly->target = players[count];
                        butterfly->timer = 240;
                    }
                }
                if (butterfly->state == BUTTERFLY_CIRCLING) {
                    dx = obj->segment.trans.x_position - butterfly->target->unk4C->unkC;
                    dz = obj->segment.trans.z_position - butterfly->target->unk4C->unk14;
                    if (dx * dx + dz * dz > 22500.0f) {
                        butterfly->state = BUTTERFLY_CHASING;
                    } else {
                        // Change direction now and then.
                        if (mathRnd(0, 100) > 98) {
                            butterfly->turnSpeed = -butterfly->turnSpeed;
                        }
                        obj->segment.trans.rotation.x += updateRate * butterfly->turnSpeed;
                        if (obj->segment.trans.y_position > butterfly->target->unk4C->unk10 + 40.0f) {
                            butterfly->rising = FALSE;
                        } else if (obj->segment.trans.y_position < butterfly->target->unk4C->unk10) {
                            butterfly->rising = TRUE;
                        }
                        if (butterfly->rising) {
                            obj->segment.unk20 += accel * dt;
                        } else {
                            obj->segment.unk20 -= accel * dt;
                        }
                        obj->segment.trans.rotation.x += butterfly->turnSpeed;
                    }
                }
            }
            obj->segment.unk28 += 0.064f * dt;
            if (obj->segment.unk28 >= 1.0f) {
                obj->segment.unk28 -= 1.0f;
            }
            break;
        case BUTTERFLY_DYING:
            obj->unk84 = TRUE;
            rl_partUpdateTriggers(obj, updateRate);
            butterfly->dyingScale += 0.2f * dt;
            butterfly->brightness -= updateRate * 24;
            if (butterfly->brightness < 72) {
                butterfly->brightness = 72;
                butterfly->opacity -= updateRate * 32;
                if (butterfly->opacity <= 0) {
                    butterfly->opacity = 0;
                    rl_objFreeObject(obj);
                }
            }
            break;
    }
    if (butterfly->state != BUTTERFLY_RESTING && butterfly->speed < maxSpeed) {
        butterfly->speed += 0.25f * dt;
        if (butterfly->speed > maxSpeed) {
            butterfly->speed = maxSpeed;
        }
    }
    if (butterfly->speed != 0.0f && butterfly->state != BUTTERFLY_DYING) {
        if (butterfly->state != BUTTERFLY_CIRCLING) {
            limit = 1.2f;
        } else {
            limit = 1.6f;
        }
        if (isLarge) {
            limit *= 1.6f;
        }
        if (obj->segment.unk20 < -limit) {
            obj->segment.unk20 = -limit;
        }
        if (obj->segment.unk20 > limit) {
            obj->segment.unk20 = limit;
        }
        if (butterfly->speed != 0.0f) {
            obj->segment.unk1C = Sinf(obj->segment.trans.rotation.x) * -butterfly->speed;
            obj->segment.unk24 = Cosf(obj->segment.trans.rotation.x) * -butterfly->speed;
            rl_objMoveXYZ(obj, obj->segment.unk1C, obj->segment.unk20, obj->segment.unk24);
        }
    }

    // Flap the wings in the vertices that are not on screen.
    butterfly->vertexSet = 1 - butterfly->vertexSet;
    vertices = &butterfly->vertices[butterfly->vertexSet * BUTTERFLY_NUM_VERTICES];
    if (!isLarge) {
        flapScale = 32768.0f;
    } else {
        flapScale = 65536.0f;
    }
    wingX = Sinf(obj->segment.unk28 * flapScale) * 64.0f;
    wingY = Cosf(obj->segment.unk28 * flapScale) * 64.0f;
    if (wingX < 0) {
        wingX = -wingX;
    }
    if (!isLarge && wingY < 0) {
        wingY = -wingY;
    }
    vertices[0].x = -wingX;
    vertices[0].y = wingY;
    vertices[1].x = -wingX;
    vertices[1].y = wingY;
    vertices[4].x = wingX;
    vertices[4].y = wingY;
    vertices[5].x = wingX;
    vertices[5].y = wingY;
}

Object *butterflyFindTarget(f32 x, f32 y, f32 z, f32 radius, s32 ignoreY) {
    s32 i;
    s32 count;
    Object **objects;
    Object *obj;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;

    objects = objGetObjList(&i, &count);
    while (i < count) {
        obj = objects[i++];
        if (obj->behaviorId == BEHAVIOR_BUTTERFLY_TARGET) {
            dx = obj->segment.trans.x_position - x;
            dz = obj->segment.trans.z_position - z;
            if (!ignoreY) {
                dy = obj->segment.trans.y_position - y;
                distance = sqrtf(dx * dx + dy * dy + dz * dz);
            } else {
                distance = sqrtf(dx * dx + dz * dz);
            }
            if (distance < radius) {
                return obj;
            }
        }
    }
    return NULL;
}
