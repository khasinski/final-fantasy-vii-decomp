//! PSYQ=3.3 CC1=2.6.3
#include "alex_beam.h"

#define RUBBLE_FRAMES 8
#define RUBBLE_FADE_FRAMES 6

typedef struct {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX matrix;
} AlexRubbleWork;

typedef struct {
    long p;
    long flag;
} AlexCrackWork;

extern ModelRenderDesc g_MagicRubbleModel;
extern s32* g_MagicRubbleModels[3];
extern AlexRubbleWork* g_MagicRubbleWork;
extern AlexCrackWork* g_MagicCrackWork;

// A piece of the ground that is thrown up, turns and fades.
void MagicUpdateRubble(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < RUBBLE_FRAMES) {
        g_MagicRubbleModel.flags = MODEL_DEPTH_CUE;
        g_MagicRubbleModel.color = 0;
    } else {
        frame -= RUBBLE_FRAMES;
        if (frame < RUBBLE_FADE_FRAMES) {
            g_MagicRubbleModel.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
            g_MagicRubbleModel.color = (frame << 12) / RUBBLE_FADE_FRAMES;
        } else {
            effect->state = EFFECT_DONE;
            return;
        }
    }
    g_MagicRubbleWork->rotation.vx = effect->spin.axis[0] * 16;
    g_MagicRubbleWork->rotation.vy = effect->spin.axis[1] * 16;
    g_MagicRubbleWork->rotation.vz = effect->spin.axis[2] * 16;
    RotMatrix(&g_MagicRubbleWork->rotation, &g_MagicRubbleWork->matrix);
    g_MagicRubbleWork->matrix.t[0] = effect->pos.vx;
    g_MagicRubbleWork->matrix.t[1] = effect->pos.vy;
    g_MagicRubbleWork->matrix.t[2] = effect->pos.vz;
    g_MagicRubbleWork->scale.vx = g_MagicRubbleWork->scale.vy = g_MagicRubbleWork->scale.vz = effect->scale;
    ScaleMatrix(&g_MagicRubbleWork->matrix, &g_MagicRubbleWork->scale);
    CompMatrix(&g_MagicView, &g_MagicRubbleWork->matrix, &g_MagicRubbleWork->matrix);
    SetRotMatrix(&g_MagicRubbleWork->matrix);
    SetTransMatrix(&g_MagicRubbleWork->matrix);
    g_MagicRubbleModel.model = g_MagicRubbleModels[effect->state];
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRubbleModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy += effect->rise - 30;
        effect->rise = (effect->rise * 13) >> 4;
        effect->spin.axis[0] += 4;
        effect->spin.axis[1] += 8;
        effect->spin.axis[2] += 21;
    }
}

// Black triangles on the ground, where the rubble came from.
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
