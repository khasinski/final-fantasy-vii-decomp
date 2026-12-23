//! PSYQ=3.3 CC1=2.7.2
#include "wep4.h"
#include <psxsdk/inline_c.h>

#define ERUPTION_MODEL ((ModelRenderDesc*)0x1F800000)
#define FLAG_HIDDEN 1
#define FLAG_LIFTED 0x10
#define ROCK_KINDS 3

// The ground sprays dust and light, breaks open and throws rocks and the targets up.
extern SVECTOR g_MagicSavedTrans[TARGET_COUNT];
extern SVECTOR g_MagicSavedRot[TARGET_COUNT];
extern u8 g_MagicSavedFlags[TARGET_COUNT];
extern s32* g_MagicRockModels[ROCK_KINDS];
extern s32 g_MagicRingModel[];

// The highest and lowest bones of a model.
void MagicGetModelExtent(s16 id, s16* top, s16* bottom) {
    SVECTOR pos;
    s32 highest = 0x7FFF;
    s32 lowest = -0x8000;
    s32 i;

    for (i = 0; i < g_BattleModels[id].numBones; i++) {
        BattleGetPartPosition(id, i, &pos);
        if (pos.vy < highest) {
            highest = pos.vy;
        }
        if (pos.vy > lowest) {
            lowest = pos.vy;
        }
    }
    *top = highest;
    *bottom = lowest;
}

// Throws a target up, turning about its centre, until it lands on its back.
void MagicThrowTarget(void) {
    MagicEruptionEffect* effect;
    SVECTOR offset;
    SVECTOR rotated;
    SVECTOR pos;
    MATRIX matrix;
    s32 id;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    id = effect->index;
    if (effect->frame == 0) {
        g_MagicSavedTrans[id] = g_BattleModels[id].rootTrans;
        g_MagicSavedRot[id] = g_BattleModels[id].rootRot;
        g_MagicSavedFlags[id] = g_BattleModels[id].specialFlags;
        g_BattleModels[id].specialFlags |= FLAG_LIFTED | FLAG_HIDDEN;
        MagicGetModelExtent(id, &effect->velocity.vx, &offset.vx);
        BattleGetPartPosition(id, g_BattleModels[id].boneIndices[0], &effect->pos);
        effect->size = rand() % 180 + 168;
        effect->speed = rand() % 208 + 150;
        effect->kind = -(rand() % 200 + 550);
        effect->change = rand() % 14 + 34;
        effect->velocity.pad = g_MagicSavedTrans[id].vy;
        effect->frame++;
        return;
    }
    effect->velocity.pad += effect->kind;
    effect->kind += effect->change;
    effect->change += effect->change >> 4;
    g_BattleModels[id].rootRot.vx += effect->size;
    g_BattleModels[id].rootRot.vz += effect->speed;
    RotMatrixYXZ(&((BattleModelSub*)&g_BattleModels[id].stageMatrix)->rot, &matrix);
    offset.vx = effect->pos.vx - g_MagicSavedTrans[id].vx;
    offset.vy = effect->pos.vy - g_MagicSavedTrans[id].vy;
    offset.vz = effect->pos.vz - g_MagicSavedTrans[id].vz;
    ApplyMatrixSV(&matrix, &offset, &rotated);
    pos.vx = g_MagicSavedTrans[id].vx + offset.vx - rotated.vx;
    pos.vy = effect->velocity.pad + (g_MagicSavedTrans[id].vy + offset.vy - rotated.vy) - effect->pos.vy;
    pos.vz = g_MagicSavedTrans[id].vz + offset.vz - rotated.vz;
    if (effect->velocity.pad < g_MagicSavedTrans[id].vy) {
        if (effect->size != 0) {
            g_BattleModels[id].rootTrans = pos;
        }
    } else if (effect->size != 0 && effect->speed != 0) {
        g_BattleModels[id].rootTrans = g_MagicSavedTrans[id];
        g_BattleModels[id].rootTrans.vy = effect->pos.vy;
        g_BattleModels[id].rootRot.vx = 0x800;
        g_BattleModels[id].rootRot.vy = (effect->size + effect->speed) << 2;
        g_BattleModels[id].rootRot.vz = 0;
        effect->size = effect->speed = 0;
        BattleQueueTargetImpact(id);
    }
    if (effect->frame >= 30) {
        g_BattleModels[id].rootTrans = g_MagicSavedTrans[id];
        g_BattleModels[id].rootRot = g_MagicSavedRot[id];
        if (!(g_MagicSavedFlags[id] & FLAG_LIFTED)) {
            g_BattleModels[id].specialFlags &= ~FLAG_LIFTED;
        }
        if (!(g_MagicSavedFlags[id] & FLAG_HIDDEN)) {
            g_BattleModels[id].specialFlags &= ~FLAG_HIDDEN;
        }
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicDrawRock(void) {
    MagicEruptionEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX unused; // the original reserves this space
    VECTOR scale;

    rotation.vx = effect->velocity.vx;
    rotation.vy = 0;
    rotation.vz = effect->velocity.vz;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    ERUPTION_MODEL->model = g_MagicRockModels[effect->kind];
    ERUPTION_MODEL->color = 0x80;
    ERUPTION_MODEL->flags = 0;
    ERUPTION_MODEL->uvOffset = 0;
    ERUPTION_MODEL->tpage = 0x20;
    ERUPTION_MODEL->clut = 0;
    if (effect->frame >= effect->fadeFrame) {
        ERUPTION_MODEL->flags = MODEL_SEMI_TRANS;
        ERUPTION_MODEL->color = 0x80 - (effect->frame - effect->fadeFrame) * 21;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(ERUPTION_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->index) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->velocity.vy;
        effect->velocity.vy += effect->velocity.pad;
        if (effect->velocity.vy >= -49) {
            effect->velocity.vy = -50;
        } else {
            effect->velocity.pad += effect->velocity.pad >> 4;
        }
        effect->velocity.vx += effect->speed;
        effect->velocity.vz += effect->change;
        effect->frame++;
    }
}

void MagicDrawRing(void) {
    MagicEruptionEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    if (effect->index > 0) {
        if (!g_BattlePaused) {
            effect->index--;
        }
        return;
    }
    rotation.vx = 0;
    rotation.vy = effect->velocity.vx;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vz = effect->size;
    scale.vy = effect->kind;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    ERUPTION_MODEL->model = g_MagicRingModel;
    ERUPTION_MODEL->flags = MODEL_SEMI_TRANS;
    ERUPTION_MODEL->color = 0x80;
    ERUPTION_MODEL->uvOffset = 0;
    ERUPTION_MODEL->tpage = 0x20;
    ERUPTION_MODEL->clut = 0;
    if (effect->frame >= 12) {
        ERUPTION_MODEL->color = 0x80 - (effect->frame - 12) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(ERUPTION_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->velocity.vx += effect->velocity.vy;
        effect->kind += effect->change;
        effect->change -= effect->change / 2;
        if (effect->kind < 0) {
            effect->kind = 0;
        }
        effect->frame++;
    }
}

// A pillar of light: a shaded quad from the ground up, and one that fades to black above it.
#define ADD_PILLAR(height, bright, dark)                                                                               \
    pos[0].vx = pos[2].vx = pos[4].vx = effect->pos.vx - (effect->size >> 1);                                          \
    pos[1].vx = pos[3].vx = pos[5].vx = effect->pos.vx + (effect->size >> 1);                                          \
    pos[0].vy = pos[1].vy = effect->pos.vy;                                                                            \
    pos[2].vy = pos[3].vy = 0;                                                                                         \
    pos[4].vy = pos[5].vy = effect->pos.vy - height;                                                                   \
    pos[0].vz = pos[1].vz = pos[2].vz = pos[3].vz = pos[4].vz = pos[5].vz = effect->pos.vz;                            \
    SetRotMatrix(&g_BattleWorldView);                                                                                  \
    SetTransMatrix(&g_BattleWorldView);                                                                                \
    lower = g_MagicPrimBuffer;                                                                                         \
    upper = lower + 1;                                                                                                 \
    gte_ldv3(&pos[0], &pos[1], &pos[2]);                                                                               \
    gte_rtpt();                                                                                                        \
    gte_stsxy3(&lower->x0, &lower->x1, &lower->x2);                                                                    \
    gte_stszotz(&depth);                                                                                               \
    otz = depth >> 2;                                                                                                  \
    if (otz > 0) {                                                                                                     \
        gte_ldv3(&pos[3], &pos[4], &pos[5]);                                                                           \
        gte_rtpt();                                                                                                    \
        gte_stsxy3(&lower->x3, &upper->x0, &upper->x1);                                                                \
        *(u32*)&upper->r3 = *(u32*)&upper->r2 = *(u32*)&lower->r1 = *(u32*)&lower->r0 = bright;                        \
        *(u32*)&lower->r3 = *(u32*)&lower->r2 = dark;                                                                  \
        *(u32*)&upper->r1 = *(u32*)&upper->r0 = 0;                                                                     \
        *(u32*)&upper->x2 = *(u32*)&lower->x0;                                                                         \
        *(u32*)&upper->x3 = *(u32*)&lower->x1;                                                                         \
        setlen(lower, 8);                                                                                              \
        setcode(lower, 0x3A);                                                                                          \
        addPrim(&g_cDb->ot[otz], lower);                                                                               \
        setlen(upper, 8);                                                                                              \
        setcode(upper, 0x3A);                                                                                          \
        addPrim(&g_cDb->ot[otz], upper);                                                                               \
        upper++;                                                                                                       \
    }                                                                                                                  \
    g_MagicPrimBuffer = upper

void MagicDrawGreenPillar(void) {
    MagicEruptionEffect* effect = CURRENT_EFFECT;
    SVECTOR pos[6];
    long depth;
    s32 otz;
    POLY_G4* lower;
    POLY_G4* upper;

    ADD_PILLAR(500, 0x70A060, 0x305020);
    if (effect->frame >= 26) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= effect->kind) {
            effect->size -= effect->change;
            effect->change += effect->change >> 5;
            if (effect->size < 2) {
                effect->size = 2;
            }
            effect->pos.vx += effect->speed;
            effect->speed += effect->speed >> 5;
        }
        effect->frame++;
    }
}

void MagicDrawBluePillar(void) {
    MagicEruptionEffect* effect = CURRENT_EFFECT;
    SVECTOR pos[6];
    long depth;
    s32 otz;
    POLY_G4* lower;
    POLY_G4* upper;

    ADD_PILLAR(500, 0xB07070, 0x603030);
    if (effect->frame >= 26) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= effect->kind) {
            effect->size -= effect->change;
            effect->change += effect->change >> 5;
            if (effect->size < 2) {
                effect->size = 2;
            }
        }
        effect->frame++;
    }
}

void MagicDrawWhitePillar(void) {
    MagicEruptionEffect* effect = CURRENT_EFFECT;
    SVECTOR pos[6];
    long depth;
    s32 otz;
    POLY_G4* lower;
    POLY_G4* upper;

    ADD_PILLAR(400, 0xB0B0B0, 0x707070);
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= effect->kind) {
            effect->size -= effect->change;
            effect->change += effect->change >> 4;
            if (effect->size < 2) {
                effect->size = 2;
            }
        }
        effect->frame++;
    }
}
