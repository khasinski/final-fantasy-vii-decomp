//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angles[2];
    s16 scale;
    s16 pad12;
    s16 length;
    s16 speed;
    s16 burst; // or a duration
    s16 step;
    s16 pad1C[2];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];

#define ICE_MODEL ((ModelRenderDesc*)0x1F800000)

extern s32 g_MagicIce[];
extern s32 g_MagicTargets;

// Falls apart from the bottom up.
void MagicDrawFallingIce(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;
    s16 level;
    s32 i;

    SetFarColor(0, 0, 0);
    if (effect->frame < 11) {
        angles.vx = 0;
        angles.vy = 0;
        angles.vz = 0;
        RotMatrix(&angles, &matrix);
        matrix.t[0] = effect->pos.vx;
        matrix.t[1] = effect->pos.vy;
        matrix.t[2] = effect->pos.vz;
        scale.vx = scale.vy = scale.vz = effect->scale;
        ScaleMatrix(&matrix, &scale);
        CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        if (effect->frame < 8) {
            level = 0x1000 - effect->frame * 512;
            if (level < 0) {
                level = 0;
            }
        } else {
            level = 0;
        }
        ICE_MODEL->color = level;
        ICE_MODEL->model = g_MagicIce;
        ICE_MODEL->flags = MODEL_SEMI_TRANS | 0x80;
        ICE_MODEL->uvOffset = 0;
        ICE_MODEL->tpage = 0x20;
        ICE_MODEL->clut = 0;
        g_MagicPrimBuffer = BattleModelAddPrims(ICE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        ICE_WORK->model = g_MagicIce;
        ICE_WORK->otLen = 12;
        ICE_WORK->age = 3;
        ICE_WORK->ot = g_cDb->ot;
        ICE_WORK->prim = g_MagicPrimBuffer;
        ICE_WORK->view = g_BattleWorldView.m;
        ICE_WORK->scale.vx = ICE_WORK->scale.vy = ICE_WORK->scale.vz = effect->scale;
        ICE_WORK->pos = effect->pos;
        g_MagicPrimBuffer = MagicAddFalling(ICE_WORK, effect->frame - 5);
    }
    if (effect->frame < 23) {
        level = 0x800;
    } else {
        level = 0x800 - (effect->frame - 23) * 204;
        if (level < 0) {
            level = 0;
        }
    }
    if (effect->frame >= 33) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageFade = level;
    if (!g_BattlePaused) {
        if (effect->frame == 15) {
            for (i = 0; i < 10; i++) {
                if ((1 << i) & g_MagicTargets) {
                    BattleQueueTargetImpact(i);
                }
            }
        }
        effect->frame++;
    }
}

// Bursts in all directions.
void MagicDrawBurstingIce(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;
    s16 level;
    s32 i;

    SetFarColor(0, 0, 0);
    if (effect->frame < 2) {
        angles.vx = 0;
        angles.vy = 0;
        angles.vz = 0;
        RotMatrix(&angles, &matrix);
        matrix.t[0] = effect->pos.vx;
        matrix.t[1] = effect->pos.vy;
        matrix.t[2] = effect->pos.vz;
        scale.vx = scale.vy = scale.vz = effect->scale;
        ScaleMatrix(&matrix, &scale);
        CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        if (effect->frame < 2) {
            level = 0x1000 - effect->frame * 2048;
            if (level < 0) {
                level = 0;
            }
        } else {
            level = 0;
        }
        ICE_MODEL->color = level;
        ICE_MODEL->model = g_MagicIce;
        ICE_MODEL->flags = MODEL_SEMI_TRANS | 0x80;
        ICE_MODEL->uvOffset = 0;
        ICE_MODEL->tpage = 0x20;
        ICE_MODEL->clut = 0;
        g_MagicPrimBuffer = BattleModelAddPrims(ICE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        ICE_WORK->model = g_MagicIce;
        ICE_WORK->otLen = 12;
        ICE_WORK->ot = g_cDb->ot;
        ICE_WORK->prim = g_MagicPrimBuffer;
        ICE_WORK->view = g_BattleWorldView.m;
        ICE_WORK->scale.vx = ICE_WORK->scale.vy = ICE_WORK->scale.vz = effect->scale;
        ICE_WORK->pos = effect->pos;
        g_MagicPrimBuffer = MagicAddBurst(ICE_WORK, effect->frame - 2);
    }
    if (effect->frame < 23) {
        level = 0x800;
    } else {
        level = 0x800 - (effect->frame - 23) * 204;
        if (level < 0) {
            level = 0;
        }
    }
    if (effect->frame >= 34) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageFade = level;
    if (!g_BattlePaused) {
        if (effect->frame == 8) {
            for (i = 0; i < 10; i++) {
                if ((1 << i) & g_MagicTargets) {
                    BattleQueueTargetImpact(i);
                }
            }
        }
        effect->frame++;
    }
}
