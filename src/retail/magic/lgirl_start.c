//! PSYQ=3.3 CC1=2.6.3
#include "lgirl.h"

extern SpriteRenderDesc g_MagicRing;
extern MagicTrail g_MagicTrails[];
extern MagicGirlEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawRing(void) {
    MagicGirlEffect* effect = CURRENT_EFFECT;
    s32 level;

    if (effect->frame >= 6) {
        level = -0x80 - (effect->frame - 6) * 21;
    } else {
        level = 0x80;
    }
    g_MagicRing.color.r = g_MagicRing.color.g = g_MagicRing.color.b = level;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size = (effect->growth * rsin(effect->angle)) >> 12;
        effect->angle += effect->turn;
        effect->turn -= effect->turn / 6;
        effect->frame++;
    }
}

void MagicUpdateKiss(void) {
    MagicGirlEffect* effect;
    MagicGirlEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 6) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->pos = g_MagicSourcePos;
        child->size = 0xC00;
    }
    if (effect->frame == 14) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawKiss)];
        child->pos.vx = 230;
        child->pos.vy = -270;
        child->pos.vz = -600;
        child->pos.pad = 200;
        child->center = child->pos;
        child->center.pad = 60;
        child->size = child->growth = 409;
        child->angle = 0x800;
        child->turn = 500;
        child->trail = 0;
        g_MagicTrails[0].write = g_MagicTrails[0].read = g_MagicTrails[0].count = 0;
        g_MagicTrails[0].last = -1;
        g_MagicTrails[0].length = 6;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicSourcePos), 0x10D);
    }
    if (effect->frame == 30) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if ((1 << i) & g_MagicTargets) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->size = 0;
                child->growth = 0x4B00;
                child->angle = child->turn = 350;
            }
        }
        BattleAkaoCommand(0x20, BattleEntityGetStereoPan(g_MagicTargets), 0x11C);
    }
    if (effect->frame == 55) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 60) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnKiss(void) {
    CURRENT_EFFECT->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicSourcePos);
    g_MagicSourcePos.vy -= 800;
    BattleEffectRegister(MagicUpdateKiss);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicSpawnKiss);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
