//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

#define POT_FADE_IN 12 // frames

extern s32 g_MagicPotModel[];
extern s32 g_MagicBrewModel[];

// The cauldron that swings over the scene while the ingredients go in.
void MagicDrawPot(void) {
    SVECTOR rot;
    SVECTOR pivot;
    MATRIX mat;
    MATRIX swing;
    VECTOR scale;
    HadesPotEffect* slot;
    ModelRenderDesc* desc;

    slot = &CURRENT_EFFECT->pot;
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

    desc = SCRATCH_MODEL;
    desc->model = g_MagicPotModel;
    desc->flags = MODEL_DEPTH_CUE;
    desc->uvOffset = 0;
    desc->color = 0;
    desc->tpage = BLEND_ADD;
    desc->clut = 0;
    if (slot->frame < POT_FADE_IN) {
        desc->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        desc->color = 0x1000 - slot->frame * (0x1000 / POT_FADE_IN);
    }
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(desc, g_cDb->ot, 12, g_BattlePrim);
    desc->model = g_MagicBrewModel;
    desc->flags = MODEL_DEPTH_CUE | MODEL_NO_CULL;
    g_BattlePrim = BattleModelAddPrims(desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_MagicFinished < 0) {
        slot->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        slot->tilt = (rcos(slot->phase) * 200) >> 12;
        slot->phase += 64;
        slot->frame++;
    }
}

// The cauldron and the four fires over it.
void MagicSpawnPot(void) {
    HadesPotEffect* slot;
    HadesEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        slot = &CURRENT_EFFECT->pot;
        if (slot->frame == 2) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPot)];
            child->pot.tilt = 200;
            child->pot.phase = 64;
            for (i = 0; i < FIRE_COUNT; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateIngredient)];
                child->fire.sideA = rand() % 2;
                child->fire.sideB = child->fire.sideA ^ 1;
                child->fire.variant = rand() % FIRE_CYCLE;
                child->fire.pulse = (rand() % 4) << 10;
                child->fire.index = i;
            }
            slot->startFrame = EFFECT_DONE;
        }
        slot->frame++;
    }
}
