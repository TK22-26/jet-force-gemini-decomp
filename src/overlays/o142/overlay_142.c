// RunLink resolves these imports on load. Keep the original header prototypes.
#define Sinf rl_Sinf
#define Cosf rl_Cosf
#define Arctanf rl_Arctanf
#define mathDiffAngle rl_mathDiffAngle
#define mmAlloc rl_mmAlloc
#define mmFree rl_mmFree
#define mmGetDelay rl_mmGetDelay
#define mmSetDelay rl_mmSetDelay
#define mmAllocAtAddr rl_mmAllocAtAddr
#define bzero rl_bzero
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer

#include "common.h"
#include "math/math.h"
#include "memory.h"
#include "runLink.h"

#define MAX_LINE_SEGMENTS 0xC00
#define MAX_BSP_NODES 0x200
#define MAX_BSP_CANDIDATES 0x20

#define REGION_ENABLED 0x01
#define REGION_NO_SIBLINGS 0x12

typedef struct RegionPoint {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 z;
} RegionPoint;

/* A piece of a region outline. Size: 0x14 bytes. */
typedef struct BspSegment {
    /* 0x00 */ f32 x1;
    /* 0x04 */ f32 z1;
    /* 0x08 */ f32 x2;
    /* 0x0C */ f32 z2;
    /* 0x10 */ u8 edge;
    /* 0x11 */ u8 region;
} BspSegment;

/* A node while the tree is being built. Size: 0x14 bytes. */
typedef struct BspBuildNode {
    /* 0x00 */ struct BspBuildNode *below;
    /* 0x04 */ struct BspBuildNode *above;
    /* 0x08 */ f32 slope;
    /* 0x0C */ f32 intercept;
    /* 0x10 */ u16 start;
    /* 0x12 */ u16 count;
} BspBuildNode;

/* A possible split line. Size: 0x14 bytes. */
typedef struct BspCandidate {
    /* 0x00 */ f32 slope;
    /* 0x04 */ f32 intercept;
    /* 0x08 */ s32 segment;
    /* 0x0C */ u16 above;
    /* 0x0E */ u16 below;
    /* 0x10 */ u16 split;
} BspCandidate;

/* A node of the finished tree. Size: 0x14 bytes. */
typedef struct BspNode {
    union {
        struct {
            /* 0x00 */ struct BspNode *below;
            /* 0x04 */ struct BspNode *above;
        } branch;
        struct {
            /* 0x00 */ u16 start;
            /* 0x02 */ u16 count;
        } leaf;
    } u;
    /* 0x08 */ f32 slope;
    /* 0x0C */ f32 intercept;
    /* 0x10 */ u8 isLeaf;
} BspNode;

typedef struct Region {
    /* 0x00 */ RegionPoint *points;
    /* 0x04 */ s32 numPoints;
    /* 0x08 */ u8 pad8[8];
    /* 0x10 */ struct Region *next;
    /* 0x14 */ u32 flags;
    /* 0x18 */ BspNode *nodes;
    /* 0x1C */ BspSegment *segments;
} Region;

s32 bspAbsInt(s32 value);

extern s32 rl_GetRegionIndex(Region *region);
extern void rl_CreateBSP(Region *region, s32 siblings);

char *gRegionNames[] = {
    "RIGHTLEG", "LEFTLEG", "BODY",   "TORSO",  "LEFTARM", "RIGHTARM", "HEAD",    "GUN_TL",
    "GUN_TR",   "GUN_BL",  "GUN_BR", "FLESH",  "OTHER",   "HEAD",     "MG_AMMO", "FT_AMMO",
};

s32 __MODULE00142 = 142;

extern s32 rl___MODULE00142; // The same word, reached through the import table.

BspSegment *gBspSegments;
BspBuildNode *gBspNodes;
BspCandidate *gBspCandidates;
s32 gBspSegmentCount;
s32 gBspNodeCount;
s32 gBspCandidateCount;
s32 gBspBest;
s32 gBspX1;
s32 gBspZ1;
s32 gBspX2;
s32 gBspZ2;
f32 gBspSlope;
f32 gBspIntercept;

// Whether the outline of this node never turns the wrong way.
s32 bspIsNodeConvex(BspBuildNode *node) {
    BspSegment *segment;
    BspSegment *next;
    s32 count;
    s16 angle;
    s16 nextAngle;
    s16 gapAngle;

    segment = &gBspSegments[node->start];
    count = node->count;
    if (count == 1) {
        return TRUE;
    }
    while (count--) {
        angle = Arctanf(segment->z2 - segment->z1, segment->x2 - segment->x1);
        if (count) {
            next = segment + 1;
        } else {
            next = &gBspSegments[node->start];
        }
        nextAngle = Arctanf(next->z2 - next->z1, next->x2 - next->x1);
        if (segment->x2 != next->x1 || segment->z2 != next->z1) {
            gapAngle = Arctanf(next->z1 - segment->z2, next->x1 - segment->x2);
            if (mathDiffAngle(angle, gapAngle) < 0 || mathDiffAngle(gapAngle, nextAngle) < 0) {
                return FALSE;
            }
        } else if (mathDiffAngle(angle, nextAngle) < 0) {
            return FALSE;
        }
        segment = next;
    }
    return TRUE;
}

void bspAddSegment(f32 x1, f32 z1, f32 x2, f32 z2, u8 edge, u8 region) {
    if (x1 != x2 || z1 != z2) {
        if (gBspSegmentCount >= MAX_LINE_SEGMENTS) {
            stubbed_printf("ERROR:MAX_LINE_SEGMENTS exceeded\n");
            while (TRUE) {}
        }
        gBspSegments[gBspSegmentCount].x1 = x1;
        gBspSegments[gBspSegmentCount].z1 = z1;
        gBspSegments[gBspSegmentCount].x2 = x2;
        gBspSegments[gBspSegmentCount].z2 = z2;
        gBspSegments[gBspSegmentCount].edge = edge;
        gBspSegments[gBspSegmentCount].region = region;
        gBspSegmentCount++;
    }
}

s32 bspMaxInt(s32 a, s32 b) {
    return (b < a) ? a : b;
}

s32 bspAbsInt(s32 value) {
    return (value >= 0) ? value : -value;
}

// Whether a point is within one unit of the split line.
s32 bspIsPointNearSplitLine(s32 x, s32 z) {
    s32 dz;
    s32 dx;
    s32 cross;

    cross = bspAbsInt((gBspZ2 - gBspZ1) * (x - gBspX1) - (z - gBspZ1) * (gBspX2 - gBspX1));
    dx = bspAbsInt(gBspX2 - gBspX1);
    dz = bspAbsInt(gBspZ2 - gBspZ1);
    return !(cross >= bspMaxInt(dx, dz));
}

// Where a segment crosses the split line.
void bspIntersectSplitLine(f32 x1, f32 z1, f32 x2, f32 z2, f32 *outX, f32 *outZ) {
    f32 slope;
    f32 intercept;

    if (x1 == x2) {
        *outX = 0.0f;
        *outZ = 0.0f;
        return;
    }
    slope = (z2 - z1) / (x2 - x1);
    intercept = z1 - slope * x1;
    *outX = (gBspIntercept - intercept) / (slope - gBspSlope);
    *outZ = *outX * slope + intercept;
}

// Choose the segment whose line divides the others most evenly.
void bspChooseSplitLine(BspBuildNode *node) {
    BspSegment *segment;
    BspSegment *other;
    s32 count;
    s32 otherCount;
    s32 best;
    s32 above;
    s32 below;
    s32 split;
    s32 side1;
    s32 side2;
    s32 balance;

    best = 0x7FFFFFFF;
    segment = &gBspSegments[node->start];
    count = node->count;
    gBspCandidateCount = 0;
    while (count--) {
        if (segment->x1 == segment->x2) {
            segment++;
            continue;
        }
        gBspSlope = (segment->z2 - segment->z1) / (segment->x2 - segment->x1);
        gBspIntercept = segment->z1 - gBspSlope * segment->x1;
        otherCount = node->count;
        other = &gBspSegments[node->start];
        above = 0;
        below = 0;
        split = 0;
        while (otherCount--) {
            if (count != otherCount) {
                side1 = other->z1 < gBspSlope * other->x1 + gBspIntercept;
                side2 = other->z2 < gBspSlope * other->x2 + gBspIntercept;
                if (segment->x1 == other->x2 && segment->z1 == other->z2) {
                    side2 = side1;
                }
                if (segment->x2 == other->x1 && segment->z2 == other->z1) {
                    side1 = side2;
                }
                if (side1 != side2) {
                    split++;
                } else if (side1) {
                    below++;
                } else {
                    above++;
                }
            }
            other++;
        }
        balance = below - above;
        if (balance < 0) {
            balance = -balance;
        }
        if (balance < best) {
            gBspCandidateCount = 0;
            best = balance;
        }
        if (balance <= best) {
            gBspCandidates[gBspCandidateCount].slope = gBspSlope;
            gBspCandidates[gBspCandidateCount].intercept = gBspIntercept;
            gBspCandidates[gBspCandidateCount].segment = segment - gBspSegments;
            gBspCandidates[gBspCandidateCount].above = above;
            gBspCandidates[gBspCandidateCount].below = below;
            gBspCandidates[gBspCandidateCount].split = split;
            if (gBspCandidateCount < MAX_BSP_CANDIDATES) {
                gBspCandidateCount++;
            }
        }
        segment++;
    }
    best = 0xFFFFFFF;
    count = gBspCandidateCount;
    while (count--) {
        if (gBspCandidates[count].split < best) {
            gBspBest = count;
        }
    }
    gBspSlope = gBspCandidates[gBspBest].slope;
    node->slope = gBspSlope;
    gBspIntercept = gBspCandidates[gBspBest].intercept;
    node->intercept = gBspIntercept;
    gBspBest = gBspCandidates[gBspBest].segment;
    gBspX1 = gBspSegments[gBspBest].x1;
    gBspZ1 = gBspSegments[gBspBest].z1;
    gBspX2 = gBspSegments[gBspBest].x2;
    gBspZ2 = gBspSegments[gBspBest].z2;
}

// Give one side of the split to a child node, cutting the segments that cross the line.
void bspCopySideToChild(BspBuildNode *node, BspBuildNode *child, s32 side) {
    BspSegment *segment;
    s32 count;
    s32 side1;
    s32 side2;
    f32 x;
    f32 z;
    s16 angle;

    segment = &gBspSegments[node->start];
    count = node->count;
    child->start = gBspSegmentCount;
    while (count--) {
        side1 = segment->z1 < gBspSlope * segment->x1 + gBspIntercept;
        side2 = segment->z2 < gBspSlope * segment->x2 + gBspIntercept;
        if (bspIsPointNearSplitLine(segment->x1, segment->z1)) {
            side1 = side2;
        }
        if (bspIsPointNearSplitLine(segment->x2, segment->z2)) {
            side2 = side1;
        }
        if (gBspBest == segment - gBspSegments) {
            // The split line itself belongs to the side it faces.
            angle = -Arctanf(segment->z2 - segment->z1, segment->x2 - segment->x1);
            x = Sinf(angle) * 100.0f + segment->x1;
            z = Cosf(angle) * 100.0f + segment->z1;
            if (side == (z < gBspSlope * x + gBspIntercept)) {
                bspAddSegment(segment->x1, segment->z1, segment->x2, segment->z2, segment->edge, segment->region);
            }
        } else if (side1 != side2) {
            bspIntersectSplitLine(segment->x1, segment->z1, segment->x2, segment->z2, &x, &z);
            if (side1 == side) {
                bspAddSegment(segment->x1, segment->z1, x, z, segment->edge, segment->region);
            } else {
                bspAddSegment(x, z, segment->x2, segment->z2, segment->edge, segment->region);
            }
        } else if (side1 == side) {
            bspAddSegment(segment->x1, segment->z1, segment->x2, segment->z2, segment->edge, segment->region);
        }
        segment++;
    }
    child->count = gBspSegmentCount - child->start;
}

void bspSplitNodeRecursive(BspBuildNode *parent, BspBuildNode *node) {
    if (bspIsNodeConvex(node)) {
        return;
    }
    bspChooseSplitLine(node);
    if (parent != NULL && parent->slope == node->slope && parent->intercept == node->intercept) {
        return;
    }
    node->below = &gBspNodes[gBspNodeCount];
    gBspNodeCount++;
    if (gBspNodeCount >= MAX_BSP_NODES) {
        stubbed_printf("ERROR:MAX_BSP_NODES exceeded\n");
    }
    bspCopySideToChild(node, node->below, TRUE);
    node->above = &gBspNodes[gBspNodeCount];
    gBspNodeCount++;
    bspCopySideToChild(node, node->above, FALSE);
    bspSplitNodeRecursive(node, node->below);
    bspSplitNodeRecursive(node, node->above);
}

void CreateBSP(Region *region, s32 siblings) {
    RegionPoint *point;
    RegionPoint *first;
    RegionPoint *last;
    RegionPoint *next;
    Region *other;
    s32 count;
    BspBuildNode *root;
    s32 index;
    s32 delay;
    BspBuildNode *node;
    BspNode *outNode;
    BspSegment *segment;
    BspSegment *outSegment;
    s32 numSegments;
    s32 total;

    count = region->numPoints;
    point = region->points;
    last = point + count - 1;
    first = point;
    other = region;
    index = rl_GetRegionIndex(other);
    runlinkSetDestructTimer(rl___MODULE00142, 2, 2);
    gBspSegments = (BspSegment *) mmAlloc(MAX_LINE_SEGMENTS * sizeof(BspSegment), 0xFFFFFFFF);
    gBspNodes = (BspBuildNode *) mmAlloc(MAX_BSP_NODES * sizeof(BspBuildNode), 0xFFFFFFFF);
    gBspCandidates = (BspCandidate *) mmAlloc(MAX_BSP_NODES * sizeof(BspCandidate), 0xFFFFFFFF);
    bzero(gBspSegments, MAX_LINE_SEGMENTS * sizeof(BspSegment));
    bzero(gBspNodes, MAX_BSP_NODES * sizeof(BspBuildNode));
    bzero(gBspCandidates, MAX_BSP_NODES * sizeof(BspCandidate));
    gBspSegmentCount = 0;
    gBspNodeCount = 1;
    root = gBspNodes;
    while (count-- > 0) {
        if (point < last) {
            next = point + 1;
        } else {
            next = first;
        }
        bspAddSegment(point->x, point->z, next->x, next->z, point - first, index);
        point = next;
    }
    root->count = gBspSegmentCount;
    if (siblings) {
        while ((other = other->next) != NULL) {
            if ((other->flags & REGION_ENABLED) && !(region->flags & REGION_NO_SIBLINGS)) {
                index = rl_GetRegionIndex(other);
                count = other->numPoints;
                point = other->points;
                last = point + count - 1;
                first = point;
                while (count-- > 0) {
                    if (point < last) {
                        next = point + 1;
                    } else {
                        next = first;
                    }
                    bspAddSegment(point->x, point->z, next->x, next->z, point - first, index);
                    point = next;
                }
                root->count = gBspSegmentCount;
            }
        }
    }
    bspSplitNodeRecursive(NULL, root);

    // Copy the tree and the segments of its leaves to one allocation.
    region->nodes = (BspNode *) mmAlloc(gBspNodeCount * sizeof(BspNode) + gBspSegmentCount * sizeof(BspSegment), 0xFFFFFFFF);
    region->segments = (BspSegment *) ((u8 *) region->nodes + gBspNodeCount * sizeof(BspNode));
    total = gBspNodeCount;
    node = gBspNodes;
    outNode = region->nodes;
    outSegment = region->segments;
    while (total--) {
        if (node->above != NULL) {
            outNode->u.branch.below = (node->below - gBspNodes) + region->nodes;
            outNode->u.branch.above = (node->above - gBspNodes) + region->nodes;
            outNode->slope = node->slope;
            outNode->intercept = node->intercept;
            outNode->isLeaf = FALSE;
        } else {
            outNode->u.leaf.start = outSegment - region->segments;
            outNode->u.leaf.count = node->count;
            outNode->isLeaf = TRUE;
            segment = &gBspSegments[node->start];
            numSegments = node->count;
            while (numSegments--) {
                outSegment->x1 = segment->x1;
                outSegment->z1 = segment->z1;
                outSegment->x2 = segment->x2;
                outSegment->z2 = segment->z2;
                outSegment->edge = segment->edge;
                outSegment->region = segment->region;
                outSegment++;
                segment++;
            }
        }
        node++;
        outNode++;
    }
    total = outSegment - region->segments;

    // Shrink the allocation to its final size.
    delay = mmGetDelay();
    mmSetDelay(0);
    mmFree(region->nodes);
    mmSetDelay(delay);
    mmAllocAtAddr(gBspNodeCount * sizeof(BspNode) + total * sizeof(BspSegment), (u8 *) region->nodes, 0xFFFFFFFF);

    delay = mmGetDelay();
    mmSetDelay(0);
    mmFree(gBspSegments);
    mmFree(gBspNodes);
    mmFree(gBspCandidates);
    mmSetDelay(delay);
}

void CreateBSPFromRegion(Region *region) {
    rl_CreateBSP(region, TRUE);
}
