// RunLink resolves these imports on load. Keep the original header prototypes.
#define squadsGetSquadronList rl_squadsGetSquadronList
#define squadsGetClosestPlayer rl_squadsGetClosestPlayer
#define runlinkSetDestructTimer rl_runlinkSetDestructTimer
#define squadsIsTribal rl_squadsIsTribal
#define GetRangeSquared rl_GetRangeSquared
#define IsPointInRegionIdx rl_IsPointInRegionIdx
#define Arctanf rl_Arctanf
#define hitsCheckLineOfSight rl_hitsCheckLineOfSight
#define BTSBStandardFire rl_BTSBStandardFire

#include "common.h"
#include "objects.h"
#include "runLink.h"

#define FORMATION_REGION 17

typedef struct Squadron {
    /* 0x00 */ u8 pad0[0x1F];
    /* 0x1F */ u8 sightRange; // In units of 64.
    /* 0x20 */ u8 sightAngle;
    /* 0x21 */ u8 pad21[0xB];
    /* 0x2C */ u16 objectId;
    /* 0x2E */ u8 pad2E[0x4];
    /* 0x32 */ u8 formation;
    /* 0x33 */ u8 pad33[0x25];
    /* 0x58 */ Object *leader;
    /* 0x5C */ u8 pad5C[0x1E];
    /* 0x7A */ s8 region;
} Squadron;

typedef struct Squaddie {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ u16 pad4_1 : 15;
    /*      */ u16 seenPlayer : 1;
    /* 0x06 */ u8 pad6[0x1E];
    /* 0x24 */ Object *owner;
    /* 0x28 */ Object *next;
    /* 0x2C */ u8 pad2C[0x38];
    /* 0x64 */ Object *enemy;
    /* 0x68 */ Vec3f eye;
    /* 0x74 */ u8 pad74[0x32];
    /* 0xA6 */ s16 health;
} Squaddie;

extern s32 rl___MODULE00140;

// This caller only matches with an s32 result. math/math.h declares u16.
s32 Arctanf(f32 x, f32 z);
Object **squadsGetSquadronList(s32 *count);
Object *squadsGetClosestPlayer(void);
int squadsIsTribal(s32 objectId);
s32 IsPointInRegionIdx(f32 x, f32 z, s32 index);
s32 hitsCheckLineOfSight(Object *source, Object *target, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1);
void BTSBStandardFire(Object *obj);

s32 __MODULE00140 = 140;

void BTSBBlackAnt(Object *obj) {
    Squaddie *squad;
    Squadron *squadron;
    Object **list;
    s32 count;
    Object *player;
    Object *target;
    Object *other;
    Squaddie *otherSquad;
    f32 nearest;
    f32 playerRange;
    f32 range;
    f32 x;
    f32 y;
    f32 z;
    s16 angle;

    squad = (Squaddie *) obj->racer;
    squadron = (Squadron *) squad->owner->racer;
    nearest = 5e9f;
    list = squadsGetSquadronList(&count);
    x = squad->eye.x;
    y = squad->eye.y;
    z = squad->eye.z;
    target = NULL;
    playerRange = -1.0f;
    player = squadsGetClosestPlayer();
    runlinkSetDestructTimer(rl___MODULE00140, 10, 5);
    while (count--) {
        other = list[count];
        if (squadsIsTribal(((Squadron *) other->racer)->objectId)) {
            other = ((Squadron *) other->racer)->leader;
            while (other != NULL) {
                otherSquad = (Squaddie *) other->racer;
                if (other->unkA0 == 0 && otherSquad->health > 0) {
                    range = GetRangeSquared(other->segment.trans.x_position, other->segment.trans.y_position,
                                            other->segment.trans.z_position, x, y, z);
                    if (range < nearest) {
                        if (squadron->formation != FORMATION_REGION ||
                            IsPointInRegionIdx(other->segment.trans.x_position, other->segment.trans.z_position,
                                               squadron->region)) {
                            nearest = range;
                            target = other;
                        }
                    }
                }
                other = otherSquad->next;
            }
        }
    }
    if (!squad->seenPlayer) {
        angle = Arctanf(x - player->segment.trans.x_position, z - player->segment.trans.z_position);
        if (angle < 0) {
            angle = -angle;
        }
        playerRange = GetRangeSquared(x, y, z, player->segment.trans.x_position, player->segment.trans.y_position,
                                      player->segment.trans.z_position);
        if (playerRange < (squadron->sightRange << 12) * squadron->sightRange) {
            if (angle < squadron->sightAngle * 91) {
                if (!hitsCheckLineOfSight(obj, player, x, y, z, player->unk4C->unkC, player->unk4C->unk10,
                                          player->unk4C->unk14)) {
                    squad->seenPlayer = TRUE;
                }
            }
        }
    }
    if (squad->seenPlayer) {
        if (playerRange == -1.0f) {
            playerRange = GetRangeSquared(x, y, z, player->segment.trans.x_position,
                                          player->segment.trans.y_position, player->segment.trans.z_position);
        }
        if (playerRange * 2.0f < nearest) {
            target = player;
        }
    }
    if (target != NULL) {
        squad->enemy = target;
    } else {
        squad->enemy = player;
    }
    BTSBStandardFire(obj);
}
