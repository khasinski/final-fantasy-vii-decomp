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
extern SpriteAnim g_MagicOrbFrames;
extern SVECTOR g_MagicGroundVertices[GROUND_VERTEX_COUNT];
extern SVECTOR* g_MagicSource; // where the lightning comes from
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
extern MATRIX g_MagicScene;
extern SVECTOR g_BattleCameraPos;

void BattleMatrixOrthonormalize(MATRIX* m);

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
