//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicRiseEffect;

extern MagicRiseEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicSmoke;
extern s32 g_MagicSmokeFrameCount; // of its animation
extern SpriteRenderDesc g_MagicDust;
extern s32 g_MagicDustFrameCount;
extern VECTOR g_MagicBallScale;
extern ModelRenderDesc g_MagicBall;
extern VECTOR g_MagicBeamScale;
extern SVECTOR g_MagicBeamRotation;
extern ModelRenderDesc g_MagicBeam;
extern SVECTOR g_MagicTunnelRotation;
extern ModelRenderDesc g_MagicTunnel;
extern s16 g_MagicTunnelScale;
extern u16 g_MagicShake;
extern SVECTOR g_BattleCameraPos;

// Rises in a spiral around the effect.
void MagicDrawSmoke(void) {
    SVECTOR pos;
    MagicRiseEffect* effect = CURRENT_EFFECT;

    pos.vx = effect->pos.vx + ((rsin(effect->angle) * effect->scale) >> 12);
    pos.vz = effect->pos.vz + ((rcos(effect->angle) * effect->scale) >> 12);
    pos.vy = effect->pos.vy;
    BattleSetBillboardMatrix(&pos, effect->speed, 0);
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy += effect->velocity.vy;
        effect->angle -= 64;
        effect->scale += 40;
        effect->velocity.vy -= 40;
        if (++effect->frame == g_MagicSmokeFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawDust(void) {
    MagicRiseEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicDust.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy -= 50;
        if (++effect->frame == g_MagicDustFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBall(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    MagicRiseEffect* effect = CURRENT_EFFECT;

    rotation.vx = effect->frame << 8;
    rotation.vy = effect->frame << 8;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicBallScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicSpawnDust(void) {
    MagicRiseEffect* effect = CURRENT_EFFECT;
    MagicRiseEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame % 2 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
        child->pos.vx = effect->pos.vx;
        child->pos.vz = effect->pos.vz + rand() % 800 - 400;
        child->pos.vy = -rand() % 400;
        child->velocity.vx = 100;
        child->velocity.vy = -400;
        child->velocity.vz = -400 - rand() % 200;
    }
    if (++effect->frame == 10) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawBeam(void) {
    MATRIX matrix;
    MATRIX view;
    MagicRiseEffect* effect = CURRENT_EFFECT;
    MagicRiseEffect* child;

    RotMatrixYXZ(&g_MagicBeamRotation, &matrix);
    g_MagicBeamScale.vy = effect->frame * 0x640;
    ScaleMatrix(&matrix, &g_MagicBeamScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 15) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnDust)];
            child->pos.vx = 2000;
            child->pos.vz = effect->pos.vz + effect->frame * 800;
            child->pos.vy = 0;
        }
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawTunnel(void) {
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    MagicRiseEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicTunnelRotation, &matrix);
    scale.vy = 0x5000;
    scale.vx = scale.vz = g_MagicTunnelScale;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicTunnel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vz += 698;
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Shakes the camera, more and more.
void MagicUpdateShake(void) {
    MagicRiseEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < 70) {
        g_MagicShake++;
    }
    g_BattleCameraTarget.vy += -(s16)g_MagicShake / 2 + effect->frame % 2 * (s16)g_MagicShake;
    g_BattleCameraPos.vy += -(s16)g_MagicShake / 2 + effect->frame % 2 * (s16)g_MagicShake;
    if (++effect->frame == 70) {
        effect->startFrame = EFFECT_DONE;
    }
}
