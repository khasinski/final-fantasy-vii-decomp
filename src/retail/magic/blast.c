//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicBlastEffect;

extern MagicBlastEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicBlastRotation;
extern ModelRenderDesc g_MagicBlast;

// A dome that grows and fades to black in fifteen frames.
void MagicDrawBlast(void) {
    MagicBlastEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX world;
    MATRIX view;
    VECTOR scale;

    RotMatrix(&g_MagicBlastRotation, &world);
    scale.vx = scale.vy = scale.vz = effect->frame * 1500;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
#ifndef BLAST_KEEP_FAR_COLOR
    SetFarColor(0, 0, 0);
#endif
    g_MagicBlast.color = effect->frame * 256;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
