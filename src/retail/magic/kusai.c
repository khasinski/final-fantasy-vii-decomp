//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define PUFF_COUNT 222
#define PUFFS_PER_FRAME 4
#define PUFFS_START 2
#define PUFFS_END 33
#define HIT_FRAME 40
#define ATTACK_FRAMES 48

typedef struct {
    SVECTOR pos;
    s16 scale;
    s16 pad0A[3];
} MagicPuff;

// Of the attack: the box the puffs rise in. Each frame takes some puffs of the pool.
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
    s16 firstPuff; // of the puffs of a frame: the first in the pool
    s16 pad1A[3];
} MagicSmokeEffect;

extern MagicSmokeEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicPuff;
extern s32 g_MagicTargets;
extern s32 g_MagicNextPuff;
extern MagicPuff g_MagicPuffs[PUFF_COUNT];
extern MagicSmokeEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawPuffs(void) {
    MagicSmokeEffect* effect = CURRENT_EFFECT;
    s32 puff;
    s32 i;

    g_MagicPuff.frameIndex = effect->frame;
    puff = effect->firstPuff;
    for (i = 0; i < PUFFS_PER_FRAME; i++) {
        BattleSetBillboardMatrix(&g_MagicPuffs[puff].pos, g_MagicPuffs[puff].scale, -(g_MagicPuffs[puff].scale >> 2));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
        if (++puff >= PUFF_COUNT) {
            puff = 0;
        }
    }
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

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
    if (effect->frame >= PUFFS_START && effect->frame < PUFFS_END) {
        puff = g_MagicNextPuff;
        puffs = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuffs)];
        puffs->firstPuff = puff;
        for (i = 0; i < PUFFS_PER_FRAME; i++) {
            scale = rand() % 4096 + 2048;
            g_MagicPuffs[puff].pos.vx = effect->pos.vx + rand() % effect->width - effect->radius;
            g_MagicPuffs[puff].pos.vy = effect->pos.vy - rand() % effect->height + effect->rise;
            g_MagicPuffs[puff].pos.vz = effect->pos.vz + rand() % effect->width - effect->radius;
            g_MagicPuffs[puff].scale = (effect->scale * scale) >> 12;
            if (++puff >= PUFF_COUNT) {
                puff = 0;
            }
        }
        g_MagicNextPuff = puff;
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginSmoke(void) {
    MagicSmokeEffect* effect = CURRENT_EFFECT;
    s32 half;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSmoke)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -1344;
    effect->radius = 2240;
    effect->width = 4480;
    effect->scale = 10194;
    half = -(effect->pos.vy >> 1);
    effect->rise = half;
    effect->height = half * 3;
    effect->rise <<= 1;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginSmoke);
    g_MagicTargets = targets;
    g_MagicNextPuff = 0;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0xA2);
}
