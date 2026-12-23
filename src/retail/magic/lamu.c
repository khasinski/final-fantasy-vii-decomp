//! PSYQ=3.3 CC1=2.6.3
#include "lamu.h"

#define ORIGIN ((SVECTOR*)0x1F800000)
#define PLACED ((VECTOR*)0x1F800008)
#define MATRIX_WORK ((MATRIX*)0x1F800000)

#define GROUND_VERTEX_COUNT 136
#define GROUND_STEP_COUNT 8 // rests and moves in turn
#define DISC_SEGMENTS 16
#define DISC_RADIUS 1600

extern SpriteAnim g_MagicSparkFrames;
extern SVECTOR g_MagicGroundVertices[GROUND_VERTEX_COUNT];
extern MagicLamuEffect* g_MagicShake;
extern BattleSpriteDesc g_MagicGlint;
extern SpriteRenderDesc g_MagicArc;
extern VECTOR g_MagicArcScale;
extern ModelRenderDesc g_MagicStone;
extern SpriteRenderDesc g_MagicSpark;
extern ModelRenderDesc g_MagicGround;
extern MATRIX g_MagicGroundMatrix;
extern SVECTOR* g_MagicGroundShapes[GROUND_STEP_COUNT / 2];
extern s16 g_MagicGroundTimes[GROUND_STEP_COUNT];
extern SpriteRenderDesc g_MagicOrb;
extern SVECTOR g_MagicGroundSteps[GROUND_VERTEX_COUNT];
extern SVECTOR g_BattleCameraPos;

#define ORIGIN ((SVECTOR*)0x1F800000)
#define PLACED ((VECTOR*)0x1F800008)
#define MATRIX_WORK ((MATRIX*)0x1F800000)

#define GROUND_VERTEX_COUNT 136
#define GROUND_STEP_COUNT 8 // rests and moves in turn

typedef struct {
    s16 pad0[2];
    SVECTOR pos;
    s16 pad0C[2];
    s16 angle;
} MagicModelEvent;

extern u_long g_MagicTexture[];
extern SpriteAnim g_MagicCoronaA;
extern SpriteAnim g_MagicCoronaB;
extern SpriteAnim g_MagicFlashFrames;
extern SVECTOR g_MagicSceneRotation;
extern SVECTOR g_MagicStaff;
extern s16 g_MagicCameraScript1[];
extern s16 g_MagicCameraScript2[];
extern SpriteRenderDesc g_MagicCorona;
extern BattleSpriteDesc g_MagicHalo;
extern MATRIX g_MagicHaloMatrix;
extern SpriteRenderDesc g_MagicHit;
extern SpriteRenderDesc g_MagicFlash;
extern MATRIX g_MagicFlashMatrix;
extern SVECTOR g_MagicStaffTip;
extern MagicLamuEffect* g_MagicTargetShake;
extern s32 g_MagicTargets;
extern SVECTOR g_MagicTargetPos[10];
extern u8 g_BattleStageHideFlags;

void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out);

void MagicShakeCamera(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (effect->frame & 1) {
        g_BattleCameraPos.vx += effect->startFrame;
        g_BattleCameraTarget.vx += effect->startFrame;
    } else {
        g_BattleCameraPos.vx -= effect->startFrame;
        g_BattleCameraTarget.vx -= effect->startFrame;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicSetShake(s32 distance) {
    if (distance) {
        if (g_MagicShake == NULL) {
            g_MagicShake = &g_BattleEffectSlots[BattleEffectRegister(MagicShakeCamera)];
        }
        g_MagicShake->startFrame = distance;
    } else if (g_MagicShake != NULL) {
        g_MagicShake->startFrame = EFFECT_DONE;
    }
}

void MagicDrawGlint(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    effect->pos.vy = g_MagicSource->vy;
    g_MagicGlint.u = effect->frame * 32;
    BattleSetBillboardMatrix(&effect->pos, 0x4000, -128);
    g_BattlePrim = BattleEffectSpriteAdd(&g_MagicGlint, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame >= 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawArc(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    RotMatrixYXZ(&effect->velocity, MATRIX_WORK);
    MATRIX_WORK->t[0] = g_MagicSource->vx;
    MATRIX_WORK->t[1] = g_MagicSource->vy;
    MATRIX_WORK->t[2] = g_MagicSource->vz;
    CompMatrix(&g_MagicScene, MATRIX_WORK, MATRIX_WORK);
    CompMatrix(&g_BattleWorldView, MATRIX_WORK, MATRIX_WORK);
    BattleMatrixOrthonormalize(MATRIX_WORK);
    ScaleMatrix(MATRIX_WORK, &g_MagicArcScale);
    SetRotMatrix(MATRIX_WORK);
    SetTransMatrix(MATRIX_WORK);
    g_MagicArc.frameIndex = 3 - (effect->frame & 3);
    g_BattlePrim = MagicAddArc(&g_MagicArc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (--effect->frame == 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Arcs in every direction, and a glint near by every fourth frame.
void MagicSpawnArcs(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicLamuEffect* child;
    SVECTOR* pos = ORIGIN;
    VECTOR* placed = PLACED;
    s32 flag;

    if (g_BattlePaused) {
        return;
    }
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawArc)];
    child->pos.vx = child->pos.vy = child->pos.vz = 0;
    child->velocity.vx = (rand() & 0x3FF) - 0x200;
    child->velocity.vy = 0;
    child->velocity.vz = (rand() & 0x3FF) - 0x200;
    child->frame = 3;
    if ((effect->frame & 3) == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlint)];
        pos->vx = g_MagicSource->vx + rand() % 100 - 50;
        pos->vy = g_MagicSource->vy;
        pos->vz = g_MagicSource->vz + rand() % 100 - 50;
        SetRotMatrix(&g_MagicScene);
        SetTransMatrix(&g_MagicScene);
        RotTrans(pos, placed, &flag);
        child->pos.vx = placed->vx;
        child->pos.vy = placed->vy;
        child->pos.vz = placed->vz;
    }
    if (++effect->frame >= 157) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawStone(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* matrix = MATRIX_WORK;
    SVECTOR* rotation = (SVECTOR*)0x1F800020;
    VECTOR* scale = (VECTOR*)0x1F800028;
    s32 frame = effect->frame;

    if (frame < 8) {
        g_MagicStone.flags = MODEL_DEPTH_CUE;
        g_MagicStone.color = 0;
    } else if ((frame -= 8) < 4) {
        g_MagicStone.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        g_MagicStone.color = frame << 10;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    rotation->vx = effect->rotation.r * 16;
    rotation->vy = effect->rotation.g * 16;
    rotation->vz = effect->rotation.b * 16;
    RotMatrixYXZ(rotation, matrix);
    scale->vx = scale->vy = scale->vz = effect->size;
    ScaleMatrix(matrix, scale);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = effect->pos.vy;
    matrix->t[2] = effect->pos.vz;
    CompMatrix(&g_MagicScene, matrix, matrix);
    CompMatrix(&g_BattleWorldView, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_BattlePrim = BattleModelAddPrims(&g_MagicStone, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->rotation.r += effect->spin.r;
        effect->rotation.g += effect->spin.g;
        effect->rotation.b += effect->spin.b;
    }
}

void MagicDrawSpark(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->pos, effect->size, -1000);
    g_MagicSpark.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicSparkFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicGetSteps(SVECTOR* from, SVECTOR* to, SVECTOR* steps, s32 frames) {
    s32 i;

    for (i = 0; i < GROUND_VERTEX_COUNT; from++, to++, i++, steps++) {
        steps->vx = (to->vx - from->vx) / frames;
        steps->vy = (to->vy - from->vy) / frames;
        steps->vz = (to->vz - from->vz) / frames;
    }
}

void MagicAddSteps(SVECTOR* vertices, SVECTOR* steps) {
    s32 i;

    for (i = 0; i < GROUND_VERTEX_COUNT; vertices++, steps++, i++) {
        vertices->vx += steps->vx;
        vertices->vy += steps->vy;
        vertices->vz += steps->vz;
    }
}

// The ground bulges and throws up stones. startFrame counts the steps.
void MagicUpdateGround(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicLamuEffect* child;
    SVECTOR* pos = (SVECTOR*)0x1F800020;
    VECTOR* placed = (VECTOR*)0x1F800028;
    SVECTOR* vertex;
    s32 flag;
    s32 n; // speed of a stone, or the angle of a spark
    s32 i;

    CompMatrix(&g_MagicScene, &g_MagicGroundMatrix, MATRIX_WORK);
    CompMatrix(&g_BattleWorldView, MATRIX_WORK, MATRIX_WORK);
    SetRotMatrix(MATRIX_WORK);
    SetTransMatrix(MATRIX_WORK);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGround, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused) {
        return;
    }
    while (effect->frame == 0) {
        if (effect->startFrame == GROUND_STEP_COUNT) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->frame = g_MagicGroundTimes[effect->startFrame];
        if (effect->frame != 0 && !(effect->startFrame & 1)) {
            MagicGetSteps(g_MagicGroundVertices, g_MagicGroundShapes[effect->startFrame >> 1], g_MagicGroundSteps,
                          g_MagicGroundTimes[effect->startFrame]);
        }
        effect->startFrame++;
    }
    if (effect->startFrame & 1) {
        MagicAddSteps(g_MagicGroundVertices, g_MagicGroundSteps);
    }
    effect->frame--;
    if (effect->startFrame < GROUND_STEP_COUNT) {
        for (i = 0; i < 3; i++) {
            vertex = &g_MagicGroundVertices[rand() % GROUND_VERTEX_COUNT];
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStone)];
            child->pos.vx = vertex->vx;
            child->pos.vy = vertex->vy;
            child->pos.vz = vertex->vz;
            n = rand() % 256;
            child->velocity.vx = (vertex->vx * n) >> 12;
            child->velocity.vy = -(rand() % 100 + 200);
            child->velocity.vz = (vertex->vz * n) >> 12;
            child->spin.r = (rand() & 15) - 8;
            child->spin.g = (rand() & 15) - 8;
            child->spin.b = (rand() & 15) - 8;
            child->size = rand() % 4096 + 4096;
        }
        SetRotMatrix(&g_MagicScene);
        SetTransMatrix(&g_MagicScene);
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            n = rand() & 0xFFF;
            pos->vx = (rsin(n) * 2500) >> 12;
            pos->vy = 0;
            pos->vz = (rcos(n) * 2500) >> 12;
            RotTrans(pos, placed, &flag);
            child->pos.vx = placed->vx;
            child->pos.vy = placed->vy;
            child->pos.vz = placed->vz;
            child->size = rand() % 0x3000 + 0x1000;
        }
    }
}

// A disc that fades from the colour in the middle to nothing.
void MagicAddDisc(s32 color) {
    SVECTOR* pos = ORIGIN;
    s32* middle = (s32*)0x1F800008;
    s32* edge = (s32*)0x1F80000C;
    POLY_G3* poly;
    s32 p;
    s32 flag;
    s32 angle = 0;
    s32 i;

    pos->vx = 0;
    pos->vy = 0;
    pos->vz = 0;
    RotTransPers(pos, middle, &p, &flag);
    pos->vy = DISC_RADIUS;
    RotTransPers(pos, edge, &p, &flag);
    poly = g_BattlePrim;
    for (i = 0; i < DISC_SEGMENTS; i++, poly++) {
        angle += 0x1000 / DISC_SEGMENTS;
        *(s32*)poly = 0x6000000;
        *(s32*)&poly->r0 = color;
        *(s32*)&poly->r1 = *(s32*)&poly->r2 = 0;
        *(s32*)&poly->x0 = *middle;
        *(s32*)&poly->x1 = *edge;
        pos->vx = (rsin(angle) * DISC_RADIUS) >> 12;
        pos->vy = (rcos(angle) * DISC_RADIUS) >> 12;
        RotTransPers(pos, edge, &p, &flag);
        *(s32*)&poly->x2 = *edge;
        AddPrim(&g_cDb->otFront[1], poly);
    }
    g_BattlePrim = poly;
}

void MagicDrawOrb(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;
    s32 size;

    if (frame < 5) {
        size = (frame << 11) / 5;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)size, 0);
    g_MagicOrb.frameIndex = effect->frame % (u8)g_MagicOrbFrames.frameCount;
    g_BattlePrim = MagicAddOrb(&g_MagicOrb, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// The discharge of the staff fills the screen.
void MagicDrawDischarge(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;
    s32 size;
    s32 color;
    s32 redBlue;
    s32 green;

    if (frame < 10) {
        color = 0x3200FFFF;
        size = (frame << 11) / 5;
    } else if ((frame -= 10) < 5) {
        size = 0x2000;
        color = frame * -255 / 5 + 255;
        green = color << 8;
        redBlue = color | 0x32000000;
        color = green | redBlue;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)size, 0);
    MagicAddDisc(color);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawCorona(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* matrix = MATRIX_WORK;
    VECTOR* scale = (VECTOR*)0x1F800020;
    SVECTOR* pos = (SVECTOR*)0x1F800030;
    s32 frame = effect->frame;
    s32 flag;

    if (frame < 2) {
        scale->vx = scale->vy = scale->vz = frame * 0x3800;
        g_MagicCorona.color.r = g_MagicCorona.color.g = g_MagicCorona.color.b = 128;
    } else if ((frame -= 2) < 38) {
        scale->vx = scale->vy = scale->vz = 0x7000;
        g_MagicCorona.color.r = g_MagicCorona.color.g = g_MagicCorona.color.b = 128;
    } else if ((frame -= 38) < 5) {
        scale->vx = scale->vy = scale->vz = 0x7000;
        g_MagicCorona.color.r = g_MagicCorona.color.g = g_MagicCorona.color.b = frame * -128 / 5 + 128;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    RotMatrixYXZ(&effect->velocity, matrix);
    matrix->t[0] = g_MagicSource->vx;
    matrix->t[1] = g_MagicSource->vy;
    matrix->t[2] = g_MagicSource->vz;
    CompMatrix(&g_MagicScene, matrix, matrix);
    CompMatrix(&g_BattleWorldView, matrix, matrix);
    BattleMatrixOrthonormalize(matrix);
    ScaleMatrix(matrix, scale);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    if ((g_MagicCorona.frameIndex = effect->frame & 7) < 4) {
        g_MagicCorona.frames = &g_MagicCoronaA;
    } else {
        g_MagicCorona.frames = &g_MagicCoronaB;
        g_MagicCorona.frameIndex -= 4;
    }
    g_BattlePrim = MagicAddArc(&g_MagicCorona, g_cDb->ot, 12, g_BattlePrim);
    pos->vx = 0;
    pos->vy = -0x7C0;
    pos->vz = 0;
    RotTrans(pos, (VECTOR*)g_MagicHaloMatrix.t, &flag);
    SetRotMatrix(&g_MagicHaloMatrix);
    SetTransMatrix(&g_MagicHaloMatrix);
    g_BattlePrim = BattleEffectSpriteAdd(&g_MagicHalo, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->velocity.vy += 80;
        effect->frame++;
    }
}

void MagicSpawnCoronas(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicLamuEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 8; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCorona)];
        child->pos.vx = child->pos.vy = child->pos.vz = 0;
        child->velocity.vx = rand() % 432 - 0x600;
        child->velocity.vy = i * 512 + rand() % 256;
        child->velocity.vz = 0;
    }
    effect->startFrame = EFFECT_DONE;
}

void MagicDrawHit(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;

    if (frame < 0) {
        g_MagicHit.color.r = g_MagicHit.color.g = g_MagicHit.color.b = 128;
    } else if (frame < 20) {
        g_MagicHit.color.r = g_MagicHit.color.g = g_MagicHit.color.b = frame * -128 / 20 + 128;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&effect->pos, 0x4000, -500);
    g_MagicHit.frameIndex = effect->frame % (u8)g_MagicOrbFrames.frameCount;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicHit, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawFlash(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicFlashMatrix.m[0][0] = g_MagicFlashMatrix.m[1][1] = effect->size;
    g_MagicFlashMatrix.t[0] = effect->pos.vx;
    g_MagicFlashMatrix.t[1] = effect->pos.vy;
    g_MagicFlashMatrix.t[2] = effect->pos.vz;
    SetRotMatrix(&g_MagicFlashMatrix);
    SetTransMatrix(&g_MagicFlashMatrix);
    g_MagicFlash.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlash, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicFlashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Lightning right in front of the camera.
void MagicSpawnFlashes(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicLamuEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
        child->pos.vx = rand() % 2560 - 1280;
        child->pos.vy = rand() % 1920 - 960;
        child->pos.vz = 0x1000;
        child->size = rand() % 3072 + 1024;
    }
    if (++effect->frame >= 45) {
        effect->startFrame = EFFECT_DONE;
    }
}

// Finds the tip of the summon's staff in the scene.
void MagicFollowStaff(void) {
    VECTOR pos;
    MATRIX matrix;
    s32 flag;

    BattleComputeRelativeMatrix(&g_BattleWorldView, &g_BattleModels[SUMMON_ACTOR].boneTransforms[STAFF_PART].m,
                                &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTrans(&g_MagicStaffTip, &pos, &flag);
    pos.vx -= g_MagicScene.t[0];
    pos.vy -= g_MagicScene.t[1];
    pos.vz -= g_MagicScene.t[2];
    TransposeMatrix(&g_MagicScene, &matrix);
    ApplyMatrixLV(&matrix, &pos, &pos);
    g_MagicStaff.vx = pos.vx;
    g_MagicStaff.vy = pos.vy;
    g_MagicStaff.vz = pos.vz;
}

void MagicShakeTargets(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 i;

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((g_MagicTargets >> i) & 1) {
            if (effect->frame & 1) {
                g_BattleModels[i].rootTrans.vx += effect->startFrame;
            } else {
                g_BattleModels[i].rootTrans.vx -= effect->startFrame;
            }
        }
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicSetTargetShake(s32 distance) {
    if (distance) {
        if (g_MagicTargetShake == NULL) {
            g_MagicTargetShake = &g_BattleEffectSlots[BattleEffectRegister(MagicShakeTargets)];
        }
        g_MagicTargetShake->startFrame = distance;
    } else if (g_MagicTargetShake != NULL) {
        g_MagicTargetShake->startFrame = EFFECT_DONE;
        g_MagicTargetShake = NULL;
    }
}

void MagicUpdateAttack(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicLamuEffect* child;
    MagicModelEvent* event;
    SVECTOR* pos;
    VECTOR* placed;
    s32 flag;
    s32 frame;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    pos = ORIGIN;
    placed = PLACED;
    frame = effect->frame;
    if (frame < 4) {
        if (frame == 0) {
            BattleFixedPointRampUpdateInit(0x800, 4);
            g_BattleStageFarColor.r = 0;
            g_BattleStageFarColor.g = 0;
            g_BattleStageFarColor.b = 0;
        }
    } else if ((frame -= 4) < 15) {
        if (frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawArc)];
            child->frame = 15;
            child->pos.vx = child->pos.vy = child->pos.vz = 0;
            child->velocity.vx = child->velocity.vy = child->velocity.vz = 0;
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x13A, 0x13B, 0x13C);
        }
        if ((frame & 3) == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlint)];
            pos->vx = g_MagicSource->vx + rand() % 100 - 50;
            pos->vy = g_MagicSource->vy;
            pos->vz = g_MagicSource->vz + rand() % 100 - 50;
            SetRotMatrix(&g_MagicScene);
            SetTransMatrix(&g_MagicScene);
            RotTrans(pos, placed, &flag);
            child->pos.vx = placed->vx;
            child->pos.vy = placed->vy;
            child->pos.vz = placed->vz;
        }
    } else if ((frame -= 15) < 5) {
    } else if ((frame -= 5) < 10) {
        if (frame == 0) {
            BattleEffectRegister(MagicSpawnArcs);
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x13D, 0x13E, 0x13F);
        }
    } else if ((frame -= 10) < 10) {
        if (frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateGround)];
            child->startFrame = 0;
            MagicSetShake(50);
        }
    } else if ((frame -= 10) < 45) {
        if (frame == 0) {
            MagicSetShake(30);
        }
    } else if ((frame -= 45) < 15) {
        if (frame == 0) {
            MagicSetShake(10);
        }
        if (frame == 14) {
            BattleFixedPointRampInit(1);
        }
    } else if ((frame -= 15) < 50) {
        if (frame == 0) {
            MagicSetShake(0);
            BattleFixedPointRampReconfigure(10);
            event = (MagicModelEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
            event->pos.vx = g_MagicScene.t[0];
            event->pos.vy = g_MagicSource->vy;
            event->pos.vz = g_MagicScene.t[2];
            event->angle = g_MagicSceneRotation.vy ^ 0x800;
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x140, 0x141, 0x142);
        }
        if (frame == 10) {
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x143, 0x144, 0x145);
        }
    } else if ((frame -= 50) < 30) {
        if (frame == 0) {
            g_MagicSource = &g_MagicStaff;
        }
        MagicFollowStaff();
    } else if ((frame -= 30) < 10) {
        MagicFollowStaff();
        if (frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrb)];
            pos->vx = g_MagicStaff.vx;
            pos->vy = g_MagicStaff.vy;
            pos->vz = g_MagicStaff.vz;
            SetRotMatrix(&g_MagicScene);
            SetTransMatrix(&g_MagicScene);
            RotTrans(pos, placed, &flag);
            child->pos.vx = placed->vx;
            child->pos.vy = placed->vy;
            child->pos.vz = placed->vz;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDischarge)];
            child->pos.vx = placed->vx;
            child->pos.vy = placed->vy;
            child->pos.vz = placed->vz;
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x146, 0x147, 0x148);
        }
    } else if ((frame -= 10) < 15) {
        if (frame == 0) {
            BattleEffectRegister(MagicSpawnCoronas);
            BattleEffectRegister(MagicSpawnFlashes);
        }
    } else if ((frame -= 15) < 30) {
        if (frame == 0) {
            BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
            MagicSetTargetShake(50);
        }
    } else if ((frame -= 30) < 20) {
        if (frame == 0) {
            MagicSetTargetShake(0);
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHit)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                    BattleQueueTargetImpact(i);
                    g_BattleModels[i].rootTrans = g_MagicTargetPos[i];
                }
            }
        }
    } else {
        BattleFixedPointRampUpdateInit(0, 4);
        g_BattleStageHideFlags = 0;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR* center = ORIGIN;
    s32 i;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicScene.t[0] = g_MagicScene.t[1] = 0;
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, center);
    if (center->vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicScene.t[2] = center->vz + 5000;
        g_MagicSceneRotation.vy = 0x800;
    } else {
        g_MagicScene.t[2] = center->vz - 5000;
        g_MagicSceneRotation.vy = 0;
    }
    RotMatrixYXZ(&g_MagicSceneRotation, &g_MagicScene);
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((g_MagicTargets >> i) & 1) {
            g_MagicTargetPos[i] = g_BattleModels[i].rootTrans;
        }
    }
    BattleEffectRegister(MagicUpdateAttack);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraScript1, &g_MagicScene, caster);
    } else {
        MagicSpawnCamera(g_MagicCameraScript2, &g_MagicScene, caster);
    }
    g_BattleStageHideFlags |= 8;
}
