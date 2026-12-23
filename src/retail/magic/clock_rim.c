//! PSYQ=3.3 CC1=2.6.3

#include "clock.h"

extern s32 g_MagicClockRimModel[];

// Grows a little later than the face and closes in on it at the end.
void MagicDrawClockRim(void) {
    MagicClockEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    SVECTOR heading;
    SVECTOR offset;
    MATRIX m;
    MATRIX facing;
    VECTOR scale;

    if (effect->frame < 3) {
        if (!g_BattlePaused) {
            effect->frame++;
        }
        return;
    }
    rotation.vx = 0;
    rotation.vy = effect->heading;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &m);
    heading.vx = 0;
    heading.vy = effect->heading;
    heading.vz = 0;
    RotMatrix(&heading, &facing);
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = -effect->distance;
    ApplyMatrix(&facing, &offset, (VECTOR*)m.t);
    m.t[0] += effect->pos.vx;
    m.t[1] += effect->pos.vy;
    m.t[2] += effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&g_BattleWorldView.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    CLOCK_DESC->model = g_MagicClockRimModel;
    CLOCK_DESC->flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    CLOCK_DESC->uvOffset = 0;
    CLOCK_DESC->color = 128;
    CLOCK_DESC->tpage = 32;
    CLOCK_DESC->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(CLOCK_DESC, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 35) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 11) {
            effect->scale += effect->growth;
        }
        if (effect->frame >= 25) {
            effect->angle += 128;
            effect->scale -= effect->shrink;
            effect->distance -= effect->approach;
        }
        effect->frame++;
    }
}
