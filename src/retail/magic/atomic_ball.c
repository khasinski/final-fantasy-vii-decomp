//! PSYQ=3.3 CC1=2.6.3
#include "atomic.h"

#define BLAST_FRAMES 28
#define SPARK_FRAMES 28
#define PILLAR_FRAMES 20
#define BALL_FRAMES 80
#define SKY_FRAMES 100
#define FADE_STEPS 8

extern ModelRenderDesc g_MagicBlast;
extern s32 g_MagicBlastLevel;
extern VECTOR g_MagicBlastScale;
extern u_long g_MagicBlastModel[];
extern u_long g_MagicBlastRingModel[];
extern u_long g_MagicBlastCoreModel[];
extern SpriteRenderDesc g_MagicBlastLight;
extern SpriteRenderDesc g_MagicSpark;
extern SpriteAnim* g_MagicSparkFrames[2];
extern s16 g_MagicSparkOrder[SPARK_FRAMES];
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

// A blast on the ground below the ball.
void MagicDrawBlast(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    MagicAtomicEffect* effect = CURRENT_EFFECT;

    g_MagicBlastLevel = effect->frame >= BLAST_FRAMES - FADE_STEPS ? BLAST_FRAMES - effect->frame : FADE_STEPS;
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
    g_MagicBlast.flags = MODEL_SEMI_TRANS;
    g_MagicBlast.color = g_MagicBlastLevel * 16;
    g_MagicBlast.model = g_MagicBlastModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBlast.model = g_MagicBlastRingModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBlast.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    g_MagicBlast.color = 0x1000 - g_MagicBlastLevel * 512;
    g_MagicBlast.model = g_MagicBlastCoreModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, (s16)(effect->frame % 2 * 1024 + 0x1000), 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBlastLight, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == BLAST_FRAMES) {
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
        if (++effect->frame == SPARK_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Light that gets wider and lower where the ball comes from.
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
        if (++effect->frame == PILLAR_FRAMES) {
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
    g_MagicBallRing.color = (FADE_STEPS - g_MagicBallLevel) << 4;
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
        if (effect->frame >= BALL_FRAMES - FADE_STEPS + 1) {
            g_MagicBallLevel++;
        }
        effect->kind = g_MagicBallLevel;
        if (++effect->frame == BALL_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Encloses the whole scene.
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
        if (effect->frame >= SKY_FRAMES - FADE_STEPS + 1) {
            g_MagicSkyLevel++;
        }
        if (++effect->frame == SKY_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
