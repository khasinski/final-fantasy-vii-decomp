//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define PUFF_COUNT 444
#define PUFFS_PER_FRAME 3

// The pad of a puff is its scale.
// Of the attack: the box the puffs rise in. Each frame takes 3 puffs of the pool.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 width;
    s16 rise;
    s16 height;
    s16 scale;
    s16 pad16;
    s16 target; // of a page of puffs: its first
    s16 pad1A[3];
} MagicSmokeEffect;

extern MagicSmokeEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicPuff;
extern s32 g_MagicNextPuff;
extern SVECTOR g_MagicPuffs[PUFF_COUNT];
extern MagicSmokeEffect* g_MagicPageTask;

#define PUFFS_PER_PAGE PUFFS_PER_FRAME
#define PUFF_LAST_FRAME 7
#include "puff_page.c"

void MagicUpdateSmoke(void) {
    MagicSmokeEffect* effect;
    MagicSmokeEffect* puffs;
    s32 scale;
    s32 puff;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame >= 2 && effect->frame < 28) {
        puff = g_MagicNextPuff;
        puffs = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuffs)];
        puffs->target = puff;
        for (i = 0; i < PUFFS_PER_FRAME; i++) {
            scale = rand() % 4096 + 2048;
            g_MagicPuffs[puff].vx = effect->pos.vx + rand() % effect->width - effect->radius;
            g_MagicPuffs[puff].vy = effect->pos.vy - rand() % effect->height + effect->rise;
            g_MagicPuffs[puff].vz = effect->pos.vz + rand() % effect->width - effect->radius;
            g_MagicPuffs[puff].pad = (effect->scale * scale) >> 12;
            if (++puff >= PUFF_COUNT) {
                puff = 0;
            }
        }
        g_MagicNextPuff = puff;
    }
    if (effect->frame == 28) {
        BattleQueueTargetImpact(effect->target);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0xB1);
    }
    if (effect->frame >= 35) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnSmoke(s32 target, s32 caster) {
    MagicSmokeEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSmoke)];
    s32 radius;
    s32 half;

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    radius = g_BattleModels[target].collisionRadius + 224;
    if (radius > 1266) {
        radius = 1266;
    }
    effect->radius = radius;
    effect->width = radius * 2;
    half = -(effect->pos.vy >> 1);
    effect->rise = half;
    effect->height = half * 4;
    effect->scale = (radius << 12) / 540;
    effect->target = target;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 1, MagicSpawnSmoke);
    g_MagicNextPuff = 0;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x134);
}
