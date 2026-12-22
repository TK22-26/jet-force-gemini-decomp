// RunLink resolves these imports on load. Keep the original header prototypes.
#define objGetObjList rl_objGetObjList
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define sqrtf rl_sqrtf
#define Arctanf rl_Arctanf
#define splinePos rl_splinePos
#define lobbycamGetFocalPoint rl_lobbycamGetFocalPoint

#include "common.h"
#include "math/math.h"
#include "memory.h"
#include "objects.h"
#include "staticcamera.h"

#define SPLINE_SET_COUNT 8
#define SPLINE_PATH_COUNT 31
#define SPLINE_NODE_COUNT 256
#define SPLINE_LINK_COUNT 3
#define SPLINE_PATH_NONE 0xFF
#define SPLINE_NODE_BEHAVIOR 0x12

struct SplineNode;

/* The level entry supplies node numbers. splinecamMakeSpline replaces them with pointers. */
typedef union SplineNodeRef {
    s32 id;
    struct SplineNode *node;
} SplineNodeRef;

/* Size: 0xC bytes */
typedef struct SplineLink {
    /* 0x0 */ u8 path;
    /* 0x1 */ u8 isStart;
    /* 0x2 */ u8 isEnd;
    /* 0x4 */ SplineNodeRef prev;
    /* 0x8 */ SplineNodeRef next;
} SplineLink;

typedef struct SplineNode {
    /* 0x00 */ u8 set;
    /* 0x01 */ u8 id;
    /* 0x02 */ s16 radius;
    /* 0x04 */ f32 reach; // Distance the camera may follow the player away from the path
    /* 0x08 */ Vec3f playerPos;
    /* 0x14 */ Vec3f cameraPos;
    /* 0x20 */ Vec3f cameraRot;
    /* 0x2C */ SplineLink links[SPLINE_LINK_COUNT];
} SplineNode;

typedef struct SplineNodeEntry {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ struct {
        u8 prev;
        u8 next;
        u8 pad2;
    } links[SPLINE_LINK_COUNT];
} SplineNodeEntry;

/* Size: 0x18 bytes */
typedef struct SplinePoint {
    /* 0x00 */ SplineNode *node;
    /* 0x04 */ f32 t;
    /* 0x08 */ f32 x;
    /* 0x0C */ f32 y;
    /* 0x10 */ f32 z;
    /* 0x14 */ f32 distSq;
} SplinePoint;

/* Size: 0x38 bytes */
typedef struct SplineSearch {
    /* 0x00 */ SplinePoint points[2];
    /* 0x30 */ f32 step;
    /* 0x34 */ s32 path;
} SplineSearch;

/* Position along a path. The player keeps one for each of the two nearest paths. */
typedef struct SplineState {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 path;
    /* 0x04 */ SplinePoint point;
    /* 0x1C */ f32 blend;
} SplineState;

/* Focal point handed over by the character control. */
typedef struct CameraFocus {
    /* 0x00 */ Vec3s rotation;
    /* 0x06 */ s16 flags;
    /* 0x08 */ Vec3f position;
    /* 0x14 */ Vec3f offset;
} CameraFocus;

SplineNode *gSplines[SPLINE_SET_COUNT][SPLINE_PATH_COUNT];

f32 splinePos(f32 p0, f32 p1, f32 p2, f32 p3, f32 t);

// These exported functions are also called through the import table.
extern void rl_splinecamFree(void);
extern SplineNode *rl_splinecamSplineHead(s32 set, s32 path);
extern void rl_splinecamPlayerPos(SplineNode *node, s32 path, f32 t, f32 *x, f32 *y, f32 *z);

Object *splinecamFindNextNodeObject(s32 set, s32 *index, s32 last, Object **objects, SplineNode **node);

void splinecamSetup(void) {
    rl_splinecamFree();
}

void splinecamFree(void) {
    s32 i;
    s32 j;

    for (i = 0; i < SPLINE_SET_COUNT; i++) {
        for (j = 0; j < SPLINE_PATH_COUNT; j++) {
            gSplines[i][j] = NULL;
        }
    }
}

SplineNode *splinecamSplineHead(s32 set, s32 path) {
    if (set < 0 || set >= SPLINE_SET_COUNT) {
        return NULL;
    }
    if (path < 0 || path >= SPLINE_PATH_COUNT) {
        return NULL;
    }
    return gSplines[set][path];
}

void splinecamMakeSpline(s32 set) {
    s32 i;
    s32 j;
    s32 index;
    s32 first;
    s32 last;
    s32 maxId;
    Object **objects;
    SplineNode **nodes;
    SplineNodeEntry *entry;
    SplineNode *node;
    SplineNode *cur;

    objects = objGetObjList(&first, &last);
    nodes = (SplineNode **) mmAlloc(SPLINE_NODE_COUNT * sizeof(SplineNode *), 0x7F7F7FFF);
    for (i = 0; i < SPLINE_NODE_COUNT; i++) { nodes[i] = NULL; }
    index = first;
    maxId = -1;
    while (splinecamFindNextNodeObject(set, &index, last, objects, &node)) {
        if (node->id != 0xFF && nodes[node->id] == NULL) {
            entry = (SplineNodeEntry *) objects[index - 1]->segment.unk3C;
            node->links[0].prev.id = entry->links[0].prev;
            node->links[0].next.id = entry->links[0].next;
            node->links[1].prev.id = entry->links[1].prev;
            node->links[1].next.id = entry->links[1].next;
            node->links[2].prev.id = entry->links[2].prev;
            node->links[2].next.id = entry->links[2].next;
            nodes[node->id] = node;
            if (maxId < node->id) {
                maxId = node->id;
            }
        } else {
            node->links[0].path = SPLINE_PATH_NONE;
            node->links[1].path = SPLINE_PATH_NONE;
            node->links[2].path = SPLINE_PATH_NONE;
        }
    }
    for (i = 0; i < SPLINE_PATH_COUNT; i++) { gSplines[set][i] = NULL; }
    if (maxId >= 0) {
        for (i = 0; i <= maxId; i++) {
            cur = nodes[i];
            if (cur != NULL) {
                for (j = 0; j < SPLINE_LINK_COUNT; j++) {
                    if (cur->links[j].path != SPLINE_PATH_NONE) {
                        cur->links[j].prev.node = nodes[cur->links[j].prev.id];
                        if (cur->links[j].prev.node == NULL) {
                            cur->links[j].prev.node = cur;
                        } else if (cur->links[j].prev.node->links[0].path != cur->links[j].path &&
                                   cur->links[j].prev.node->links[1].path != cur->links[j].path &&
                                   cur->links[j].prev.node->links[2].path != cur->links[j].path) {
                            cur->links[j].prev.node = cur;
                        }
                        cur->links[j].next.node = nodes[cur->links[j].next.id];
                        if (cur->links[j].next.node == NULL) {
                            cur->links[j].next.node = cur;
                        } else if (cur->links[j].next.node->links[0].path != cur->links[j].path &&
                                   cur->links[j].next.node->links[1].path != cur->links[j].path &&
                                   cur->links[j].next.node->links[2].path != cur->links[j].path) {
                            cur->links[j].next.node = cur;
                        }
                        if (gSplines[set][cur->links[j].path] == NULL) {
                            gSplines[set][cur->links[j].path] = cur;
                        }
                        if (cur->links[j].isStart && cur->links[j].prev.node != NULL) {
                            gSplines[set][cur->links[j].path] = cur->links[j].prev.node;
                        }
                    }
                }
            }
        }
    }
    mmFree(nodes);
}

s32 splinecamGetNearestNode(s32 set, f32 x, f32 y, f32 z, SplineNode **outNode, f32 *outT) {
    s32 index;
    s32 last;
    Object **objects;
    Object *obj;
    SplineNode *node;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 best;
    s32 nearestPath;
    s32 path;
    s32 i;
    SplineNode *nearest;
    SplineNode *from;
    SplineNode *to;

    nearestPath = SPLINE_PATH_NONE;
    if (rl_splinecamSplineHead(set, 0) == NULL) {
        *outNode = NULL;
        *outT = 0.0f;
    } else {
        nearest = NULL;
        best = 0.0f;
        objects = objGetObjList(&index, &last);
        for (; index < last; index++) {
            obj = objects[index];
            if (obj->behaviorId == SPLINE_NODE_BEHAVIOR) {
                node = (SplineNode *) obj->racer;
                dx = x - node->playerPos.x;
                dy = y - node->playerPos.y;
                dz = z - node->playerPos.z;
                if (nearest == NULL || dx * dx + dy * dy + dz * dz < best) {
                    best = dx * dx + dy * dy + dz * dz;
                    nearest = node;
                }
            }
        }
        best = 0.0f;
        *outT = -1.0f;
        for (i = 0; i < SPLINE_LINK_COUNT * 2; i++) {
            path = nearest->links[i >> 1].path;
            if (i & 1) {
                from = nearest->links[i >> 1].prev.node;
                to = nearest;
            } else {
                from = nearest;
                to = nearest->links[i >> 1].next.node;
            }
            if (path != SPLINE_PATH_NONE && from != NULL && from != to) {
                for (index = 0; index < 16; index++) {
                    rl_splinecamPlayerPos(from, path, (f32) index / 16, &dx, &dy, &dz);
                    dx -= x;
                    dy -= y;
                    dz -= z;
                    dist = dx * dx + dy * dy + dz * dz;
                    if (*outT < 0.0f || dist < best) {
                        best = dist;
                        *outNode = from;
                        nearestPath = path;
                        *outT = (f32) index / 16;
                    }
                }
            }
        }
    }
    return nearestPath;
}

SplineNode *splinecamGetPrevNode(SplineNode *node, s32 path) {
    if (path == node->links[0].path) {
        return node->links[0].prev.node;
    }
    if (path == node->links[1].path) {
        return node->links[1].prev.node;
    }
    if (path == node->links[2].path) {
        return node->links[2].prev.node;
    }
    return NULL;
}

SplineNode *splinecamGetNextNode(SplineNode *node, s32 path) {
    if (path == node->links[0].path) {
        return node->links[0].next.node;
    }
    if (path == node->links[1].path) {
        return node->links[1].next.node;
    }
    if (path == node->links[2].path) {
        return node->links[2].next.node;
    }
    return NULL;
}

s32 splinecamIsPathStart(SplineNode *node, s32 path) {
    if (path == node->links[0].path) {
        return node->links[0].isStart;
    }
    if (path == node->links[1].path) {
        return node->links[1].isStart;
    }
    if (path == node->links[2].path) {
        return node->links[2].isStart;
    }
    return FALSE;
}

s32 splinecamIsPathEnd(SplineNode *node, s32 path) {
    if (path == node->links[0].path) {
        return node->links[0].isEnd;
    }
    if (path == node->links[1].path) {
        return node->links[1].isEnd;
    }
    if (path == node->links[2].path) {
        return node->links[2].isEnd;
    }
    return FALSE;
}

SplineNode *splinecamFindNodeInRadius(SplineNode *node, s32 path, f32 x, f32 y, f32 z, f32 *blend) {
    s32 i;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distSq;
    f32 best;
    f32 radius;
    f32 bestRadius;
    SplineNode *nearest;

    i = 0;
    nearest = NULL;
    best = -1.0f;
    while (node != NULL && i < 2) {
        if (node->radius != 0) {
            radius = node->radius;
            dx = x - node->playerPos.x;
            dy = y - node->playerPos.y;
            dz = z - node->playerPos.z;
            distSq = dx * dx + dy * dy + dz * dz;
            if (distSq < radius * radius && (nearest == NULL || distSq < best)) {
                nearest = node;
                best = distSq;
                bestRadius = radius;
            }
        }
        node = splinecamGetNextNode(node, path);
        i++;
    }
    if (nearest != NULL) {
        *blend = sqrtf(best) / bestRadius;
    }
    return nearest;
}

void splinecamAdvanceAlongPath(SplineNode **node, s32 path, f32 *t, f32 delta) {
    SplineNode *prev;
    SplineNode *cur;
    SplineNode *next;
    SplineNode *after;

    *t += delta;
    cur = *node;
    if (*t > 1.0f) {
        next = splinecamGetNextNode(cur, path);
        after = splinecamGetNextNode(next, path);
        if (next == after || splinecamIsPathEnd(next, path)) {
            *t = 1.0f;
        } else {
            *t -= 1.0f;
            *node = next;
        }
    } else if (*t < 0.0f) {
        prev = splinecamGetPrevNode(cur, path);
        if (prev == cur || splinecamIsPathStart(cur, path)) {
            *t = 0.0f;
        } else {
            *t += 1.0f;
            *node = prev;
        }
    }
}

f32 splinecamPathPointDistSq(SplineNode *node, s32 path, f32 t, f32 x, f32 y, f32 z, f32 *outX, f32 *outY,
                                     f32 *outZ) {
    f32 dx;
    f32 dy;
    f32 dz;

    rl_splinecamPlayerPos(node, path, t, outX, outY, outZ);
    dx = *outX - x;
    dy = *outY - y;
    dz = *outZ - z;
    return dx * dx + dy * dy + dz * dz;
}

void splinecamRefineClosestPoint(SplineSearch *search, f32 x, f32 y, f32 z) {
    f32 t;
    f32 distSq;
    f32 pointX;
    f32 pointY;
    f32 pointZ;
    SplineNode *node;

    search->points[0].distSq =
        splinecamPathPointDistSq(search->points[0].node, search->path, search->points[0].t, x, y, z,
                                         &search->points[0].x, &search->points[0].y, &search->points[0].z);
    search->points[1].distSq =
        splinecamPathPointDistSq(search->points[1].node, search->path, search->points[1].t, x, y, z,
                                         &search->points[1].x, &search->points[1].y, &search->points[1].z);
    while (search->step > 0.0025f) {
        search->step *= 0.5f;
        node = search->points[0].node;
        t = search->points[0].t;
        splinecamAdvanceAlongPath(&node, search->path, &t, search->step);
        distSq = splinecamPathPointDistSq(node, search->path, t, x, y, z, &pointX, &pointY, &pointZ);
        if (search->points[0].distSq < search->points[1].distSq) {
            search->points[1].node = node;
            search->points[1].t = t;
            search->points[1].x = pointX;
            search->points[1].y = pointY;
            search->points[1].z = pointZ;
            search->points[1].distSq = distSq;
        } else {
            search->points[0].node = node;
            search->points[0].t = t;
            search->points[0].x = pointX;
            search->points[0].y = pointY;
            search->points[0].z = pointZ;
            search->points[0].distSq = distSq;
        }
    }
}

void splinecamMovementCheck(SplineState *state, SplineState *nextState, f32 x, f32 y, f32 z) {
    s32 i;
    s32 j;
    s32 count;
    SplineNode *node;
    SplinePoint *point;
    SplineSearch searches[3];
    SplineSearch *sorted[3];
    SplineSearch *search;
    f32 dist;
    f32 nextDist;

    searches[0].points[0].node = state->point.node;
    searches[0].points[0].t = state->point.t;
    splinecamAdvanceAlongPath(&searches[0].points[0].node, state->path, &searches[0].points[0].t, -0.08f);
    searches[0].points[1].node = searches[0].points[0].node;
    searches[0].points[1].t = searches[0].points[0].t;
    splinecamAdvanceAlongPath(&searches[0].points[1].node, state->path, &searches[0].points[1].t, 0.16f);
    searches[0].step = 0.16f;
    searches[0].path = state->path;
    splinecamRefineClosestPoint(&searches[0], x, y, z);
    sorted[0] = &searches[0];
    count = 1;
    node = splinecamFindNodeInRadius(state->point.node, state->path, state->point.x, state->point.y,
                                            state->point.z, &state->blend);
    if (node != NULL) {
        sorted[1] = &searches[1];
        sorted[2] = &searches[2];
        for (j = 0; j < SPLINE_LINK_COUNT; j++) {
            if (node->links[j].path != SPLINE_PATH_NONE && state->path != node->links[j].path) {
                search = &searches[count];
                search->points[0].node = node;
                search->points[0].t = 0.0f;
                splinecamAdvanceAlongPath(&search->points[0].node, node->links[j].path, &search->points[0].t,
                                                 -0.75f);
                search->points[1].node = node;
                search->points[1].t = 0.0f;
                splinecamAdvanceAlongPath(&search->points[1].node, node->links[j].path, &search->points[1].t,
                                                 0.75f);
                search->step = 1.5f;
                search->path = node->links[j].path;
                splinecamRefineClosestPoint(search, x, y, z);
                count++;
            }
        }
        for (j = count - 1; j > 0; j--) {
            for (i = 0; i < j; i++) {
                dist = sorted[i]->points[1].distSq;
                if (sorted[i]->points[0].distSq < dist) {
                    dist = sorted[i]->points[0].distSq;
                }
                nextDist = sorted[i + 1]->points[1].distSq;
                if (sorted[i + 1]->points[0].distSq < nextDist) {
                    nextDist = sorted[i + 1]->points[0].distSq;
                }
                if (nextDist < dist) {
                    search = sorted[i];
                    sorted[i] = sorted[i + 1];
                    sorted[i + 1] = search;
                }
            }
        }
    }
    nextState->path = SPLINE_PATH_NONE;
    for (j = 0; j < count && j < 2; j++) {
        point = &sorted[j]->points[0];
        state->path = ((SplineSearch *) point)->path;
        if (sorted[j]->points[1].distSq < sorted[j]->points[0].distSq) {
            point = &sorted[j]->points[1];
        }
        state->point.node = point->node;
        state->point.t = point->t;
        state->point.x = point->x;
        state->point.y = point->y;
        state->point.z = point->z;
        state->point.distSq = point->distSq;
        state = nextState;
    }
}

/* Unwraps the four angles so that each is within half a turn of the one before it. */
void splinecamUnwrapAngles(f32 a, f32 b, f32 c, f32 d, f32 *angles) {
    s32 i;
    s32 j;
    f32 diff;

    angles[0] = a;
    angles[1] = b;
    angles[2] = c;
    angles[3] = d;
    for (i = 0; i < 3; i++) {
        diff = angles[i + 1] - angles[i];
        if (diff >= 32768.0f) {
            for (j = i + 1; j < 4; j++) {
                angles[j] -= 65536.0f;
            }
        } else if (diff < -32768.0f) {
            for (j = i + 1; j < 4; j++) {
                angles[j] += 65536.0f;
            }
        }
    }
}

s32 splinecamGetControlNodes(SplineNode *node, s32 path, SplineNode **p0, SplineNode **p1, SplineNode **p2,
                                     SplineNode **p3) {
    s32 i;

    *p0 = NULL;
    *p1 = node;
    *p2 = NULL;
    *p3 = NULL;
    for (i = 0; i < SPLINE_LINK_COUNT; i++) {
        if (path == node->links[i].path) {
            *p0 = node->links[i].prev.node;
            *p2 = node->links[i].next.node;
        }
    }
    for (i = 0; i < SPLINE_LINK_COUNT; i++) {
        if (path == (*p2)->links[i].path) {
            *p3 = (*p2)->links[i].next.node;
        }
    }
    if (*p0 != NULL && *p1 != NULL && *p2 != NULL && *p3 != NULL) {
        return TRUE;
    }
    return FALSE;
}

void splinecamPlayerPos(SplineNode *node, s32 path, f32 t, f32 *x, f32 *y, f32 *z) {
    SplineNode *p0;
    SplineNode *p1;
    SplineNode *p2;
    SplineNode *p3;

    if (splinecamGetControlNodes(node, path, &p0, &p1, &p2, &p3)) {
        *x = splinePos(p0->playerPos.x, p1->playerPos.x, p2->playerPos.x, p3->playerPos.x, t);
        *y = splinePos(p0->playerPos.y, p1->playerPos.y, p2->playerPos.y, p3->playerPos.y, t);
        *z = splinePos(p0->playerPos.z, p1->playerPos.z, p2->playerPos.z, p3->playerPos.z, t);
    }
}

void splinecamCameraPos(SplineState *state, SplineState *nextState, CameraFocus *focus, f32 *x, f32 *y, f32 *z,
                        s16 *rotX, s16 *rotY, s16 *rotZ) {
    s32 i;
    s32 count;
    s32 rotCount;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 reach;
    f32 dist;
    f32 weight;
    f32 total;
    f32 posX[2];
    f32 posY[2];
    f32 posZ[2];
    f32 angleX[2];
    f32 angleY[2];
    f32 angleZ[2];
    f32 angles[4];
    SplineNode *p0;
    SplineNode *p1;
    SplineNode *p2;
    SplineNode *p3;
    SplineNode *next;
    SplineState *cur;

    i = 0;
    count = 0;
    rotCount = 0;
    cur = state;
    do {
        if (cur->path != SPLINE_PATH_NONE &&
            splinecamGetControlNodes(cur->point.node, cur->path, &p0, &p1, &p2, &p3)) {
            posX[count] = splinePos(p0->cameraPos.x, p1->cameraPos.x, p2->cameraPos.x, p3->cameraPos.x, cur->point.t);
            posY[count] = splinePos(p0->cameraPos.y, p1->cameraPos.y, p2->cameraPos.y, p3->cameraPos.y, cur->point.t);
            posZ[count] = splinePos(p0->cameraPos.z, p1->cameraPos.z, p2->cameraPos.z, p3->cameraPos.z, cur->point.t);
            reach = cur->point.node->reach;
            next = splinecamGetNextNode(cur->point.node, cur->path);
            if (next != NULL) {
                reach += (next->reach - reach) * cur->point.t;
            }
            if (reach > 0.0f) {
                dist = cur->point.distSq;
                dx = focus->position.x - cur->point.x;
                dy = focus->position.y - cur->point.y;
                dz = focus->position.z - cur->point.z;
                if (reach * reach < dist) {
                    dist = reach / sqrtf(dist);
                    dx *= dist;
                    dy *= dist;
                    dz *= dist;
                }
                posX[count] += dx;
                posY[count] += dy;
                posZ[count] += dz;
            }
            count++;
            if (focus->flags >= 2) {
                splinecamUnwrapAngles(p0->cameraRot.x, p1->cameraRot.x, p2->cameraRot.x, p3->cameraRot.x,
                                                 angles);
                angleX[rotCount] = splinePos(angles[0], angles[1], angles[2], angles[3], cur->point.t);
                splinecamUnwrapAngles(p0->cameraRot.y, p1->cameraRot.y, p2->cameraRot.y, p3->cameraRot.y,
                                                 angles);
                angleY[rotCount] = splinePos(angles[0], angles[1], angles[2], angles[3], cur->point.t);
                splinecamUnwrapAngles(p0->cameraRot.z, p1->cameraRot.z, p2->cameraRot.z, p3->cameraRot.z,
                                                 angles);
                angleZ[rotCount] = splinePos(angles[0], angles[1], angles[2], angles[3], cur->point.t);
                rotCount++;
            }
        }
        cur = nextState;
        i++;
    } while (i < 2);
    if (count > 0) {
        if (count >= 2) {
            weight = 1.0f - state->blend;
            total = 1.0f / (1.0f + weight);
            posX[0] = (posX[0] + posX[1] * weight) * total;
            posY[0] = (posY[0] + posY[1] * weight) * total;
            posZ[0] = (posZ[0] + posZ[1] * weight) * total;
        }
        *x = posX[0];
        *y = posY[0];
        *z = posZ[0];
        if (rotCount > 0) {
            if (rotCount >= 2) {
                angleX[0] = (angleX[0] + angleX[1] * weight) * total;
                angleY[0] = (angleY[0] + angleY[1] * weight) * total;
                angleZ[0] = (angleZ[0] + angleZ[1] * weight) * total;
            }
            *rotX = angleX[0];
            *rotY = angleY[0];
            *rotZ = angleZ[0];
        } else {
            lobbycamGetFocalPoint((Camera *) focus, &dx, &dy, &dz);
            dx = *x - dx;
            dy = *y - dy;
            dz = *z - dz;
            dist = sqrtf(dx * dx + dz * dz);
            *rotX = 0x8000 - Arctanf(dx, dz);
            *rotY = Arctanf(dy, dist);
            *rotZ = 0;
        }
    }
}

/* Steps through the object list to the next node of a spline set. */
Object *splinecamFindNextNodeObject(s32 set, s32 *index, s32 last, Object **objects, SplineNode **node) {
    Object *found;
    SplineNode *data;

    data = NULL;
    found = NULL;
    while (found == NULL && *index < last) {
        if (objects[*index]->behaviorId == SPLINE_NODE_BEHAVIOR) {
            data = (SplineNode *) objects[*index]->racer;
            if (set == data->set) {
                found = objects[*index];
                *node = data;
            }
        }
        (*index)++;
    }
    return found;
}
