// RunLink resolves these imports at load time.
#define objGetPlayerNo rl_objGetPlayerNo
#define objTvTimes rl_objTvTimes
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define Arctanf rl_Arctanf
#define mathDiffAngle rl_mathDiffAngle
#define mathRnd rl_mathRnd
#define bzero rl_bzero

#include "common.h"
#undef sqrtf
#define sqrtf rl_sqrtf
#include "math/math.h"
#include "memory.h"
#include "objects.h"

#define SMART_HIDE_COUNT 64
#define SMART_PATH_COUNT 32
#define SMART_PATH_POINTS 20
#define SMART_VISIT_COUNT 64
#define SMART_CACHE_COUNT 4

#define REGION_BLOCKS_SHOTS 1
#define REGION_SETS_MISSION 2
#define REGION_NO_COVER 4
#define REGION_FROM_OBJECT 8
#define REGION_SOLID 0x10

typedef struct FormationSquadron {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ u16 flags;
    /* 0x2A */ u8 pad2A[2];
    /* 0x2C */ u16 objectId;
    /* 0x2E */ u8 pad2E[9];
    /* 0x37 */ u8 smartTimer;
    /* 0x38 */ u8 evenState;
    /* 0x39 */ u8 oddState;
    /* 0x3A */ u8 pad3A[0x1E];
    /* 0x58 */ Object *leader;
    /* 0x5C */ u8 pad5C[8];
    /* 0x64 */ u8 id;
    /* 0x65 */ u8 pad65[0x15];
    /* 0x7A */ s8 region;
} FormationSquadron;

typedef struct SmartBrain {
    /* 0x00 */ u8 state;
    /* 0x01 */ u8 delay;
    /* 0x02 */ u8 stuckCount;
    /* 0x03 */ u32 pad3 : 5;
    /* 0x03 */ u32 arrived : 1;
    /* 0x03 */ u32 recalculate : 1;
    /* 0x03 */ u32 pad3Low : 1;
    /* 0x04 */ s32 source;
    /* 0x08 */ s16 lastX, lastZ;
    /* 0x0C */ s16 goalX, goalZ;
    /* 0x10 */ s16 hideX, hideZ;
    /* 0x14 */ s16 stepX, stepZ;
    /* 0x18 */ u32 range;
    /* 0x1C */ u8 pad1C[4];
} SmartBrain;

typedef struct FormationSquaddie {
    /* 0x00 */ u32 pad0_27 : 5;
    /* 0x00 */ u32 b0_26 : 1;
    /* 0x00 */ u32 pad0_12 : 14;
    /* 0x02 */ u32 b2_3 : 1;
    /* 0x02 */ u32 pad0_4 : 7;
    /* 0x03 */ u32 b3_3 : 1;
    /* 0x03 */ u32 pad0_0 : 3;
    /* 0x04 */ u32 pad4_17 : 15;
    /* 0x05 */ u32 alerted : 1;
    /* 0x06 */ u32 pad4_1 : 15;
    /* 0x07 */ u32 b7_0 : 1;
    /* 0x08 */ u8 pad8[0xD];
    /* 0x15 */ u8 index;
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 pad19;
    /* 0x1A */ u8 mission;
    /* 0x1B */ u8 pad1B[9];
    /* 0x24 */ Object *squad;
    /* 0x28 */ Object *next;
    /* 0x2C */ u8 pad2C[0xC];
    /* 0x38 */ Vec3f target;
    /* 0x44 */ u8 pad44[0x20];
    /* 0x64 */ Object *targetObj;
    /* 0x68 */ u8 pad68[0x48];
    /* 0xB0 */ SmartBrain *brain;
} FormationSquaddie;

typedef struct {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ u32 pad24_10 : 22;
    /* 0x26 */ u32 b26_1 : 1;
    /* 0x27 */ u32 pad24_5 : 4;
    /* 0x27 */ u32 b27_4 : 1;
    /* 0x27 */ u32 pad24_0 : 4;
    /* 0x28 */ u8 pad28[6];
    /* 0x2E */ u8 smartTimer;
} SquadPieces;

typedef struct {
    s16 x, z;
} SquadRegionPoint;

typedef struct SquadRegion {
    /* 0x00 */ SquadRegionPoint *points;
    /* 0x04 */ u32 count;
    /* 0x08 */ u8 pad8[8];
    /* 0x10 */ struct SquadRegion *next;
    /* 0x14 */ u32 flags;
    /* 0x18 */ u8 pad18[8];
    /* 0x20 */ Object *attachment;
    /* 0x24 */ u8 pad24[4];
    /* 0x28 */ u8 missionArgs[3];
} SquadRegion;

typedef struct {
    s16 x, z;
    u8 vertex, prev, next, region, atVertex;
} SquadRegionHit;

// A spot next to a wall corner (x, z) that is hidden from the target, and the point to step out to.
typedef struct {
    /* 0x00 */ s16 x, z;
    /* 0x04 */ s16 outX, outZ;
    /* 0x08 */ u32 distance;
    /* 0x0C */ s32 source;
    /* 0x10 */ s32 owner;
} SmartHide;

typedef struct {
    /* 0x00 */ s16 x[SMART_PATH_POINTS];
    /* 0x28 */ s16 z[SMART_PATH_POINTS];
    /* 0x50 */ u8 vertex[SMART_PATH_POINTS];
    /* 0x64 */ u8 region[SMART_PATH_POINTS];
    /* 0x78 */ u16 last : 8;
    /* 0x79 */ u16 generation : 6;
    /* 0x79 */ u16 state : 2;
    /* 0x7C */ f32 length;
    /* 0x80 */ u32 distance;
} SmartPath;

typedef struct {
    /* 0x00 */ s16 x, z;
    /* 0x04 */ u32 distance;
} SmartVisit;

typedef struct {
    /* 0x00 */ Object *target;
    /* 0x04 */ s16 x, z;
    /* 0x08 */ SmartHide *hides;
    /* 0x0C */ s8 timer;
    /* 0x0D */ s8 avoidTarget;
    /* 0x0E */ s8 count;
} SmartHideCache;

typedef struct {
    /* 0x000 */ u8 pad0[0x100];
    /* 0x100 */ Vec3f right;
    /* 0x10C */ Vec3f left;
} SmartObjectEdge;

extern s32 rl_iDeltaTime;
Object *objGetPlayerNo(s32);
Object **rl_squadsGetSquadronList(s32 *);
s32 rl_IsPointInRegion(f32, f32, SquadRegion *);
s32 rl_GetRegionIndex(SquadRegion *);
SquadRegion *rl_GetRegion(s32);
s32 rl_DoesLineCrossRegion(f32, f32, f32, f32, SquadRegion *, SquadRegionHit *, s32, u8);
s32 rl_DoLinesIntersect(s32, s32, s32, s32, s32, s32, s32, s32, s16 *, s16 *);
SquadPieces *rl_GetBaddyData(Object *);
s32 rl_WhichRegionIsPointIn(s16, s16);
int rl_DoesSquaddieWantToFire(f32, f32, s16);
f32 rl_GetRangeSquared2D(f32, f32, f32, f32);
s32 rl_TryToSetMission(s32, s32, u8, u8, u8);
void rl_FindBestPathInRegion(Object *, s16, s16, s16, s16);

s32 gSmartHideCount = 0;

const char D_overlay_155_00000010[] = "Valid XZ is also outside (%s,%d,%d)\n";

SmartPath gSmartPaths[SMART_PATH_COUNT];
SmartHide *gSmartHides;
s16 gSmartGoalX;
s16 gSmartGoalZ;
SmartPath *gSmartNextPath;
s32 gSmartGeneration;
SmartVisit gSmartVisits[SMART_VISIT_COUNT];
s32 gSmartPathsFull;
s16 gSmartPlayerX;
s16 gSmartPlayerZ;
s16 gSmartValidPlayerX;
s16 gSmartValidPlayerZ;
Object *gSmartObject;
FormationSquaddie *gSmartSquaddie;
Object *gSmartSquadObject;
FormationSquadron *gSmartSquadron;
SmartBrain *gSmartBrain;
SquadRegion *gSmartRegion;
SmartHide *gSmartHide;
s32 gSmartId;
s32 gSmartAvoidTarget;
s16 gSmartTargetAngle;
s32 gSmartUnused;
SmartHideCache gSmartHideCaches[SMART_CACHE_COUNT];
SquadPieces *gSmartPieces;

void _AutoInit00155(void) {
    Object *player = objGetPlayerNo(0);

    gSmartPlayerX = player->segment.trans.x_position;
    gSmartPlayerZ = player->segment.trans.z_position;
}

void _AutoExit00155(void) {
    SmartHideCache *cache = gSmartHideCaches;
    s32 i = SMART_CACHE_COUNT;

    while (i--) {
        if (cache->hides != NULL) {
            mmFree(cache->hides);
        }
        cache++;
    }
}

void smartAddHide(s16 x, s16 z, s16 outX, s16 outZ, s32 source, u32 distance) {
    SmartHide *hide;
    SmartHide *entry;
    u32 furthest;
    s32 i;

    i = SMART_HIDE_COUNT;
    entry = gSmartHides;
    furthest = 0;
    if (gSmartHideCount < SMART_HIDE_COUNT) {
        hide = &gSmartHides[gSmartHideCount];
        gSmartHideCount++;
    } else {
        while (i--) {
            if (furthest < entry->distance) {
                furthest = entry->distance;
                hide = entry;
            }
            entry++;
        }
    }
    hide->x = x;
    hide->z = z;
    hide->outX = outX;
    hide->outZ = outZ;
    hide->distance = distance;
    hide->source = source;
    hide->owner = 0;
}

s32 smartIsPointClearInRegion(f32 x, f32 z, SquadRegion *region) {
    SquadRegion *child;

    if (!rl_IsPointInRegion(x, z, region)) {
        return FALSE;
    }
    region = region->next;
    child = region;
    while (child != NULL) {
        if ((child->flags & REGION_SOLID) && rl_IsPointInRegion(x, z, child)) {
            return FALSE;
        }
        child = child->next;
    }
    return TRUE;
}

void smartFindHideBehindObject(f32 x, f32 z, Object *obj, s32 regionIndex) {
    SmartObjectEdge *edge;
    f32 centreX;
    f32 centreZ;
    f32 dx;
    f32 dz;
    s16 angle;
    s16 hideX;
    s16 hideZ;
    s16 outX;
    s16 outZ;
    s16 side;
    f32 width;
    s32 diff;
    s32 i;

    edge = (SmartObjectEdge *) obj->unk5C;
    centreX = (edge->left.x + edge->right.x) * 0.5f;
    dx = edge->right.x - edge->left.x;
    centreZ = (edge->left.z + edge->right.z) * 0.5f;
    dz = edge->right.z - edge->left.z;
    width = sqrtf((dz * dz) + (dx * dx));
    dx = gSmartObject->unk4C->unk24 + 10.0f;
    angle = Arctanf(x - centreX, z - centreZ) - 0x8000;
    hideX = Sinf(angle) * (width * 0.5f + dx) + centreX;
    hideZ = Cosf(angle) * (width * 0.5f + dx) + centreZ;
    i = 2;
    if (smartIsPointClearInRegion(hideX, hideZ, gSmartRegion)) {
        while (i--) {
            side = (i ? -0x4000 : 0x4000) + angle;
            outX = Sinf(side) * width + hideX;
            outZ = Cosf(side) * width + hideZ;
            if (gSmartAvoidTarget) {
                diff = (s16) mathDiffAngle(gSmartTargetAngle,
                                     Arctanf(gSmartObject->segment.trans.z_position - hideZ,
                                             gSmartObject->segment.trans.x_position - hideX) - 0x8000);
                if ((diff >= 0 ? diff : -diff) < 0x2000) {
                    continue;
                }
            }
            smartAddHide(hideX, hideZ, outX, outZ, (regionIndex << 16) + i,
                                              ((hideX - x) * (hideX - x)) + ((hideZ - z) * (hideZ - z)));
            return;
        }
    }
}

void smartFindHidesAtRegionCorners(s16 x, s16 z, SquadRegion *region) {
    SquadRegionPoint *point;
    SquadRegionPoint *next;
    SquadRegionPoint *near;
    SquadRegionPoint *far;
    s32 i;
    s32 flipped;
    s32 valid;
    u32 distance;
    u32 nextDistance;
    u32 nearDistance;
    f32 length;
    f32 gap;
    s16 outX;
    s16 outZ;
    s16 hideX;
    s16 hideZ;
    s16 angle;
    s16 nextAngle;
    s16 side;
    s16 diff;
    f32 radius;
    s32 regionIndex;

    hideX = hideZ = 0;
    regionIndex = rl_GetRegionIndex(region);
    point = region->points;
    i = region->count;
    while (i--) {
        if (i) {
            next = point + 1;
        } else {
            next = region->points;
        }
        angle = Arctanf(z - point->z, x - point->x) - 0x8000;
        nextAngle = Arctanf(z - next->z, x - next->x) - 0x8000;
        distance = SQ(point->x - x) + SQ(point->z - z);
        nextDistance = SQ(next->x - x) + SQ(next->z - z);
        if ((s16) mathDiffAngle(angle, nextAngle) < -0x200) {
            if (distance < nextDistance) {
                nearDistance = distance;
                near = point;
                far = next;
                flipped = FALSE;
            } else {
                nearDistance = nextDistance;
                near = next;
                far = point;
                angle = nextAngle;
                flipped = TRUE;
            }
            nextAngle = Arctanf(near->z - far->z, near->x - far->x) - 0x8000;
            side = mathDiffAngle(nextAngle, angle) >> 1;
            radius = gSmartObject->unk4C->unk24 + 10.0f;
            length = radius / Sinf(side);
            if (flipped) {
                side = side + nextAngle - 0x8000;
            } else {
                side = side + nextAngle;
            }
            hideX = Cosf(side) * (length + radius) + near->x;
            hideZ = Sinf(side) * (length + radius) + near->z;
            if (smartIsPointClearInRegion(hideX, hideZ, gSmartRegion)) {
                hideX = Cosf(side) * length + near->x;
                valid = TRUE;
                hideZ = Sinf(side) * length + near->z;
                side = angle - mathDiffAngle(angle, side);
                outX = Cosf(side) * length + near->x;
                outZ = Sinf(side) * length + near->z;
                if (rl_DoesLineCrossRegion(hideX, hideZ, outX, outZ, gSmartRegion, NULL, -1, 0xFF) ||
                    !smartIsPointClearInRegion(outX, outZ, gSmartRegion)) {
                    valid = FALSE;
                } else if (gSmartAvoidTarget) {
                    diff = (s16) mathDiffAngle(gSmartTargetAngle,
                                         Arctanf(gSmartObject->segment.trans.z_position - hideZ,
                                                 gSmartObject->segment.trans.x_position - hideX) - 0x8000);
                    if ((diff >= 0 ? diff : -diff) < 0x2000) {
                        valid = FALSE;
                    }
                }
                if (valid) {
                    smartAddHide(hideX, hideZ, outX, outZ, (regionIndex << 16) + i, nearDistance);
                } else {
                    valid = TRUE;
                    if (flipped) {
                        side = -0x8000 - nextAngle;
                    } else {
                        side = -nextAngle;
                    }
                    outX = Sinf(side) * radius + near->x;
                    outZ = Cosf(side) * radius + near->z;
                    outX = hideX + ((outX - hideX) * 2);
                    outZ = hideZ + ((outZ - hideZ) * 2);
                    rl_DoLinesIntersect(x, z, near->x + ((near->x - x) * 4), near->z + ((near->z - z) * 4), hideX, hideZ,
                                        outX, outZ, &outX, &outZ);
                    side = Arctanf(outX - hideX, outZ - hideZ);
                    gap = sqrtf(SQ(outX - hideX) + SQ(outZ - hideZ));
                    outX = Sinf(side) * (gap + radius) + hideX;
                    outZ = Cosf(side) * (gap + radius) + hideZ;
                    if (rl_DoesLineCrossRegion(hideX, hideZ, outX, outZ, gSmartRegion, NULL, -1, 0xFF) ||
                        !smartIsPointClearInRegion(outX, outZ, gSmartRegion)) {
                        valid = FALSE;
                    } else if (gSmartAvoidTarget) {
                        diff = (s16) mathDiffAngle(gSmartTargetAngle,
                                             Arctanf(gSmartObject->segment.trans.z_position - hideZ,
                                                     gSmartObject->segment.trans.x_position - hideX) - 0x8000);
                        if ((diff >= 0 ? diff : -diff) < 0x2000) {
                            valid = FALSE;
                        }
                    }
                    if (valid) {
                        smartAddHide(hideX, hideZ, outX, outZ, (regionIndex << 16) + i,
                                                          nearDistance);
                    }
                }
            }
        }
        point++;
    }
}

void smartRebuildHides(s16 x, s16 z, Object *target) {
    Object **squads;
    s32 count;
    s32 i;
    Object *member;
    Object *squad;
    FormationSquadron *squadron;
    FormationSquaddie *squaddie;
    SmartHide *hide;
    SquadRegion *region;

    gSmartHideCount = 0;
    region = gSmartRegion = rl_GetRegion(gSmartSquadron->region);
    smartFindHidesAtRegionCorners(x, z, region);
    region = region->next;
    while (region != NULL) {
        if ((region->flags & REGION_BLOCKS_SHOTS) && !(region->flags & REGION_NO_COVER)) {
            if (region->attachment == NULL) {
                smartFindHidesAtRegionCorners(x, z, region);
            } else if (region->attachment->behaviorId != 0x5B || ((s8 *) region->attachment)[0x3A] < 2) {
                if (region->flags & REGION_FROM_OBJECT) {
                    smartFindHideBehindObject(x, z, region->attachment, rl_GetRegionIndex(region));
                } else {
                    smartFindHidesAtRegionCorners(x, z, region);
                }
            }
        }
        region = region->next;
    }
    squads = rl_squadsGetSquadronList(&count);
    while (count--) {
        squad = squads[count];
        squadron = (FormationSquadron *) squad->racer;
        member = squadron->leader;
        while (member != NULL) {
            squaddie = (FormationSquaddie *) member->racer;
            if (member->unkA0 == 0 && target == squaddie->targetObj) {
                hide = gSmartHides;
                i = gSmartHideCount;
                while (i-- > 0) {
                    if (squaddie->brain != NULL && squaddie->brain->source == hide->source) {
                        hide->owner = (squadron->id << 16) + squaddie->index + 1;
                        break;
                    }
                    hide++;
                }
            }
            member = squaddie->next;
        }
    }
}

/* Both cache paths record the target's coordinates as signed halfwords. */
#define READ_HIDE_TARGET_XZ(obj, outX, outZ)              \
    do {                                                 \
        (outX) = (obj)->segment.trans.x_position;         \
        (outZ) = (obj)->segment.trans.z_position;         \
    } while (0)

void smartRefreshHideCache(Object *target) {
    s32 i;
    SmartHideCache *cache;
    s16 x;
    s16 z;

    if (target->behaviorId == 0x18 && ((FormationSquaddie *) target->racer)->b3_3) {
        gSmartHides = NULL;
        gSmartHideCount = 0;
        return;
    }
    cache = gSmartHideCaches;
    i = SMART_CACHE_COUNT;
    while (i--) {
        if (target == cache->target) {
            gSmartHides = cache->hides;
            READ_HIDE_TARGET_XZ(target, x, z);
            cache->x = x;
            cache->z = z;
            if (gSmartSquadron->evenState == 4 || gSmartSquadron->oddState == 4) {
                gSmartAvoidTarget = TRUE;
            } else {
                gSmartAvoidTarget = FALSE;
            }
            cache->avoidTarget = gSmartAvoidTarget;
            smartRebuildHides(target->segment.trans.x_position, target->segment.trans.z_position,
                                              target);
            cache->count = gSmartHideCount;
            return;
        }
        cache++;
    }
    cache = gSmartHideCaches;
    i = SMART_CACHE_COUNT;
    while (i--) {
        if (cache->target == NULL) {
            cache->target = target;
            cache->timer = 30;
            if (cache->hides == NULL) {
                cache->hides = (SmartHide *) mmAlloc(SMART_HIDE_COUNT * sizeof(SmartHide), 0xFFFFFFFF);
            }
            gSmartHides = cache->hides;
            if (gSmartHides != NULL) {
                READ_HIDE_TARGET_XZ(target, cache->x, cache->z);
                if (gSmartSquadron->evenState == 4 || gSmartSquadron->oddState == 4) {
                    gSmartAvoidTarget = TRUE;
                } else {
                    gSmartAvoidTarget = FALSE;
                }
                cache->avoidTarget = gSmartAvoidTarget;
                smartRebuildHides(target->segment.trans.x_position, target->segment.trans.z_position,
                                                  target);
                cache->count = gSmartHideCount;
            }
            return;
        }
        cache++;
    }
}

#undef READ_HIDE_TARGET_XZ

s32 smartPrepareSquaddie(Object *obj, s32 findHide) {
    s32 i;
    SmartHide *hide;

    i = gSmartHideCount;
    hide = gSmartHides;
    gSmartObject = obj;
    gSmartSquaddie = (FormationSquaddie *) gSmartObject->racer;
    gSmartSquadObject = gSmartSquaddie->squad;
    gSmartSquadron = (FormationSquadron *) gSmartSquadObject->racer;
    gSmartId = (gSmartSquadron->id << 16) + gSmartSquaddie->index + 1;
    gSmartRegion = rl_GetRegion(gSmartSquadron->region);
    gSmartPieces = rl_GetBaddyData(obj);
    if (gSmartPieces == NULL) {
        return FALSE;
    }
    if (gSmartSquaddie->targetObj != NULL) {
        gSmartTargetAngle =
            Arctanf(gSmartObject->segment.trans.z_position - gSmartSquaddie->targetObj->segment.trans.z_position,
                    gSmartObject->segment.trans.x_position - gSmartSquaddie->targetObj->segment.trans.x_position) -
            0x8000;
    }
    gSmartUnused = 0;
    gSmartHide = NULL;
    gSmartBrain = gSmartSquaddie->brain;
    if (gSmartBrain == NULL) {
        gSmartSquaddie->brain = gSmartBrain = (SmartBrain *) mmAlloc(sizeof(SmartBrain), 0xFFFF);
        gSmartBrain->lastX = gSmartBrain->stepX = gSmartBrain->hideX = gSmartBrain->goalX =
            gSmartObject->segment.trans.x_position;
        gSmartBrain->lastZ = gSmartBrain->stepZ = gSmartBrain->hideZ = gSmartBrain->goalZ =
            gSmartObject->segment.trans.z_position;
        gSmartBrain->recalculate = TRUE;
        gSmartBrain->arrived = FALSE;
        gSmartBrain->delay = 0;
        gSmartBrain->range = -1;
        gSmartBrain->source = 0;
    }
    if (!findHide) {
        return TRUE;
    }
    if (gSmartSquaddie->targetObj == NULL) {
        gSmartHide = NULL;
        return TRUE;
    }
    smartRefreshHideCache(gSmartSquaddie->targetObj);
    if (rl_WhichRegionIsPointIn(gSmartPlayerX, gSmartPlayerZ)) {
        gSmartValidPlayerX = gSmartPlayerX;
        gSmartValidPlayerZ = gSmartPlayerZ;
    }
    while (i-- > 0) {
        if (hide->source == gSmartBrain->source) {
            gSmartHide = hide;
            break;
        }
        hide++;
    }
    if (gSmartHide == NULL) {
        gSmartBrain->recalculate = TRUE;
    }
    return TRUE;
}

s32 smartGetHideAvailability(SmartHide *hide) {
    if (gSmartId == hide->owner) {
        return 2;
    }
    if (hide->owner == 0) {
        return 1;
    }
    return 0;
}

SmartPath *smartAllocPath(void) {
    SmartPath *path = gSmartNextPath;

    do {
        gSmartNextPath++;
        if (gSmartNextPath >= &gSmartPaths[SMART_PATH_COUNT]) {
            gSmartNextPath = gSmartPaths;
        }
        if (path == gSmartNextPath) {
            gSmartPathsFull = TRUE;
            return NULL;
        }
    } while (gSmartNextPath->generation == gSmartGeneration && !(gSmartNextPath->state & 1));
    path->generation = gSmartGeneration;
    return path;
}

SmartPath *smartClonePath(SmartPath *path) {
    SmartPath *copy;
    s32 *src;
    s32 *dst;
    s32 i = 0;

    copy = smartAllocPath();
    if (copy == NULL) {
        return NULL;
    }
    src = (s32 *) path;
    dst = (s32 *) copy;
    i = sizeof(SmartPath) / sizeof(s32);
    while (i--) {
        *dst++ = *src++;
    }
    return copy;
}

s32 smartRecordPathVisit(s16 x, s16 z, f32 distance) {
    SmartVisit *visit;
    s32 i;

    visit = gSmartVisits;
    i = SMART_VISIT_COUNT;
    while (i--) {
        if (visit->distance != 0 && x == visit->x && z == visit->z) {
            if (distance < visit->distance) {
                visit->distance = distance;
                return TRUE;
            }
            return FALSE;
        }
        visit++;
    }
    visit = gSmartVisits;
    i = SMART_VISIT_COUNT;
    while (i--) {
        if (visit->distance == 0) {
            visit->x = x;
            visit->z = z;
            visit->distance = distance;
            return TRUE;
        }
        visit++;
    }
    return FALSE;
}

void smartAppendPathPoint(SmartPath *path, s16 x, s16 z, u8 vertex, u8 region) {
    s16 dx;
    s16 dz;

    dx = x - path->x[path->last];
    dz = z - path->z[path->last];
    path->last++;
    path->x[path->last] = x;
    path->z[path->last] = z;
    path->vertex[path->last] = vertex;
    path->region[path->last] = region;
    path->length += sqrtf((dx * dx) + (dz * dz));
    path->state = 1;
    if (path->last >= 2 && !smartRecordPathVisit(x, z, path->length)) {
        path->state = 0;
        return;
    }
    if (x == gSmartGoalX && z == gSmartGoalZ) {
        path->distance = 0;
    } else {
        dx = x - gSmartGoalX;
        dz = z - gSmartGoalZ;
        path->distance = (dx * dx) + (dz * dz);
    }
}

void smartMovePointOffCorner(s16 *x, s16 *z, u8 vertex, u8 regionIndex) {
    SquadRegion *region;
    SquadRegionPoint *point;
    SquadRegionPoint *prev;
    SquadRegionPoint *next;
    s16 angle;
    s16 nextAngle;
    s16 side;
    s32 i;

    region = rl_GetRegion(regionIndex);
    point = &region->points[vertex];
    if (vertex) {
        i = vertex - 1;
    } else {
        i = region->count - 1;
    }
    prev = i + region->points;
    if (vertex >= region->count) {
        i = 0;
    } else {
        i = vertex + 1;
    }
    next = i + region->points;
    angle = Arctanf(point->z - prev->z, point->x - prev->x) - 0x8000;
    nextAngle = Arctanf(point->z - next->z, point->x - next->x) - 0x8000;
    side = (mathDiffAngle(angle, nextAngle) >> 1) + angle;
    *x -= Cosf(side) * (gSmartObject->unk4C->unk24 + 15.0f);
    *z -= Sinf(side) * (gSmartObject->unk4C->unk24 + 15.0f);
}

s32 smartExtendPath(SmartPath *path) {
    s16 x;
    s16 z;
    SquadRegion *region;
    SquadRegionHit hit;
    SmartPath *branch;
    SquadRegionPoint *corner;

    x = path->x[path->last];
    z = path->z[path->last];
    path->state &= 1;
    if (gSmartPathsFull || path->last >= SMART_PATH_POINTS) {
        return FALSE;
    }
    if (!rl_DoesLineCrossRegion(x, z, gSmartGoalX, gSmartGoalZ, gSmartRegion, &hit, path->vertex[path->last],
                                path->region[path->last]) ||
        (hit.x == gSmartGoalX && hit.z == gSmartGoalZ)) {
        smartAppendPathPoint(path, gSmartGoalX, gSmartGoalZ, 0xFF, 0);
    } else {
        region = rl_GetRegion(hit.region);
        if (x != hit.x || z != hit.z) {
            smartAppendPathPoint(path, hit.x, hit.z, hit.vertex, hit.region);
            if (hit.atVertex) {
                path->state |= 2;
            }
        }
        if (hit.vertex != hit.prev && !gSmartPathsFull) {
            branch = smartClonePath(path);
            if (branch != NULL) {
                corner = &region->points[hit.prev];
                smartAppendPathPoint(branch, corner->x, corner->z, hit.prev, hit.region);
                branch->state |= 2;
            }
        }
        if (hit.vertex != hit.next && !gSmartPathsFull) {
            branch = smartClonePath(path);
            if (branch != NULL) {
                corner = &region->points[hit.next];
                smartAppendPathPoint(branch, corner->x, corner->z, hit.next, hit.region);
                branch->state |= 2;
            }
        }
    }
    return TRUE;
}

SmartPath *smartSelectBestPath(void) {
    SmartPath *path;
    SmartPath *best;
    u32 distance;
    s32 i;

    path = gSmartPaths;
    distance = -1;
    best = NULL;
    i = SMART_PATH_COUNT;
    while (i--) {
        if (path->generation == gSmartGeneration) {
            if (path->distance == 0 || (path->state == 3 && path->distance < distance)) {
                distance = path->distance;
                best = path;
            }
        }
        path++;
    }
    return best;
}

SmartPath *smartSearchPathToGoal(s16 x, s16 z, s16 goalX, s16 goalZ) {
    SmartPath *path;
    s32 dx;
    s32 dz;

    path = smartAllocPath();
    if (path == NULL) {
        return smartSelectBestPath();
    }
    path->x[0] = x;
    path->z[0] = z;
    path->vertex[0] = 0xFF;
    path->region[0] = 0;
    dx = goalX - x;
    dz = goalZ - z;
    path->distance = sqrtf((dx * dx) + (dz * dz));
    path->state = 3;
    gSmartGoalX = goalX;
    gSmartGoalZ = goalZ;
    while (smartExtendPath(path)) {
        path = smartSelectBestPath();
        if (path == NULL) {
            return NULL;
        }
        if (path->distance == 0) {
            break;
        }
    }
    return path;
}

void FindBestPathInRegion(Object *obj, s16 x, s16 z, s16 goalX, s16 goalZ) {
    SmartPath *path;
    s32 i;
    SquadRegionHit hit;
    u32 distance;

    bzero(gSmartPaths, sizeof(gSmartPaths));
    bzero(gSmartVisits, sizeof(gSmartVisits));
    gSmartNextPath = gSmartPaths;
    gSmartGeneration = 63;
    gSmartPathsFull = FALSE;
    path = smartSearchPathToGoal(x, z, goalX, goalZ);
    if (path == NULL) {
        gSmartSquaddie->target.x = x;
        gSmartSquaddie->target.y = obj->segment.trans.y_position;
        gSmartSquaddie->target.z = z;
        return;
    }
    gSmartGeneration--;
    if (path->last >= 2) {
        for (i = 2; i < path->last; i++) {
            if (rl_DoesLineCrossRegion(x, z, path->x[i], path->z[i], gSmartRegion, &hit, -1, 0xFF)) {
                distance = ((hit.x - path->x[i]) * (hit.x - path->z[i])) + ((hit.x - path->x[i]) * (hit.x - path->z[i]));
                if (distance > 16) {
                    break;
                }
            }
        }
    } else {
        i = 2;
    }
    if (path->vertex[i - 1] != 0xFF) {
        smartMovePointOffCorner(&path->x[i - 1], &path->z[i - 1], path->vertex[i - 1], path->region[i - 1]);
    }
    gSmartBrain->stepX = path->x[i - 1];
    gSmartBrain->stepZ = path->z[i - 1];
}

void smartClaimHide(SmartHide *hide, s16 x, s16 z, s16 *hideX, s16 *hideZ) {
    if (hide != NULL) {
        hide->owner = gSmartId;
        gSmartBrain->source = hide->source;
        *hideX = hide->x;
        *hideZ = hide->z;
    } else {
        *hideX = x;
        *hideZ = z;
    }
}

void smartClaimNearestHide(s16 x, s16 z, s16 *hideX, s16 *hideZ) {
    s32 i;
    SmartHide *hide;
    SmartHide *best;
    u32 bestDistance;
    s16 objX;
    s16 objZ;
    s32 dx;
    s32 dz;
    u32 distance;

    i = gSmartHideCount;
    hide = gSmartHides;
    best = NULL;
    bestDistance = -1;
    objX = gSmartObject->segment.trans.x_position;
    objZ = gSmartObject->segment.trans.z_position;
    while (i-- > 0) {
        dx = objX - hide->x;
        dz = objZ - hide->z;
        distance = (dx * dx) + (dz * dz);
        if (distance < bestDistance && smartGetHideAvailability(hide)) {
            bestDistance = distance;
            best = hide;
        }
        hide++;
    }
    smartClaimHide(best, x, z, hideX, hideZ);
}

SmartHide *smartClaimHideWithLowerTargetScore(s16 x, s16 z, s16 *hideX, s16 *hideZ) {
    s32 i;
    SmartHide *hide;
    SmartHide *best;
    u32 bestDistance;
    u32 nearest;
    s32 objX;
    s32 objZ;
    s32 dx;
    s32 dz;
    u32 distance;
    s16 angle;
    s16 hideAngle;
    s16 diff;

    hide = gSmartHides;
    i = gSmartHideCount;
    best = NULL;
    bestDistance = -1;
    objX = gSmartObject->segment.trans.x_position;
    objZ = gSmartObject->segment.trans.z_position;
    if (gSmartHide != NULL) {
        nearest = gSmartHide->distance;
    } else {
        /* Retail loads nearest from an unwritten stack slot on this path.
         * SmartMover state 3 can request a search without a current hide. */
    }
    while (i-- > 0) {
        if (hide != gSmartHide && hide->distance < nearest) {
            dx = objX - hide->x;
            dz = objZ - hide->z;
            distance = (dx * dx) + (dz * dz);
            if (distance < bestDistance && smartGetHideAvailability(hide)) {
                angle = Arctanf(objZ - gSmartValidPlayerZ, objX - gSmartValidPlayerX);
                hideAngle = Arctanf(hide->z - gSmartValidPlayerZ, hide->x - gSmartValidPlayerX);
                diff = mathDiffAngle(angle, hideAngle);
                if (diff < 20000 || diff > -20000) {
                    nearest = hide->distance;
                    bestDistance = distance;
                    best = hide;
                }
            }
        }
        hide++;
    }
    smartClaimHide(best, x, z, hideX, hideZ);
    return best;
}

SmartHide *smartClaimHideWithMaxTargetScore(s16 x, s16 z, s16 *hideX, s16 *hideZ) {
    SmartHide *hide;
    SmartHide *best;
    u32 furthest;
    s32 i;

    hide = gSmartHides;
    best = NULL;
    furthest = 0;
    i = gSmartHideCount;
    while (i-- > 0) {
        if (furthest < hide->distance && smartGetHideAvailability(hide)) {
            furthest = hide->distance;
            best = hide;
        }
        hide++;
    }
    smartClaimHide(best, x, z, hideX, hideZ);
    return best;
}

void SquadronControlSmart(Object *obj) {
    FormationSquadron *squadron;
    s32 ready;
    SquadPieces *pieces;
    s32 parity;
    Object *member;
    s32 found;
    s32 idle;
    u8 *moving;
    u8 *hiding;
    FormationSquaddie *squaddie;

    squadron = (FormationSquadron *) obj->racer;
    ready = TRUE;
    pieces = NULL;
    if (squadron->smartTimer) {
        squadron->smartTimer--;
        return;
    }
    member = squadron->leader;
    if (member != NULL) {
        pieces = rl_GetBaddyData(member);
    }
    while (member != NULL) {
        smartPrepareSquaddie(member, FALSE);
        if (!gSmartBrain->arrived && gSmartSquaddie->mission == 0) {
            ready = FALSE;
            break;
        }
        member = gSmartSquaddie->next;
    }
    if (gSmartSquaddie->b3_3) {
        if (ready) {
            gSmartSquaddie->brain->recalculate = TRUE;
            gSmartSquaddie->brain->arrived = FALSE;
        }
        if (gSmartSquaddie->targetObj != NULL) {
            if (gSmartSquaddie->targetObj->behaviorId == 1) {
                if (gSmartSquaddie->alerted) {
                    squadron->evenState = 5;
                    return;
                }
            } else {
                squadron->evenState = 4;
                return;
            }
        }
    } else if (pieces->b27_4) {
        if (ready) {
            gSmartSquaddie->brain->recalculate = TRUE;
            gSmartSquaddie->brain->arrived = FALSE;
        }
        if (gSmartSquaddie->targetObj != NULL && gSmartSquaddie->alerted) {
            squadron->evenState = 5;
            return;
        }
    } else {
        if (squadron->objectId == 0x8D) {
            found = FALSE;
            idle = TRUE;
            member = squadron->leader;
            while (member != NULL) {
                squaddie = (FormationSquaddie *) member->racer;
                if (squaddie->targetObj != NULL) {
                    idle = FALSE;
                    if (squaddie->targetObj->behaviorId == 0x18) {
                        found = TRUE;
                        if (squaddie->brain->arrived) {
                            squaddie->brain->recalculate = TRUE;
                            squaddie->brain->arrived = FALSE;
                        }
                    }
                }
                member = squaddie->next;
            }
            if (found) {
                squadron->evenState = 5;
                squadron->oddState = 5;
                return;
            }
            if (idle) {
                goto stop;
            }
        }
        if (ready) {
            squadron->flags ^= 0x100;
            if (squadron->flags & 0x100) {
                moving = &squadron->evenState;
                hiding = &squadron->oddState;
                parity = 0;
            } else {
                hiding = &squadron->evenState;
                moving = &squadron->oddState;
                parity = 1;
            }
            *moving = 3;
            *hiding = 2;
            member = squadron->leader;
            while (member != NULL) {
                squaddie = (FormationSquaddie *) member->racer;
                if (parity == (squaddie->index & 1)) {
                    squaddie->brain->recalculate = TRUE;
                    squaddie->brain->delay = objTvTimes(mathRnd(10, 25));
                }
                squaddie->brain->arrived = FALSE;
                member = squaddie->next;
            }
            if (pieces != NULL) {
                squadron->smartTimer = pieces->smartTimer;
            } else {
                squadron->smartTimer = 50;
            }
        }
        return;
    }
stop:
    gSmartSquaddie->brain->recalculate = FALSE;
    gSmartSquaddie->brain->arrived = TRUE;
    squadron->evenState = 8;
    squadron->oddState = 8;
}

void SmartMover(Object *obj, s32 state) {
    f32 x;
    f32 z;
    s16 goalX;
    s16 goalZ;
    Object *target;
    u32 range;
    SquadRegion *region;

    x = obj->segment.trans.x_position;
    z = obj->segment.trans.z_position;
    if (!smartPrepareSquaddie(obj, TRUE)) {
        return;
    }
    if (gSmartSquaddie->b0_26 && !gSmartPieces->b26_1 && !gSmartSquaddie->b2_3) {
        return;
    }
    if (gSmartSquaddie->targetObj != NULL) {
        goalX = gSmartSquaddie->targetObj->segment.trans.x_position;
        goalZ = gSmartSquaddie->targetObj->segment.trans.z_position;
    } else {
        goalX = obj->segment.trans.x_position;
        goalZ = obj->segment.trans.z_position;
    }
    if (state == 0) {
        if (!(gSmartSquaddie->index & 1)) {
            state = gSmartSquadron->evenState;
        } else {
            state = gSmartSquadron->oddState;
        }
    }
    gSmartBrain->state = state;
    if (smartIsPointClearInRegion(x, z, gSmartRegion)) {
        gSmartBrain->lastX = x;
        gSmartBrain->lastZ = z;
    } else {
        x = gSmartBrain->lastX;
        z = gSmartBrain->lastZ;
    }
    smartIsPointClearInRegion(x, z, gSmartRegion);
    switch (state) {
        case 2:
            if (gSmartHide != NULL) {
                goalX = gSmartHide->outX;
                goalZ = gSmartHide->outZ;
            } else {
                goalX = obj->segment.trans.x_position;
                goalZ = obj->segment.trans.z_position;
            }
            gSmartBrain->range = 0;
            break;
        case 3:
            if (gSmartBrain->recalculate &&
                smartClaimHideWithLowerTargetScore(x, z, &gSmartBrain->hideX, &gSmartBrain->hideZ)) {
                gSmartBrain->range = -1;
                goalX = gSmartBrain->hideX;
                goalZ = gSmartBrain->hideZ;
                break;
            }
            /* fallthrough */
        case 1:
            if (gSmartBrain->recalculate) {
                smartClaimNearestHide(x, z, &gSmartBrain->hideX, &gSmartBrain->hideZ);
                gSmartBrain->range = -1;
            }
            goalX = gSmartBrain->hideX;
            goalZ = gSmartBrain->hideZ;
            break;
        case 4:
            if (gSmartBrain->recalculate) {
                smartClaimHideWithMaxTargetScore(x, z, &gSmartBrain->hideX, &gSmartBrain->hideZ);
                gSmartBrain->range = -1;
            }
            goalX = gSmartBrain->hideX;
            goalZ = gSmartBrain->hideZ;
            break;
        case 5:
            if (gSmartSquaddie->targetObj != NULL) {
                if (rl_DoesSquaddieWantToFire(0.0f, 0.0f, 0x2000)) {
                    goalX = obj->segment.trans.x_position;
                    goalZ = obj->segment.trans.z_position;
                } else if (rl_GetRangeSquared2D(obj->segment.trans.x_position, obj->segment.trans.z_position,
                                                gSmartSquaddie->targetObj->segment.trans.x_position,
                                                gSmartSquaddie->targetObj->segment.trans.z_position) > 20000.0f) {
                    goalX = gSmartSquaddie->targetObj->segment.trans.x_position;
                    goalZ = gSmartSquaddie->targetObj->segment.trans.z_position;
                } else {
                    goalX = obj->segment.trans.x_position;
                    goalZ = obj->segment.trans.z_position;
                }
                break;
            }
            /* fallthrough */
        case 8:
            goalX = obj->segment.trans.x_position;
            goalZ = obj->segment.trans.z_position;
            gSmartSquaddie->b7_0 = TRUE;
            break;
    }
    region = gSmartRegion;
    region = region->next;
    while (region != NULL) {
        if ((region->flags & REGION_SETS_MISSION) &&
            rl_IsPointInRegion(obj->segment.trans.x_position, obj->segment.trans.z_position, region) &&
            gSmartSquaddie->mission != 0x13) {
            rl_TryToSetMission(2, 0x13, region->missionArgs[0], region->missionArgs[1], region->missionArgs[2]);
        }
        region = region->next;
    }
    if (gSmartSquaddie->unk18 & 4) {
        gSmartBrain->stuckCount++;
        if (gSmartBrain->stuckCount >= 6) {
            goalX = obj->segment.trans.x_position;
            goalZ = obj->segment.trans.z_position;
            gSmartBrain->arrived = TRUE;
        }
    } else {
        gSmartBrain->stuckCount = 0;
    }
    if (smartIsPointClearInRegion(goalX, goalZ, gSmartRegion)) {
        gSmartBrain->goalX = goalX;
        gSmartBrain->goalZ = goalZ;
    } else {
        goalX = gSmartBrain->goalX;
        goalZ = gSmartBrain->goalZ;
    }
    range = rl_GetRangeSquared2D(x, z, gSmartBrain->stepX, gSmartBrain->stepZ);
    if (state != 8 &&
        (gSmartBrain->recalculate || range >= gSmartBrain->range || (gSmartSquaddie->unk18 & 4))) {
        gSmartBrain->stepX = goalX;
        gSmartBrain->stepZ = goalZ;
        rl_FindBestPathInRegion(obj, x, z, gSmartBrain->stepX, gSmartBrain->stepZ);
        gSmartBrain->range = -1;
        gSmartBrain->recalculate = FALSE;
    }
    gSmartBrain->range = range;
    if (gSmartBrain->delay) {
        if (gSmartBrain->delay < rl_iDeltaTime) {
            gSmartBrain->delay = 0;
        } else {
            gSmartBrain->delay -= rl_iDeltaTime;
        }
        gSmartSquaddie->target.x = x;
        gSmartSquaddie->target.z = z;
        gSmartBrain->range = -1;
        return;
    }
    if (gSmartBrain->arrived) {
        gSmartSquaddie->target.x = x;
        gSmartSquaddie->target.z = z;
        return;
    }
    if (rl_GetRangeSquared2D(x, z, goalX, goalZ) < 200.0f) {
        gSmartBrain->arrived = TRUE;
        gSmartSquaddie->target.x = x;
        gSmartSquaddie->target.z = z;
        return;
    }
    gSmartSquaddie->target.x = gSmartBrain->stepX;
    gSmartSquaddie->target.z = gSmartBrain->stepZ;
}

s16 SmartFacer(Object *obj, s16 yaw) {
    smartPrepareSquaddie(obj, FALSE);
    if (gSmartBrain->arrived || gSmartBrain->delay) {
        if (gSmartSquaddie->targetObj != NULL && gSmartSquaddie->mission != 0xB) {
            return -0x4000 -
                   Arctanf(gSmartSquaddie->targetObj->segment.trans.z_position - obj->segment.trans.z_position,
                           gSmartSquaddie->targetObj->segment.trans.x_position - obj->segment.trans.x_position);
        }
    }
    return yaw;
}

void smartPlayerSeen(s16 x, s16 z) {
    gSmartPlayerX = x;
    gSmartPlayerZ = z;
}
