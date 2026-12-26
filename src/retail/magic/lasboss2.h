#ifndef RETAIL_MAGIC_LASBOSS2_H
#define RETAIL_MAGIC_LASBOSS2_H

#include "play_sound.h"

#define STAR_COUNT 100

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;       // of the scene: set, but nothing reads it
    SVECTOR targetPos; // of the scene: set, but nothing reads it
    s16 kind;          // of a backdrop and a glow: the picture; of a swirl: how fast it turns
    s16 pad16;
    s16 scale;
    s16 level;
    s16 pad1C[2];
} MagicSceneEffect;

extern MagicSceneEffect g_BattleEffectSlots[];

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;
    s16 velocityX; // like the next, only used by the first Japanese release
    s16 velocityY;
    s16 pad10[2];
} MagicStar;

extern MagicStar g_MagicStars[STAR_COUNT];

#endif
