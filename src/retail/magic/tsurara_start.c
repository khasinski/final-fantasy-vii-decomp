//! PSYQ=3.3 CC1=2.6.3
#include "tsurara.h"

#define TSURARA_FRAMES 45

extern MATRIX g_MagicBurstMatrix;
extern ModelRenderDesc g_MagicBurst;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);
void MagicDrawChip(void);
void MagicDrawIcicle(void);

void MagicDrawBurst(void) {
    MagicTsuraraEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;

    g_MagicBurstMatrix.m[0][0] = g_MagicBurstMatrix.m[1][1] = g_MagicBurstMatrix.m[2][2] = effect->frame * 2000;
    g_MagicBurstMatrix.t[0] = effect->pos.vx;
    g_MagicBurstMatrix.t[1] = effect->pos.vy;
    g_MagicBurstMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicBurstMatrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicBurst.color = effect->frame * 273;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateTsurara(void) {
    MagicTsuraraEffect* effect = CURRENT_EFFECT;
    MagicTsuraraEffect* child;
    MATRIX unused[2];
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        angle = rand() % 4096;
        for (i = 0; i < 5; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIcicle)];
            child->pos.vx = effect->velocity.vx + ((rcos(angle) * 500) >> 12);
            child->pos.vz = effect->velocity.vz + ((rsin(angle) * 500) >> 12);
            child->pos.vy = -3000 - rand() % 2000;
            child->velocity.vy = 100;
            child->yaw = angle;
            child->pitch = 0;
            child->picture = rand() % 3;
            angle += rand() % 200 + 720;
        }
    }
    if (effect->frame == 10) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vz = effect->velocity.vz;
        child->pos.vy = 0;
    }
    if (effect->frame >= 10 && effect->frame < 14) {
        for (i = 0; i < 2; i++) {
            angle = rand() % 4096;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrift)];
            child->velocity.vx = (rcos(angle) * 100) >> 12;
            child->velocity.vz = (rsin(angle) * 100) >> 12;
            child->velocity.vy = -rand() % 100;
            child->pos.vx = effect->velocity.vx + child->velocity.vx * 4;
            child->pos.vz = effect->velocity.vz + child->velocity.vz * 4;
            child->pos.vy = 0;
        }
        for (i = 0; i < 2; i++) {
            angle = rand() % 4096;
            child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawChip)];
            child->velocity.vx = (rcos(angle) * 100) >> 12;
            child->velocity.vz = (rsin(angle) * 100) >> 12;
            child->velocity.vy = -300 - rand() % 200;
            child->pos.vx = effect->velocity.vx + child->velocity.vx * 4;
            child->pos.vz = effect->velocity.vz + child->velocity.vz * 4;
            child->pos.vy = 0;
            child->picture = i;
        }
    }
    if (effect->frame == 30) {
        BattleQueueTargetImpact(effect->target);
    }
    if (++effect->frame == TSURARA_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicSpawnTsurara(s32 target, s32 caster) {
    MagicTsuraraEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTsurara)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicSelectPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnTsurara);
    BattlePlaySoundAtActor(0x16E, caster, 0x40);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.b = 0x40;
    BattleFixedPointRampUpdateInit(0x1000, 10);
}
