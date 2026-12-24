//! PSYQ=3.3 CC1=2.6.3
#include "smoke.h"

#define PUFF_COUNT 444
#define PUFFS_PER_FRAME 4

extern SVECTOR g_MagicPuffs[PUFF_COUNT]; // pad: the scale
extern u_long g_MagicTexture[];

void MagicDrawPuffs(void) {
    MagicSmokeEffect* effect = CURRENT_EFFECT;
    s32 puff;
    s32 i;

    g_MagicPuff.frameIndex = effect->frame;
    puff = effect->u.firstPuff;
    for (i = 0; i < PUFFS_PER_FRAME; i++) {
        BattleSetBillboardMatrix(&g_MagicPuffs[puff], g_MagicPuffs[puff].pad, -(g_MagicPuffs[puff].pad >> 2));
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
    if (effect->frame >= 2 && effect->frame < 28) {
        puff = g_MagicNextPuff;
        puffs = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuffs)];
        puffs->u.firstPuff = puff;
        for (i = 0; i < PUFFS_PER_FRAME; i++) {
            scale = rand() % 4096 + 2048;
            g_MagicPuffs[puff].vx = effect->pos.vx + rand() % effect->width - effect->radius;
            g_MagicPuffs[puff].vy = -(rand() % effect->rise);
            g_MagicPuffs[puff].vz = effect->pos.vz + rand() % effect->width - effect->radius;
            g_MagicPuffs[puff].pad = (effect->scale * scale) >> 12;
            if (++puff >= PUFF_COUNT) {
                puff = 0;
            }
        }
        g_MagicNextPuff = puff;
    }
    if (effect->frame == 12) {
        BattleQueueTargetImpact(effect->u.target);
    }
    if (effect->frame >= 40) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnSmoke(s32 target, s32 caster) {
    MagicSmokeEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSmoke)];
    s32 radius;

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    radius = g_BattleModels[target].collisionRadius + 224;
    if (radius > 1266) {
        radius = 1266;
    }
    effect->radius = radius;
    effect->width = radius * 2;
    effect->rise = -(effect->pos.vy << 1);
    effect->scale = (radius << 12) / 450;
    effect->u.target = target;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 1, MagicSpawnSmoke);
    g_MagicNextPuff = 0;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x134);
}
