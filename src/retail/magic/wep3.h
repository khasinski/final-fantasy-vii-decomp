#ifndef RETAIL_MAGIC_WEP3_H
#define RETAIL_MAGIC_WEP3_H

#include "effect.h"

#define TRAIL_COUNT 8
#define TRAIL_POINTS 10

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a ring, vx and vz: angles, vy and pad: how fast they change
    s16 size;
    s16 growth;
    s16 trail;
    s16 pad1A;
    s16 delay; // of the main effect and an orb: the trail to use
    s16 growFrames;
} MagicWeaponEffect;

typedef struct {
    s16 startFrame;
    s16 frame;
    VECTOR direction;
    s16 width;
    s16 widthSpeed;
    s16 length;
    s16 lengthSpeed;
    s16 pad1C[2];
} MagicRayEffect;

// The latest points of an orb, oldest first.
typedef struct {
    s32 write;
    s32 read;
    s32 count;
    s32 length;
    s32 last; // index of the newest point
    s32 previous;
    SVECTOR* points[TRAIL_POINTS];
} MagicOrbTrail;

#define WEAPON_MODEL ((ModelRenderDesc*)0x1F800000)

extern MagicWeaponEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicSourcePos;
extern SVECTOR g_MagicTargetPos; // pad: the target's radius
extern VECTOR g_MagicDirection;
extern s32 g_MagicTargets;
extern s32 g_MagicTarget;

void MagicSelectPage(void);
s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicTrailPush(MagicOrbTrail* trail, SVECTOR* point);
void MagicDrawGlow(void);
void MagicDrawFlash(void);
void MagicDrawOrb(void);
void MagicDrawWave(void);
void MagicDrawRay(void);
void MagicDrawRing(void);
void MagicDrawSpark(void);
void MagicUpdateOrb(void);
void MagicUpdateRays(void);
void MagicUpdate(void);

#endif
