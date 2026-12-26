#ifndef RETAIL_MAGIC_MOD_H
#define RETAIL_MAGIC_MOD_H

#include "play_sound.h"
#include "launch.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: the place of the target
    s16 angle;
    s16 type;   // which animation
    s16 radius; // of the coil; of a streak: 1/8 of the distance and its brightness; of the glow: its size
    s16 step;   // the frame in which the serpent arrives; of a streak: its picture
    s16 target;
    s16 caster;
} MagicSerpentEffect;

#define TRAIL_LENGTH 16
#define SEGMENT_COUNT 14
#define FULL_LEVEL 16
#define GLOW_FRAMES 60 // of the glow and the streaks
#define SPARKLES_FRAMES 30
#define STREAK_COUNT 32

extern MagicSerpentEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTrail[TRAIL_LENGTH];
extern s32* g_MagicSegmentModels[SEGMENT_COUNT];
extern s16 g_MagicSegmentScales[SEGMENT_COUNT];

#endif
