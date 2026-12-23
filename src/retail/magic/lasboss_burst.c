//! PSYQ=3.3 CC1=2.6.3
#include "lasboss.h"

extern SpriteRenderDesc g_MagicBurst;
extern s32 g_MagicBurstFrameCount; // of its animation
extern ModelRenderDesc g_MagicCharge;
extern SVECTOR g_MagicSparkVelocity;

void MagicDrawBurst(void) {
    MATRIX turn;
    MATRIX matrix;
    SVECTOR unused; // the original reserves this space
    s32 flag;
    MagicRiseEffect* effect = CURRENT_EFFECT;
    s16 i;

    for (i = 0; i < 3; i++) {
        matrix.m[2][i] = 0;
        matrix.m[1][i] = 0;
        matrix.m[0][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)matrix.t, &flag);
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 0x3000;
    RotMatrixYXZ(&effect->velocity, &turn);
    MulMatrix(&matrix, &turn);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicBurst.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicBurstFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Grows while it draws in sparks and gives off bursts, then shrinks.
void MagicDrawCharge(void) {
    SVECTOR rotation;
    SVECTOR pos;
    MATRIX matrix;
    s32 flag;
    MagicRiseEffect* effect = CURRENT_EFFECT;
    MagicRiseEffect* child;
    s16 angle;
    s16 radius;
    s16 i;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, -400);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCharge, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 60) {
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
                child->pos.vx = effect->pos.vx;
                child->pos.vy = effect->pos.vy;
                child->pos.vz = effect->pos.vz;
                rotation.vx = rand() % 1600 - 800;
                rotation.vy = rand() % 1600 - 800;
                rotation.vz = 0;
                RotMatrixZYX(&rotation, &matrix);
                matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
                SetRotMatrix(&matrix);
                SetTransMatrix(&matrix);
                RotTransSV(&g_MagicSparkVelocity, &child->velocity, &flag);
                child->pos.vx += -child->velocity.vx * 10;
                child->pos.vy += -child->velocity.vy * 10;
                child->pos.vz += -child->velocity.vz * 10;
            }
            if (rand() % 4 == 0) {
                angle = rand() % 4096;
                radius = effect->scale / 5 + 200;
                pos.vx = effect->pos.vx + ((rcos(angle) * radius) >> 12);
                pos.vy = effect->pos.vy + ((rsin(angle) * radius) >> 12);
                pos.vz = effect->pos.vz;
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
                child->pos.vx = pos.vx;
                child->pos.vy = pos.vy;
                child->pos.vz = pos.vz;
                child->velocity.vx = 0;
                child->velocity.vy = 0;
                child->velocity.vz = rand() % 800 + 0x670;
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
                child->pos.vx = pos.vx;
                child->pos.vy = pos.vy;
                child->pos.vz = pos.vz;
            }
        }
        if (effect->frame < 70) {
            effect->scale += 80;
        } else {
            effect->scale -= 40;
        }
        if (++effect->frame == 110) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
