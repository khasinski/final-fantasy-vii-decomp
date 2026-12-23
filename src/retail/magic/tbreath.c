//! PSYQ=3.3 CC1=2.6.3
#include "tbreath.h"

extern SpriteRenderDesc g_MagicBolt;
extern SpriteAnim* g_MagicBoltAnims[2];
extern s16 g_MagicFlashLevel;
extern ModelRenderDesc g_MagicPillar;
extern s32 g_MagicPillarOuter[];
extern s32 g_MagicPillarInner[];
extern SpriteRenderDesc g_MagicPillarGlow;
extern s32 g_MagicPillarLevel;
extern VECTOR g_MagicPillarScale;
extern SpriteRenderDesc g_MagicSpark;
extern SpriteAnim* g_MagicSparkAnims[2];
extern s16 g_MagicSparkPictures[PILLAR_FRAMES];
extern ModelRenderDesc g_MagicBall;
extern s32 g_MagicBallShade[];
extern s32* g_MagicBallModels[8];
extern SpriteRenderDesc g_MagicBallGlow;
extern s16 g_MagicBoltDirections[12];
extern s16 g_MagicBallLevel;
extern VECTOR g_MagicBallScale;

// A sprite standing at its point with a rotation of its own.
void MagicDrawBolt(void) {
    MATRIX rotation;
    MATRIX transform;
    SVECTOR angles; // unused: the angles come from the effect
    s32 flag;
    s16 i;
    MagicBreathEffect* effect = CURRENT_DETACHED;

    for (i = 0; i < 3; i++) {
        transform.m[0][i] = transform.m[1][i] = transform.m[2][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)transform.t, &flag);
    transform.m[0][0] = transform.m[1][1] = transform.m[2][2] = 0x3000;
    RotMatrixYXZ(&effect->angles, &rotation);
    MulMatrix(&transform, &rotation);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    g_MagicBolt.frameIndex = effect->frame;
    g_MagicBolt.frames = g_MagicBoltAnims[effect->type];
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicBolt, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == g_MagicBoltAnims[effect->type]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawFlash(void) {
    MagicBreathEffect* effect = CURRENT_EFFECT;

    g_BattlePrim = BattleAddScreenFlash(0, 0, g_MagicFlashLevel);
    if (!g_BattlePaused) {
        if (effect->frame < 16) {
            g_MagicFlashLevel += 15;
        }
        if (effect->frame > 16) {
            g_MagicFlashLevel -= 15;
        }
        effect->frame++;
        if (effect->frame == FLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawPillar(void) {
    MATRIX world;
    MATRIX view;
    SVECTOR angles;
    MagicBreathEffect* effect = CURRENT_EFFECT;

    g_MagicPillarLevel = effect->frame >= 20 ? PILLAR_FRAMES - effect->frame : 8;
    angles.vx = angles.vz = 0;
    angles.vy = effect->frame << 6;
    RotMatrixYXZ(&angles, &world);
    g_MagicPillarScale.vx = g_MagicPillarScale.vy = g_MagicPillarScale.vz = effect->frame * 600;
    ScaleMatrix(&world, &g_MagicPillarScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicPillar.color = g_MagicPillarLevel * 0x80 / 8;
    g_MagicPillar.model = g_MagicPillarOuter;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicPillar.model = g_MagicPillarInner;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, (s16)(effect->frame % 2 * 0x400 + 0x1000), 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPillarGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == PILLAR_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSpark(void) {
    MagicBreathEffect* effect = CURRENT_DETACHED;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicSpark.frameIndex = g_MagicSparkPictures[effect->frame];
    g_MagicSpark.frames = g_MagicSparkAnims[effect->type];
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == PILLAR_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The ball grows, throws bolts around itself and shakes the camera.
void MagicDrawBall(void) {
    MATRIX world;
    MATRIX view;
    SVECTOR angles;
    MagicBreathEffect* bolt;
    MagicBreathEffect* effect = CURRENT_EFFECT;

    angles.vy = angles.vx = angles.vz = 0;
    RotMatrix(&angles, &world);
    g_MagicBallScale.vx = g_MagicBallScale.vy = g_MagicBallScale.vz = effect->frame << 10;
    ScaleMatrix(&world, &g_MagicBallScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBall.model = g_MagicBallShade;
    g_MagicBall.flags = MODEL_DEPTH_CUE | MODEL_NO_CULL | MODEL_SEMI_TRANS;
    g_MagicBall.color = 0x1000 - g_MagicBallLevel * 0x1000 / 32;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBall.model = g_MagicBallModels[effect->frame % 8];
    g_MagicBall.flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    g_MagicBall.color = g_MagicBallLevel * 0x100 / 32;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicBallGlow.color.r = g_MagicBallGlow.color.g = g_MagicBallGlow.color.b = g_MagicBallLevel * 0x100 / 32;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBallGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 12) {
            bolt = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawBolt)];
            bolt->pos.vx = effect->pos.vx;
            bolt->pos.vy = effect->pos.vy;
            bolt->pos.vz = effect->pos.vz;
            bolt->angles.vx = bolt->angles.vy = 0;
            bolt->angles.vz = g_MagicBoltDirections[effect->frame] * 340 + rand() % 200 - 100;
            bolt->type = rand() % 2;
        }
        g_BattleCameraTarget.vy += 32 - effect->frame % 2 * 64;
        if (effect->frame >= 15) {
            g_MagicBallLevel--;
        }
        effect->frame++;
        if (effect->frame == BALL_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
