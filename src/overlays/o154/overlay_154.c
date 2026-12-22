// RunLink resolves these imports on load.
#define squadsGetSquadronList rl_squadsGetSquadronList
#define squadsGetClosestPlayer rl_squadsGetClosestPlayer
#define squadsBehaviour rl_squadsBehaviour
#define BaddyTypeToIndex rl_BaddyTypeToIndex
#define BaddyDataArray rl_BaddyDataArray
#define MaxPatrolNodes rl_MaxPatrolNodes
#define PatrolNodes rl_PatrolNodes
#define GetRange rl_GetRange
#define GetRangeSquared rl_GetRangeSquared
#define GetRange2D rl_GetRange2D
#define TryToSetMission rl_TryToSetMission
#define RemoveSquaddie rl_RemoveSquaddie
#define mathRnd rl_mathRnd
#define mmAlloc rl_mmAlloc

#include "common.h"
#include "math/math.h"
#include "objects.h"
#include "src/memory.h"

#define MAX_NODE_LINKS 6
#define MAX_ROUTES 24
#define MAX_SNIPER_POINTS 4

#define ROMDEF_NODE_LINK 0x60
#define ROMDEF_NODE 0x61

#define MOVEMENT_FOLLOW_PLAYER 0x13

// Squadron flags.
#define SQUADRON_LINK_FLAG 0x20
#define SQUADRON_NO_ROUTE 0x400

// Set in the result of FindRoute when the route reaches the target.
#define ROUTE_COMPLETE 0x100

typedef enum RouteState {
    ROUTE_FREE,
    ROUTE_OPEN,
    ROUTE_EXPANDED,
    ROUTE_DISCARDED
} RouteState;

typedef enum NodeCommand {
    NODE_SET_BEHAVIOUR = 2,
    NODE_WAIT = 3,
    NODE_MISSION = 4,
    NODE_REMOVE_SQUADRON = 7,
    NODE_TURN = 8,
    NODE_WAIT_ALTERNATE = 9
} NodeCommand;

// Detailed view of PatrolNode.
typedef struct PathNode {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ s32 unk10;
    union {
        /* 0x14 */ s32 flags;
        struct {
            /* 0x14 */ u16 cost;
            /* 0x16 */ u8 id;
            /* 0x17 */ u8 f17hi : 2;
            /* 0x17 */ u8 f17lo : 6;
        } s;
    } u;
    /* 0x18 */ u8 type;
    /* 0x19 */ u8 arg0;
    /* 0x1A */ u8 arg1;
    /* 0x1B */ u8 arg2;
    /* 0x1C */ u8 arg3;
    /* 0x1D */ u8 links[MAX_NODE_LINKS];
    /* 0x23 */ u8 weights[MAX_NODE_LINKS]; // Low 5 bits are the weight.
    /* 0x29 */ u8 lengths[MAX_NODE_LINKS];
    /* 0x2F */ u8 blocker; // Identifier of the squadron using this node.
    /* 0x30 */ u8 group;
    /* 0x31 */ u8 unk31;
    /* 0x32 */ u8 unk32;
    /* 0x33 */ u8 unk33;
} PathNode;

typedef struct Squadron {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 pad1[3];
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 pad5[2];
    /* 0x07 */ u8 unk7;
    /* 0x08 */ u8 pad8[0x20];
    /* 0x28 */ u16 flags;
    /* 0x2A */ u8 pad2A[2];
    /* 0x2C */ u16 objectId;
    /* 0x2E */ s16 timer;
    /* 0x30 */ u8 state;
    /* 0x31 */ u8 mode;
    /* 0x32 */ u8 movement;
    /* 0x33 */ u8 unk33;
    /* 0x34 */ u8 pad34[8];
    /* 0x3C */ s16 nodes; // Previous node in the high byte, current in the low byte.
    /* 0x3E */ s16 unk3E;
    /* 0x40 */ s16 nodeX;
    /* 0x42 */ s16 nodeY;
    /* 0x44 */ s16 nodeZ;
    /* 0x46 */ u8 pad46[2];
    /* 0x48 */ Vec3f position;
    /* 0x54 */ Object *target;
    /* 0x58 */ Object *leader;
    /* 0x5C */ u8 pad5C[8];
    /* 0x64 */ u8 id;
    /* 0x65 */ u8 pad65[0xF];
    /* 0x74 */ u8 sniperNode;
} Squadron;

typedef struct Squaddie {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ Object *next;
    /* 0x2C */ u8 pad2C[0x1E];
    /* 0x4A */ u8 unk4A;
} Squaddie;

// 0x80 byte record in BaddyDataArray.
typedef struct BaddyData {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ u32 pad24_10 : 22;
    /*      */ u32 usesRestrictedNodes : 1;
    /*      */ u32 pad24_0 : 9;
} BaddyData;

typedef struct Route {
    /* 0x00 */ f32 range; // From the last node to the target.
    /* 0x04 */ u16 cost;
    /* 0x06 */ u8 nodes[8];
    /* 0x0E */ u8 last;
    /* 0x0F */ u8 state;
} Route;

// Every ROM definition starts with an identifier and its size.
typedef struct NodeRomDef {
    /* 0x00 */ s16 id;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 pad3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 type;
    /* 0x0B */ u8 arg0;
    /* 0x0C */ u8 arg1;
    /* 0x0D */ u8 arg2;
    /* 0x0E */ u8 arg3;
    /* 0x0F */ u8 node;
    /* 0x10 */ u8 flags;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 pad13;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ s8 unk15;
} NodeRomDef;

typedef struct NodeLinkRomDef {
    /* 0x00 */ s16 id;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 pad3[7];
    /* 0x0A */ u8 from;
    /* 0x0B */ u8 to;
    /* 0x0C */ u8 weight;
    /* 0x0D */ u8 length;
    /* 0x0E */ u8 padE;
    /* 0x0F */ u8 flags; // 0x40 allows from -> to, 0x80 allows to -> from.
} NodeLinkRomDef;

Route gRoutes[MAX_ROUTES];
Route *gCurrentRoute;
f32 gRouteTargetX;
f32 gRouteTargetZ;
u8 gRouteTargetNode;
u32 gRouteBestCost;
Squadron *gNodeSquadron;
BaddyData *gNodeBaddyData;
Object *gNodePlayer;

extern s32 MaxPatrolNodes;
extern PathNode *PatrolNodes;
extern u8 squadsBehaviour;
extern u8 *BaddyDataArray;

Object **squadsGetSquadronList(s32 *count);
Object *squadsGetClosestPlayer(void);
s32 BaddyTypeToIndex(s32 type);
f32 GetRange2D(f32 x1, f32 z1, f32 x2, f32 z2);
s32 TryToSetMission(s32 owner, s32 mission, u8 arg0, u8 arg1, u8 arg2);
void RemoveSquaddie(Object *obj);

// These two exported functions are also called through the import table.
extern u8 rl_GetClosestPatrolNode(f32 x, f32 y, f32 z, s32 group);
extern u8 rl_GetFurthestPatrolNode(f32 x, f32 y, f32 z, s32 group);

void SetBlockedNodes(void) {
    s32 i;
    s32 count;
    PathNode *node;
    Object **list;
    Object *obj;
    Squadron *squadron;

    list = squadsGetSquadronList(&count);
    i = MaxPatrolNodes;
    node = PatrolNodes;
    while (i-- > 0) {
        (node++)->blocker = 0;
    }
    while (count--) {
        obj = list[count];
        squadron = (Squadron *) obj->racer;
        if (squadron->state < 6 && (squadron->movement == 2 || squadron->movement == 12)) {
            if (squadron->nodes & 0xFF) {
                PatrolNodes[squadron->nodes & 0xFF].blocker = squadron->id;
            }
            if ((squadron->nodes & 0xFFFF) >> 8) {
                PatrolNodes[(squadron->nodes & 0xFFFF) >> 8].blocker = squadron->id;
            }
        }
    }
}

u8 GetClosestPatrolNode(f32 x, f32 y, f32 z, s32 group) {
    PathNode *node;
    s32 i;
    f32 range;
    f32 nearest;
    u8 result;

    nearest = 5e9f;
    result = 0;
    i = MaxPatrolNodes - 1;
    node = &PatrolNodes[1];
    if (MaxPatrolNodes == 0) {
        return 0;
    }
    while (i--) {
        if (group == 0 || group == node->group) {
            range = GetRangeSquared(x, y, z, node->x, node->y, node->z);
            if (range < nearest) {
                nearest = range;
                result = node - PatrolNodes;
            }
        }
        node++;
    }
    return result;
}

u8 GetFurthestPatrolNode(f32 x, f32 y, f32 z, s32 group) {
    PathNode *node;
    s32 i;
    f32 range;
    f32 furthest;
    u8 result;

    furthest = 0.0f;
    result = 0;
    node = &PatrolNodes[1];
    i = MaxPatrolNodes - 1;
    while (i--) {
        if (group == 0 || group == node->group) {
            range = GetRangeSquared(x, y, z, node->x, node->y, node->z);
            if (range > furthest) {
                furthest = range;
                result = node - PatrolNodes;
            }
        }
        node++;
    }
    return result;
}

// Finds the open route that ends closest to the target.
Route *patrolFindClosestOpenRoute(void) {
    f32 nearest;
    Route *result;
    s32 i;

    nearest = 5e9f;
    result = NULL;
    for (i = 0; i < MAX_ROUTES; i++) {
        if (gRoutes[i].state == ROUTE_FREE) {
            break;
        }
        if (gRoutes[i].state == ROUTE_OPEN && gRoutes[i].cost < gRouteBestCost && gRoutes[i].last < 7 &&
            gRoutes[i].range < nearest) {
            nearest = gRoutes[i].range;
            result = &gRoutes[i];
        }
    }
    return result;
}

// Extends a route along each link. Returns TRUE when no free route remains.
s32 patrolExpandRoute(Route *route) {
    s32 i;
    s32 j;
    u32 cost;
    s32 link;
    PathNode *node;
    PathNode *next;

    node = &PatrolNodes[route->nodes[route->last]];
    route->state = ROUTE_EXPANDED;
    i = 0;
    while (i < MAX_NODE_LINKS && (link = node->links[i]) != 0) {
        next = &PatrolNodes[link];
        if (next->blocker != 0 && next->blocker != gNodeSquadron->id) {
            i++;
            continue;
        }
        cost = node->lengths[i] + route->cost;
        if (cost < next->u.s.cost) {
            next->u.s.cost = cost;
            j = 0;
            do {
                gCurrentRoute++;
                if (gCurrentRoute > &gRoutes[MAX_ROUTES - 1]) {
                    gCurrentRoute = gRoutes;
                }
                if (!(j++ < MAX_ROUTES)) {
                    return TRUE;
                }
            } while (gCurrentRoute->state != ROUTE_FREE && gCurrentRoute->state != ROUTE_DISCARDED);
            for (j = 0; j <= route->last; j++) {
                gCurrentRoute->nodes[j] = route->nodes[j];
            }
            gCurrentRoute->nodes[j] = node->links[i];
            gCurrentRoute->cost = node->lengths[i] + route->cost;
            gCurrentRoute->last = route->last + 1;
            gCurrentRoute->state = ROUTE_OPEN;
            gCurrentRoute->range = GetRange2D(next->x, next->z, gRouteTargetX, gRouteTargetZ);
            if (gCurrentRoute->nodes[gCurrentRoute->last] == gRouteTargetNode) {
                gRouteBestCost = gCurrentRoute->cost;
            }
        }
        i++;
    }
    return FALSE;
}

// Picks the first step of a complete route, or of the route that got closest.
u16 patrolGetRouteFirstStep(void) {
    f32 nearest;
    Route *route;
    Route *result;
    s32 i;

    nearest = 5e9f;
    route = gRoutes;
    i = MAX_ROUTES;
    while (i--) {
        if (route->nodes[route->last] == gRouteTargetNode && route->state != ROUTE_DISCARDED) {
            return route->nodes[1] | ROUTE_COMPLETE;
        }
        route++;
    }
    result = NULL;
    for (i = 0; i < MAX_ROUTES; i++) {
        if (gRoutes[i].state == ROUTE_FREE) {
            break;
        }
        if (gRoutes[i].state == ROUTE_EXPANDED && gRoutes[i].range < nearest) {
            nearest = gRoutes[i].range;
            result = &gRoutes[i];
        }
    }
    if (result->nodes[1] != 0) {
        return result->nodes[1];
    }
    return result->nodes[0];
}

// Clears the search and opens a route at the start node.
void patrolStartRouteSearch(u8 start) {
    s32 i;
    s32 *word;
    PathNode *node;

    word = (s32 *) gRoutes;
    i = sizeof(gRoutes) / (sizeof(s32));
    while (i--) {
        *word++ = 0;
    }
    gCurrentRoute = gRoutes;
    i = MaxPatrolNodes;
    node = PatrolNodes;
    while (i--) {
        node->u.s.cost = 0xFFFF;
        node++;
    }
    gRouteBestCost = -1;
    PatrolNodes[start].u.s.cost = 0;
    gCurrentRoute->nodes[0] = start;
    gCurrentRoute->state = ROUTE_OPEN;
    gCurrentRoute->range = GetRange2D(PatrolNodes[start].x, PatrolNodes[start].z, gRouteTargetX, gRouteTargetZ);
}

// Returns the next node on the way to the target, with ROUTE_COMPLETE if it can be reached.
u16 patrolFindNextRouteNode(u8 start, u8 target) {
    s32 route;
    u16 result;

    if (start == target) {
        return start;
    }
    gRouteTargetX = PatrolNodes[target].x;
    gRouteTargetZ = PatrolNodes[target].z;
    gRouteTargetNode = target;
    patrolStartRouteSearch(start);
    route = patrolExpandRoute(gCurrentRoute);
    while (TRUE) {
        if (route == 0) {
            route = (s32) patrolFindClosestOpenRoute();
        }
        if (route == 0) {
            result = patrolGetRouteFirstStep();
            break;
        }
        route = patrolExpandRoute((Route *) route);
        if (route == TRUE) {
            result = patrolGetRouteFirstStep();
            break;
        }
    }
    return result;
}

u8 FallBackToSniperPoint(u8 start) {
    s32 i;
    u16 nodes[MAX_SNIPER_POINTS];
    f32 ranges[MAX_SNIPER_POINTS];
    s32 j;
    PathNode *node;
    Object *leader;
    s32 swapped;
    u16 slot;
    f32 temp;
    f32 range;

    leader = gNodeSquadron->leader;
    node = &PatrolNodes[MaxPatrolNodes - 1];
    i = MAX_SNIPER_POINTS;
    while (i--) {
        nodes[i] = 0;
        ranges[i] = 1e9f;
    }
    i = MaxPatrolNodes;
    while (i-- > 0) {
        if (node->u.s.id != gNodeSquadron->sniperNode && node->u.s.id != 0 && (u8) (node->u.flags & 2)) {
            if (GetRange(gNodePlayer->segment.trans.x_position, gNodePlayer->segment.trans.y_position,
                         gNodePlayer->segment.trans.z_position, node->x, node->y, node->z) > 700.0f) {
                range = GetRange(leader->segment.trans.x_position, leader->segment.trans.y_position,
                                 leader->segment.trans.z_position, node->x, node->y, node->z);
                temp = 0.0f;
                j = MAX_SNIPER_POINTS;
                while (j--) {
                    if (ranges[j] > temp) {
                        temp = ranges[j];
                        slot = j;
                    }
                }
                if (range < ranges[slot]) {
                    nodes[slot] = i;
                    ranges[slot] = range;
                }
            }
        }
        node--;
    }
    do {
        swapped = FALSE;
        i = MAX_SNIPER_POINTS - 1;
        while (i--) {
            if (ranges[i] < ranges[i + 1]) {
                temp = nodes[i];
                nodes[i] = nodes[i + 1];
                nodes[i + 1] = temp;
                temp = ranges[i];
                ranges[i] = ranges[i + 1];
                ranges[i + 1] = temp;
                swapped = TRUE;
            }
        }
    } while (swapped);
    i = MAX_SNIPER_POINTS;
    while (i--) {
        if (nodes[i] == 0) {
            break;
        }
        slot = patrolFindNextRouteNode(start, nodes[i]);
        if (slot & ROUTE_COMPLETE) {
            return slot;
        }
    }
    return patrolFindNextRouteNode(start, nodes[MAX_SNIPER_POINTS - 1]);
}

// Returns zero if the squadron can move to a node, a negative reason, or the blocking squadron.
s32 patrolGetNodeBlockStatus(u8 index, u8 previous) {
    PathNode *node;

    if (index == previous) {
        return -1;
    }
    if (!index) {
        return -2;
    }
    if ((u8) (PatrolNodes[index].u.flags & 4) && !gNodeBaddyData->usesRestrictedNodes) {
        return -3;
    }
    return PatrolNodes[index].blocker;
}

u8 GetNextNodeNumber(u8 state, u8 current, u8 previous) {
    s32 i;
    s32 count;
    s32 total;
    u8 next;
    u8 blocked;
    s32 group;
    s32 result;
    PathNode *node;

    total = 0;
    count = 0;
    blocked = FALSE;
    node = &PatrolNodes[current];
    if (gNodePlayer == NULL) {
        return 0;
    }
    gNodeSquadron->flags &= ~SQUADRON_NO_ROUTE;
    if (current) {
        group = PatrolNodes[current].group;
    } else {
        group = 0;
    }
    if (gNodeSquadron->movement == MOVEMENT_FOLLOW_PLAYER) {
        next = rl_GetFurthestPatrolNode(gNodePlayer->segment.trans.x_position, gNodePlayer->segment.trans.y_position,
                                        gNodePlayer->segment.trans.z_position, group);
        next = patrolFindNextRouteNode(current, next);
        if (next == current) {
            gNodeSquadron->flags |= SQUADRON_NO_ROUTE;
        }
        return next;
    }
    i = MAX_NODE_LINKS;
    if (state == 3) {
        next = rl_GetClosestPatrolNode(gNodePlayer->segment.trans.x_position, gNodePlayer->segment.trans.y_position,
                                       gNodePlayer->segment.trans.z_position, group);
        next = patrolFindNextRouteNode(current, next);
        if (next == current) {
            gNodeSquadron->flags |= SQUADRON_NO_ROUTE;
        }
        return next;
    }
    while (i--) {
        result = patrolGetNodeBlockStatus(node->links[i], previous);
        if (result == 0) {
            count++;
            total += node->weights[i] & 0x1F;
        } else if (result > 1) {
            blocked = TRUE;
        }
    }
    if (count == 0) {
        if (blocked) {
            return current;
        }
        return (previous != 0) ? previous : current;
    }
    next = mathRnd(1, total);
    total = 0;
    i = MAX_NODE_LINKS;
    while (i--) {
        if (patrolGetNodeBlockStatus(node->links[i], previous) == 0) {
            total += node->weights[i] & 0x1F;
            if (total >= next) {
                if (node->weights[i] & 0x20) {
                    gNodeSquadron->flags |= SQUADRON_LINK_FLAG;
                } else {
                    gNodeSquadron->flags &= ~SQUADRON_LINK_FLAG;
                }
                return node->links[i];
            }
        }
    }
    return previous;
}

void PerformNodeCommand(Object *obj, PathNode *node) {
    Object *leader;
    Squaddie *squaddie;
    Object *next;
    s32 i;

    leader = gNodeSquadron->leader;
    squaddie = (Squaddie *) leader->racer;
    switch (node->type) {
        case NODE_SET_BEHAVIOUR:
            gNodeSquadron->unk4 = gNodeSquadron->unk7 = squadsBehaviour = node->arg0;
            gNodeSquadron->nodes = 0;
            gNodeSquadron->unk3E = 0;
            break;
        case NODE_WAIT:
        case NODE_WAIT_ALTERNATE:
            TryToSetMission(2, 19, node->arg0, node->arg1, node->arg2);
            break;
        case NODE_MISSION:
            if (TryToSetMission(2, 2, node->arg0, node->arg1, node->arg2)) {
                squaddie->unk4A = node->arg3;
            }
            break;
        case NODE_REMOVE_SQUADRON:
            i = gNodeSquadron->count;
            while (i--) {
                next = squaddie->next;
                RemoveSquaddie(leader);
                leader = next;
                if (next == NULL) {
                    break;
                }
                squaddie = (Squaddie *) leader->racer;
            }
            break;
        case NODE_TURN:
            gNodeSquadron->unk33 = 34;
            obj->segment.trans.rotation.x = node->arg1 << 8;
            gNodeSquadron->unk3E = 0;
            break;
    }
}

s32 EnsureValidNode(void) {
    PathNode *node;

    if ((gNodeSquadron->nodes & 0xFF) == 0) {
        gNodeSquadron->nodes = rl_GetClosestPatrolNode(gNodeSquadron->position.x, gNodeSquadron->position.y,
                                                       gNodeSquadron->position.z, 0);
        node = &PatrolNodes[gNodeSquadron->nodes & 0xFF];
        gNodeSquadron->nodeX = node->x;
        gNodeSquadron->nodeY = node->y;
        gNodeSquadron->nodeZ = node->z;
        if (gNodeSquadron->nodes == 0) {
            squadsBehaviour = 3;
            return FALSE;
        }
    }
    return TRUE;
}

void PatrolPathsInit(NodeRomDef *list, s32 size) {
    s32 offset;
    s32 linkOffset;
    s32 i;
    s32 j;
    s32 found;
    s32 group;
    PathNode *node;
    PathNode *linked;
    NodeRomDef *def;
    NodeLinkRomDef *link;

    MaxPatrolNodes = 1;
    offset = 0;
    def = list;
    while (offset < size) {
        if (def->id == ROMDEF_NODE) {
            MaxPatrolNodes++;
        }
        offset += def->size;
        def = (NodeRomDef *) ((u8 *) def + def->size);
    }
    if (MaxPatrolNodes >= 2) {
        PatrolNodes = (PathNode *) mmAlloc(MaxPatrolNodes * sizeof(PathNode), COLOUR_TAG_YELLOW);
    } else {
        MaxPatrolNodes = 0;
        PatrolNodes = NULL;
    }
    if (MaxPatrolNodes == 0) {
        return;
    }
    offset = 0;
    def = list;
    while (offset < size) {
        if (def->id == ROMDEF_NODE) {
            node = &PatrolNodes[def->node];
            link = NULL;
            node->x = def->x;
            node->y = def->y;
            node->z = def->z;
            node->u.s.id = def->node;
            node->u.s.f17hi = def->unk15;
            node->u.s.f17lo = def->flags;
            node->type = def->type;
            node->arg0 = def->arg0;
            node->arg1 = def->arg1;
            node->arg2 = def->arg2;
            node->arg3 = def->arg3;
            node->group = 0;
            node->unk31 = def->unk14;
            node->unk10 = 0;
            node->unk32 = def->unk11;
            node->unk33 = def->unk12;
            linkOffset = 0;
            i = 0;
            link = (NodeLinkRomDef *) list;
            while (linkOffset < size) {
                if (link->id == ROMDEF_NODE_LINK && (link->from == node->u.s.id || link->to == node->u.s.id)) {
                    if (link->from == node->u.s.id) {
                        if (link->flags & 0x40) {
                            found = link->to;
                        } else {
                            found = -1;
                        }
                    } else {
                        if (link->flags & 0x80) {
                            found = link->from;
                        } else {
                            found = -1;
                        }
                    }
                    if (found != -1 && i < MAX_NODE_LINKS) {
                        node->links[i] = found;
                        node->weights[i] = (link->weight & 0x1F) | (link->flags & ~0x1F);
                        node->lengths[i] = link->length;
                        i++;
                    }
                }
                linkOffset += link->size;
                link = (NodeLinkRomDef *) ((u8 *) link + link->size);
            }
            while (i < MAX_NODE_LINKS) {
                node->links[i] = 0;
                node->weights[i] = 0;
                node->lengths[i] = 0;
                i++;
            }
        }
        offset += def->size;
        def = (NodeRomDef *) ((u8 *) def + def->size);
    }

    // Number each set of connected nodes.
    group = 1;
    while (TRUE) {
        found = FALSE;
        node = &PatrolNodes[1];
        i = MaxPatrolNodes - 1;
        while (i--) {
            if (node->group == 0) {
                node->group = group;
                found = TRUE;
                break;
            }
            node++;
        }
        if (!found) {
            break;
        }
        do {
            found = FALSE;
            node = &PatrolNodes[1];
            i = MaxPatrolNodes - 1;
            while (i--) {
                if (node->group == group) {
                    for (j = 0; j < MAX_NODE_LINKS; j++) {
                        if (node->links[j]) {
                            if (!PatrolNodes[node->links[j]].group) {
                                PatrolNodes[node->links[j]].group = group;
                                found = TRUE;
                            }
                        } else {
                            break;
                        }
                    }
                }
                node++;
            }
        } while (found == TRUE);
        group++;
    }
}

void CopyStaticsToPatrolNodes(Object *obj) {
    s32 index;

    gNodeSquadron = (Squadron *) obj->racer;
    index = BaddyTypeToIndex(gNodeSquadron->objectId);
    gNodePlayer = squadsGetClosestPlayer();
    if (index != -1) {
        gNodeBaddyData = (BaddyData *) ((index << 7) + BaddyDataArray);
    } else {
        gNodeBaddyData = NULL;
    }
}
