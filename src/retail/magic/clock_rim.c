//! PSYQ=3.3 CC1=2.6.3

#include "clock.h"

#define RIM_DELAY 3
#define RIM_GROWTH_FRAMES 8

extern s32 g_MagicClockRimModel[];

// Grows a little later than the face. At the end it turns and shrinks with it and moves towards the target.
void MagicDrawClockRim(void) {
    MagicClockEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    SVECTOR heading;
    SVECTOR offset;
    MATRIX m;
    MATRIX facing;
    VECTOR scale;

    if (effect->frame < RIM_DELAY) {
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
    SCRATCH_MODEL->model = g_MagicClockRimModel;
    SCRATCH_MODEL->flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 128;
    SCRATCH_MODEL->tpage = BLEND_ADD;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= CLOCK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < RIM_DELAY + RIM_GROWTH_FRAMES) {
            effect->scale += effect->growth;
        }
        if (effect->frame >= CLOCK_STRIKE_FRAME) {
            effect->angle += 128;
            effect->scale -= effect->shrink;
            effect->distance -= effect->approach;
        }
        effect->frame++;
    }
}
