//! PSYQ=3.3 CC1=2.6.3
#include "alex_beam.h"

#define DEBRIS_FRAMES 8
#define DEBRIS_FADE_FRAMES 6

typedef struct {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX matrix;
} AlexDebrisWork;

typedef struct {
    long p;
    long flag;
} AlexCrackWork;

extern ModelRenderDesc g_MagicDebrisModel;
extern s32* g_MagicDebrisModels[3];
extern AlexDebrisWork* g_MagicDebrisWork;
extern AlexCrackWork* g_MagicCrackWork;

// A piece of the ground that is thrown up, turns and fades.
void MagicUpdateDebris(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < DEBRIS_FRAMES) {
        g_MagicDebrisModel.flags = MODEL_DEPTH_CUE;
        g_MagicDebrisModel.color = 0;
    } else {
        frame -= DEBRIS_FRAMES;
        if (frame < DEBRIS_FADE_FRAMES) {
            g_MagicDebrisModel.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
            g_MagicDebrisModel.color = (frame << 12) / DEBRIS_FADE_FRAMES;
        } else {
            effect->state = EFFECT_DONE;
            return;
        }
    }
    g_MagicDebrisWork->rotation.vx = effect->spin.axis[0] * 16;
    g_MagicDebrisWork->rotation.vy = effect->spin.axis[1] * 16;
    g_MagicDebrisWork->rotation.vz = effect->spin.axis[2] * 16;
    RotMatrix(&g_MagicDebrisWork->rotation, &g_MagicDebrisWork->matrix);
    g_MagicDebrisWork->matrix.t[0] = effect->pos.vx;
    g_MagicDebrisWork->matrix.t[1] = effect->pos.vy;
    g_MagicDebrisWork->matrix.t[2] = effect->pos.vz;
    g_MagicDebrisWork->scale.vx = g_MagicDebrisWork->scale.vy = g_MagicDebrisWork->scale.vz = effect->scale;
    ScaleMatrix(&g_MagicDebrisWork->matrix, &g_MagicDebrisWork->scale);
    CompMatrix(&g_MagicView, &g_MagicDebrisWork->matrix, &g_MagicDebrisWork->matrix);
    SetRotMatrix(&g_MagicDebrisWork->matrix);
    SetTransMatrix(&g_MagicDebrisWork->matrix);
    g_MagicDebrisModel.model = g_MagicDebrisModels[effect->state];
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicDebrisModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy += effect->rise - 30;
        effect->rise = (effect->rise * 13) >> 4;
        effect->spin.axis[0] += 4;
        effect->spin.axis[1] += 8;
        effect->spin.axis[2] += 21;
    }
}

// Black triangles on the ground, where the debris was.
void MagicDrawCracks(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    POLY_F3* poly = g_BattlePrim;
    s32 i;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    for (i = 0; i < CRACK_COUNT; i++) {
        RotTransPers3(&g_MagicCracks[i][0], &g_MagicCracks[i][1], &g_MagicCracks[i][2], (long*)&poly->x0,
                      (long*)&poly->x1, (long*)&poly->x2, &g_MagicCrackWork->p, &g_MagicCrackWork->flag);
        if (!(g_MagicCrackWork->flag & 0x60000)) {
            poly->tag = 0x04000000;
            *(s32*)&poly->r0 = 0x20000000;
            AddPrim(&g_cDb->ot[0xFFF], poly);
            poly++;
        }
    }
    g_BattlePrim = poly;
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 41) {
            effect->state = EFFECT_DONE;
        }
    }
}
