//! PSYQ=3.3 CC1=2.6.3
#include "bioga1.h"

extern ModelRenderDesc g_MagicLayer;
// The size in bytes, then the vertices.
extern s32* g_MagicLayerModels[4];
extern s32* g_MagicLayerShapes[4];
extern MATRIX g_MagicLayerMatrix;
extern SVECTOR g_MagicDomeVertices[DOME_VERTEX_COUNT];
extern SVECTOR* g_MagicDomeFrames[16];
extern ModelRenderDesc g_MagicDome;
extern MATRIX g_MagicDomeMatrix;
extern SpriteRenderDesc g_MagicBubble;

void BattleSetMatrixPosition(SVECTOR* pos, s16 depth, MATRIX* m);

// Four layers of gas, each swaying out of step with the others.
void MagicDrawLayer(void) {
    MagicPoisonEffect* effect = CURRENT_EFFECT;
    s32* model;
    s32* source;
    SVECTOR* vertex;
    SVECTOR* shape;
    s32 frame;
    s32 count;
    s32 size;
    s32 i;

    g_MagicLayerMatrix.m[0][0] = ((rsin((effect->frame + effect->startFrame * 3) * 273) << 9) >> 12) + 0x1200;
    g_MagicLayerMatrix.m[1][1] = ((rsin((effect->frame + effect->startFrame * 3) * 409) << 9) >> 12) + 0x1200;
    frame = effect->frame;
    if (frame < 5) {
        g_MagicLayerMatrix.m[0][0] = g_MagicLayerMatrix.m[0][0] * effect->frame / 5;
        g_MagicLayerMatrix.m[1][1] = g_MagicLayerMatrix.m[1][1] * effect->frame / 5;
    } else if ((frame -= 5) < 20) {
    } else if ((frame -= 20) < 10) {
        g_MagicLayerMatrix.m[0][0] = g_MagicLayerMatrix.m[0][0] * (10 - frame) / 10;
        g_MagicLayerMatrix.m[1][1] = g_MagicLayerMatrix.m[1][1] * (10 - frame) / 10;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    size = (g_MagicLayerMatrix.m[0][0] * effect->size) >> 12;
    g_MagicLayerMatrix.m[0][0] = size > 0x7FFF ? 0x7FFF : size;
    size = (g_MagicLayerMatrix.m[1][1] * effect->size) >> 12;
    g_MagicLayerMatrix.m[1][1] = size > 0x7FFF ? 0x7FFF : size;
    model = g_MagicLayerModels[effect->startFrame];
    source = g_MagicLayerShapes[effect->startFrame];
    vertex = (SVECTOR*)(model + 1);
    shape = (SVECTOR*)(source + 1);
    count = *model / 8;
    for (i = 0; i < count; i++) {
        vertex[i].vx = shape[i].vx + ((rsin(i * 500 + effect->frame * 300) * 50) >> 12);
        vertex[i].vy = shape[i].vy + ((rcos(0) * 0) >> 12);
    }
    BattleSetMatrixPosition(&effect->pos, 0, &g_MagicLayerMatrix);
    SetRotMatrix(&g_MagicLayerMatrix);
    SetTransMatrix(&g_MagicLayerMatrix);
    g_MagicLayer.model = g_MagicLayerModels[effect->startFrame];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicLayer, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawDome(void) {
    MagicPoisonEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = (MATRIX*)0x1F800000;
    VECTOR* scale = (VECTOR*)0x1F800020;
    s32 frame;
    s32 size;
    s32 level;
    s32 shade;
    s32 i;

    size = ((rsin(effect->frame * 273) << 8) >> 13) + 0xE80;
    frame = effect->frame;
    if (frame < 10) {
        level = (frame << 12) / 10;
    } else if ((frame -= 10) < 20) {
        level = 0x1000;
    } else if ((frame -= 20) < 10) {
        level = -(frame << 12) / 10 + 0x1000;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    frame = (((size * level) >> 12) * effect->size) >> 12;
    if (frame > 0x7FFF) {
        frame = 0x7FFF;
    }
    scale->vx = scale->vy = scale->vz = frame;
    if (!g_BattlePaused) {
        SVECTOR* vertex = g_MagicDomeVertices;
        SVECTOR* source = g_MagicDomeFrames[effect->frame & 15];

        for (i = 0; i < DOME_VERTEX_COUNT; i++) {
            vertex[i] = source[i];
        }
    }
    g_MagicDomeMatrix.t[0] = effect->pos.vx;
    g_MagicDomeMatrix.t[1] = effect->pos.vy;
    g_MagicDomeMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicDomeMatrix, matrix);
    ScaleMatrix(matrix, scale);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicDome, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        // The shade of this frame, there and back; nothing uses it.
        shade = effect->frame * 4 % (SHADE_COUNT * 2);
        if (shade >= SHADE_COUNT) {
            shade = SHADE_COUNT * 2 - shade;
        }
        effect->frame++;
    }
}

void MagicDrawBubble(void) {
    MagicPoisonEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 10) {
        *(s32*)&g_MagicBubble.color = 0x2C808080;
    } else if ((frame -= 10) < 10) {
        g_MagicBubble.color.cd = 0x2E;
        g_MagicBubble.color.r = g_MagicBubble.color.g = g_MagicBubble.color.b = -(frame << 7) / 10 + 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicBubble.frameIndex = effect->frame % 7;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBubble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy -= effect->speed;
    }
}

void MagicSpawnBubbles(void) {
    MagicPoisonEffect* effect = CURRENT_EFFECT;
    MagicPoisonEffect* bubble;
    s32 size;

    if (g_BattlePaused) {
        return;
    }
    bubble = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBubble)];
    bubble->pos.vx = effect->pos.vx + (((rand() % 2000 - 1000) * effect->size) >> 12);
    bubble->pos.vy = 0;
    bubble->pos.vz = effect->pos.vz + (((rand() % 2000 - 1000) * effect->size) >> 12);
    size = ((rand() % 2560 + 0x1000) * effect->size) >> 12;
    if (size > 0x7FFF) {
        size = 0x7FFF;
    }
    bubble->size = size;
    bubble->speed = rand() % 140 + 10;
    if (++effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicUpdatePoison(void) {
    MagicPoisonEffect* effect = CURRENT_EFFECT;
    MagicPoisonEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDome)];
        child->pos = effect->pos;
        child->size = effect->size;
    }
    if (effect->frame >= 0 && effect->frame < 8 && effect->frame % 2 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawLayer)];
        child->startFrame = effect->frame / 2;
        child->pos.vx = effect->pos.vx + rand() % 2048 - 0x400;
        child->pos.vy = effect->pos.vy + rand() % 2048 - 0x400;
        child->pos.vz = effect->pos.vz + rand() % 2048 - 0x400;
        child->size = effect->size;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnBubbles)];
        child->pos = effect->pos;
        child->size = effect->size;
    }
    if (effect->frame == 30) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnPoison(s32 target, s32 caster) {
    MagicPoisonEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePoison)];

    effect->target = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->size = BattleGetTargetRadius(target);
}
