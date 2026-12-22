// RunLink resolves these imports on load. Keep the original header prototypes.
#define squadsGetChildPolyPosition rl_squadsGetChildPolyPosition
#define BTSBStandardFire rl_BTSBStandardFire
#define hitInitObjectHit rl_hitInitObjectHit
#define amSndPlayXYZ rl_amSndPlayXYZ
#define amSndSetXYZ rl_amSndSetXYZ
#define trackMakePolylist rl_trackMakePolylist
#define trackGetIntersect rl_trackGetIntersect
#define partUpdateTriggers rl_partUpdateTriggers

#include "common.h"
#include "audio.h"
#include "track.h"

#define SOUND_LASER_BEAM 293

// Creation record passed to LaserBeamInit.
typedef struct LaserBeamEntry {
    /* 0x00 */ u8 pad0[0x4];
    /* 0x04 */ s16 startX;
    /* 0x06 */ s16 startY;
    /* 0x08 */ s16 startZ;
    /* 0x0A */ u8 padA[0x2];
    /* 0x0C */ Vec3f end;
    /* 0x18 */ u8 hitType;
    /* 0x19 */ u8 pad19[0x3];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
} LaserBeamEntry;

typedef struct LaserBeam {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ Vec3f start;
    /* 0x10 */ Vec3f end;
    /* 0x1C */ u8 hitType;
    /* 0x1D */ u8 pad1D[0x3];
    /* 0x20 */ Triangle triangles[2];
    /* 0x40 */ u8 pad40[0x40];
    /* 0x80 */ u8 unk80;
    /* 0x81 */ u8 pad81[0x7];
    /* 0x88 */ s32 unk88;
    /* 0x8C */ s32 unk8C;
    /* 0x90 */ SoundMask *soundMask;
} LaserBeam;

typedef struct Squaddie {
    /* 0x00 */ u8 pad0[0xAC];
    /* 0xAC */ Object *beam;
} Squaddie;

// Collision data at ObjectHeader + 0x50.
typedef struct ObjectCollision {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 surface;
} ObjectCollision;

typedef struct BeamObjectHeader {
    /* 0x00 */ u8 pad0[0x50];
    /* 0x50 */ ObjectCollision *collision;
} BeamObjectHeader;

// trackGetIntersect clears this block through 0x27.
typedef struct TrackIntersect {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ f32 unk4[7];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 unk24;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
} TrackIntersect;

void squadsGetChildPolyPosition(s32 index, f32 *x, f32 *y, f32 *z);
void BTSBStandardFire(Object *obj);
void hitInitObjectHit(Object *obj, s32 arg1, s32 arg2, s32 arg3, s16 arg4, s16 arg5, s16 arg6, f32 arg7, f32 arg8,
                      f32 arg9, f32 arg10, u16 arg11);
s32 trackGetIntersect(Object *obj, Vec3f *start, Vec3f *end, f32 radius, u16 surface, TrackIntersect *result);
void partUpdateTriggers(Object *obj, s32 updateRate);

void BTSBSpannerHand(Object *obj) {
    Squaddie *squad;
    Object *beamObj;
    LaserBeam *beam;
    f32 x;
    f32 y;
    f32 z;

    squad = (Squaddie *) obj->racer;
    beamObj = squad->beam;
    if (beamObj != NULL) {
        beam = (LaserBeam *) beamObj->racer;
        squadsGetChildPolyPosition(0, &x, &y, &z);
        beam->start.x = x;
        beam->start.y = y;
        beam->start.z = z;
        beamObj->segment.trans.x_position = beam->end.x;
        beamObj->segment.trans.y_position = beam->end.y;
        beamObj->segment.trans.z_position = beam->end.z;
    }
    BTSBStandardFire(obj);
}

void LaserBeamInit(Object *obj, LaserBeamEntry *entry) {
    LaserBeam *beam;

    beam = (LaserBeam *) obj->racer;
    beam->triangles[0].flags = BACKFACE_DRAW;
    beam->triangles[0].vi0 = 0;
    beam->triangles[0].uv0.u = 0;
    beam->triangles[0].uv0.v = 0;
    beam->triangles[0].vi1 = 1;
    beam->triangles[0].uv1.u = 0;
    beam->triangles[0].uv1.v = 0;
    beam->triangles[0].vi2 = 2;
    beam->triangles[0].uv2.u = 0;
    beam->triangles[0].uv2.v = 0;
    beam->triangles[1].flags = BACKFACE_DRAW;
    beam->triangles[1].vi0 = 1;
    beam->triangles[1].uv0.u = 0;
    beam->triangles[1].uv0.v = 0;
    beam->triangles[1].vi1 = 2;
    beam->triangles[1].uv1.u = 0;
    beam->triangles[1].uv1.v = 0;
    beam->triangles[1].vi2 = 3;
    beam->triangles[1].uv2.u = 0;
    beam->triangles[1].uv2.v = 0;
    beam->unk0 = entry->unk1C;
    beam->start.x = entry->startX;
    beam->start.y = entry->startY;
    beam->start.z = entry->startZ;
    obj->segment.trans.x_position = beam->end.x = entry->end.x;
    obj->segment.trans.y_position = beam->end.y = entry->end.y;
    obj->segment.trans.z_position = beam->end.z = entry->end.z;
    beam->hitType = entry->hitType;
    obj->segment.unk1C = 0.0f;
    obj->segment.unk20 = 0.0f;
    obj->segment.unk24 = 0.0f;
    beam->unk80 = 0;
    beam->unk88 = entry->unk20;
    beam->unk8C = entry->unk24;
    hitInitObjectHit(obj, entry->hitType << 8, 1, 4, 0, 0, 0, 4.0f, 4.0f, -1.0f, 1.0f, 17);
}

void LaserBeamControl(Object *obj, s32 updateRate) {
    LaserBeam *beam;
    TrackIntersect result;

    beam = (LaserBeam *) obj->racer;
    if (beam->soundMask == NULL) {
        amSndPlayXYZ(SOUND_LASER_BEAM, obj->segment.trans.x_position, obj->segment.trans.y_position,
                     obj->segment.trans.z_position, 1, &beam->soundMask);
    } else {
        amSndSetXYZ(beam->soundMask, obj->segment.trans.x_position, obj->segment.trans.y_position,
                    obj->segment.trans.z_position);
    }
    trackMakePolylist(1, &beam->start, &obj->segment.trans.position,
                      &((BeamObjectHeader *) obj->segment.header)->collision->radius, 0xCE000000, 0, 0);
    trackGetIntersect(obj, &beam->start, &beam->end,
                      ((BeamObjectHeader *) obj->segment.header)->collision->radius,
                      ((BeamObjectHeader *) obj->segment.header)->collision->surface, &result);
    obj->unk84 = 1;
    partUpdateTriggers(obj, updateRate);
}
