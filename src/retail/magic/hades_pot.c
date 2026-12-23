//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[4];
    s16 tilt;
    s16 pad0E[2];
    s16 phase;
    s16 sideA;
    s16 sideB;
    s16 variant;
    s16 angle;
    s16 index;
    s16 pad1E;
} HadesPotEffect;

extern HadesPotEffect g_BattleEffectSlots[];
extern s32 g_MagicPotModel[];
extern s32 g_MagicBrewModel[];

void MagicUpdateIngredient(void);

// The cauldron that swings over the scene while the ingredients go in.
void MagicDrawHadesPot(void) {
    SVECTOR rot;
    SVECTOR pivot;
    MATRIX mat;
    MATRIX swing;
    VECTOR scale;
    HadesPotEffect* slot;
    ModelRenderDesc* desc;

    slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    rot.vx = 0;
    rot.vy = 612;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    pivot.vx = 0;
    pivot.vy = 2100;
    pivot.vz = 0;
    rot.vx = slot->tilt;
    rot.vy = 300;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &swing);
    MulMatrix2(&swing, &mat);
    ApplyMatrix(&swing, &pivot, (VECTOR*)mat.t);
    mat.t[1] -= 6600;
    scale.vx = scale.vy = scale.vz = 5718;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_MagicWorldMat, &mat, &g_MagicPotMat);
    SetRotMatrix(&g_MagicPotMat);
    SetTransMatrix(&g_MagicPotMat);

    desc = (ModelRenderDesc*)HADES_SCRATCHPAD;
    desc->model = g_MagicPotModel;
    desc->flags = MODEL_DEPTH_CUE;
    desc->uvOffset = 0;
    desc->color = 0;
    desc->tpage = 0x20;
    desc->clut = 0;
    if (slot->frame < 12) {
        desc->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        desc->color = 0x1000 - slot->frame * 341;
    }
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(desc, g_cDb->ot, 12, g_BattlePrim);
    desc->model = g_MagicBrewModel;
    desc->flags = MODEL_DEPTH_CUE | MODEL_NO_CULL;
    g_BattlePrim = BattleModelAddPrims(desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_MagicFinished < 0) {
        slot->state = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        slot->tilt = (rcos(slot->phase) * 200) >> 12;
        slot->phase += 64;
        slot->frame++;
    }
}

void MagicSpawnHadesPot(void) {
    HadesPotEffect* slot;
    HadesPotEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 2) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHadesPot)];
            child->tilt = 200;
            child->phase = 64;
            for (i = 0; i < 4; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateIngredient)];
                child->sideA = rand() % 2;
                child->sideB = child->sideA ^ 1;
                child->variant = rand() % 8;
                child->angle = (rand() % 4) << 10;
                child->index = i;
            }
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
