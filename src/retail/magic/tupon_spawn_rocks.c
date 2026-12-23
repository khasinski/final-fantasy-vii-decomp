//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR path; // way to the target
    s16 pad14[2];
    s16 scale;
    s16 pad1A[3];
} TuponRockEffect;

extern TuponRockEffect g_BattleEffectSlots[];

#define ROCK_FRAMES 16

// A rock sprite that flies along its path, bent by a sine.
void MagicDrawTuponRock(void) {
    TuponRockEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;
    s32 index;

    if (frame < ROCK_FRAMES) {
        t = (frame << 12) / ROCK_FRAMES;
        g_MagicRockPos->vx = effect->pos.vx + ((effect->path.vx * t) >> 12);
        g_MagicRockPos->vy = effect->pos.vy + ((effect->path.vy * t) >> 12);
        g_MagicRockPos->vz = effect->pos.vz + ((effect->path.vz * t) >> 12);
        g_MagicRockPos->vy += (((effect->path.vz * rsin(t / 2)) >> 12) * 5) >> 5;
        g_MagicRockPos->vz -= (((effect->path.vy * rsin(t / 2)) >> 12) * 5) >> 5;
        index = (t * 16) >> 12;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    MagicSetSpriteMatrix(g_MagicRockPos, effect->scale, 0);
    g_MagicRockSprite.frames = g_MagicRockFrames[index];
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicRockSprite, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Throws two rocks per frame into a circle of radius 2000 for 40 frames.
void MagicSpawnTuponRocks(void) {
    TuponRockEffect* effect = CURRENT_EFFECT;
    TuponRockEffect* child;
    s32 i;
    s32 angle;
    s32 radius;

    if (!g_BattlePaused) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTuponRock)];
            child->pos = g_MagicOriginPos;
            angle = rand() & 0xFFF;
            radius = rand() % 2000;
            child->path.vx = ((radius * rsin(angle)) >> 12) - g_MagicOriginPos.vx;
            child->path.vy = -g_MagicOriginPos.vy;
            child->path.vz = ((radius * rcos(angle)) >> 12) + SUMMON_DISTANCE - g_MagicOriginPos.vz;
            child->scale = rand() % 0x1000 + 0x2000;
        }
        effect->frame++;
        if (effect->frame >= 40) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
