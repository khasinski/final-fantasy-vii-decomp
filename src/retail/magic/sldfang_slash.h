#ifndef MAGIC_SLDFANG_SLASH_H
#define MAGIC_SLDFANG_SLASH_H

#include "point_trail.h"
#include "attack_target.h"

#define TRAILS 6
#define HAND_BONE 10
#define CLAW_HEIGHT -380
#define SHORT_TRAIL_LENGTH 16

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 padE;
    s16 radius;
    s16 reach;
    s16 trail;
    s16 pad16[5];
} MagicSlashEffect;

// How a set of three claws looks and turns.
typedef struct {
    CVECTOR far;
    CVECTOR color;
    s32 turn;
    s32 step;
} MagicSlashLook;

extern MagicSlashEffect g_BattleEffectSlots[];
extern MagicTrail g_MagicTrails[TRAILS];
extern SVECTOR g_MagicTrailPoints[TRAILS][TRAIL_LENGTH];
extern MagicSlashLook g_MagicSlashLooks[2];

#endif
