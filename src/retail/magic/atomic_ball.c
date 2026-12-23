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
} MagicAtomicEffect;

extern MagicAtomicEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicBlast;
extern s32 g_MagicBlastLevel;
extern VECTOR g_MagicBlastScale;
extern u_long g_MagicBlastModel[];
extern u_long g_MagicBlastRingModel[];
extern u_long g_MagicBlastCoreModel[];
extern SpriteRenderDesc g_MagicBlastLight;
extern SpriteRenderDesc g_MagicSpark;
extern SpriteAnim* g_MagicSparkFrames[2];
extern s16 g_MagicSparkOrder[28];
extern VECTOR g_MagicPillarScale;
extern ModelRenderDesc g_MagicPillar;
extern s16 g_MagicBallLevel;
extern s16 g_MagicBallStep;
extern VECTOR g_MagicBallScale;
extern VECTOR g_MagicBallGlowScale;
extern ModelRenderDesc g_MagicBallRing;
extern u_long* g_MagicBallRingModels[5];
extern s16 g_MagicBallRingOrder[];
extern ModelRenderDesc g_MagicBall;
extern u_long g_MagicBallModel[];
extern u_long g_MagicBallCoreModel[];
extern u_long g_MagicBallGlowModel[];
extern s16 g_MagicSkyLevel;
extern VECTOR g_MagicSkyScale;
extern ModelRenderDesc g_MagicSky;
extern MATRIX g_MagicIdentity;

void MagicDrawBlast(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    MagicAtomicEffect* effect = CURRENT_EFFECT;

    g_MagicBlastLevel = effect->frame >= 20 ? 28 - effect->frame : 8;
    rotation.vx = rotation.vz = 0;
    rotation.vy = effect->frame << 6;
    RotMatrixYXZ(&rotation, &matrix);
    g_MagicBlastScale.vx = g_MagicBlastScale.vy = g_MagicBlastScale.vz = effect->frame * 400;
    ScaleMatrix(&matrix, &g_MagicBlastScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBlast.flags = 8;
    g_MagicBlast.color = g_MagicBlastLevel * 16;
    g_MagicBlast.model = g_MagicBlastModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBlast.model = g_MagicBlastRingModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBlast.flags = 0x88;
    g_MagicBlast.color = 0x1000 - g_MagicBlastLevel * 512;
    g_MagicBlast.model = g_MagicBlastCoreModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, (s16)(effect->frame % 2 * 1024 + 0x1000), 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBlastLight, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 28) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSpark(void) {
    MagicAtomicEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1800, 0);
    g_MagicSpark.frameIndex = g_MagicSparkOrder[effect->frame];
    g_MagicSpark.frames = g_MagicSparkFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 28) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawPillar(void) {
    MATRIX view;
    MATRIX matrix;
    SVECTOR rotation;
    MagicAtomicEffect* effect = CURRENT_EFFECT;

    rotation.vx = rotation.vz = 0;
    rotation.vy = effect->frame << 6;
    RotMatrixYXZ(&rotation, &matrix);
    g_MagicPillarScale.vx = g_MagicPillarScale.vz = effect->frame * 250 + 0x800;
    g_MagicPillarScale.vy = 0x4000 - effect->frame * 800;
    ScaleMatrix(&matrix, &g_MagicPillarScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicPillar.color = 128 - effect->frame * 4;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Rises more and more slowly, and starts to pulse when it stops.
void MagicDrawBall(void) {
    SVECTOR rotation;
    MATRIX view;
    MATRIX matrix;
    MagicAtomicEffect* effect = CURRENT_EFFECT;

    rotation.vx = rotation.vy = rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicBallScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBallRing.color = (8 - g_MagicBallLevel) << 4;
    g_MagicBallRing.model = g_MagicBallRingModels[g_MagicBallRingOrder[g_MagicBallStep]];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBallRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    SetFarColor(0, 0, 0);
    g_MagicBall.color = g_MagicBallLevel * 512;
    g_MagicBall.model = g_MagicBallModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBall.model = g_MagicBallCoreModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    rotation.vx = 0;
    rotation.vy = rotation.vz = effect->frame * 64;
    RotMatrixYXZ(&rotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicBallGlowScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBall.model = g_MagicBallGlowModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->velocity.vy < 0) {
            effect->pos.vy += effect->velocity.vy;
            effect->velocity.vy += 10;
        }
        if (effect->velocity.vy == 0) {
            g_MagicBallStep = g_MagicBallStep != 32 ? g_MagicBallStep + 1 : 1;
        }
        if (effect->frame >= 73) {
            g_MagicBallLevel++;
        }
        effect->kind = g_MagicBallLevel;
        if (++effect->frame == 80) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSky(void) {
    MATRIX view;
    MATRIX matrix = g_MagicIdentity;
    MagicAtomicEffect* effect = CURRENT_EFFECT;

    g_MagicSkyScale.vx = g_MagicSkyScale.vy = g_MagicSkyScale.vz = effect->frame < 8 ? effect->frame * 0x600 : 0x3000;
    ScaleMatrix(&matrix, &g_MagicSkyScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicSky.color = g_MagicSkyLevel * 512;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSky, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 93) {
            g_MagicSkyLevel++;
        }
        if (++effect->frame == 100) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
