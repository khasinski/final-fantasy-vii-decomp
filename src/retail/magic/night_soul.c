//! PSYQ=3.3 CC1=2.6.3

#include "night.h"

// A soul that circles up around the pillar and leaves smaller pictures behind.
void MagicDrawSoul(void) {
    MagicNightEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX turn;
    VECTOR scale;
    VECTOR flat;
    VECTOR axis;
    MagicTrail* trail = &g_MagicTrails[effect->duration];
    SVECTOR* points = g_MagicTrailPoints[effect->duration];
    SVECTOR* last;
    SVECTOR* previous;
    ModelRenderDesc* desc;
    s32 size; // or an index
    u8 level;
    s32 n;
    s32 i;

    if (effect->wait < effect->pos.pad) {
        if (!g_BattlePaused) {
            effect->wait++;
        }
        return;
    }
    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = -effect->width;
    ApplyMatrixSV(&matrix, &offset, &offset);
    offset.vx += effect->pos.vx;
    offset.vy += effect->pos.vy;
    offset.vz += effect->pos.vz;
    if (!g_BattlePaused) {
        points[trail->write] = offset;
        MagicTrailPush(trail, &points[trail->write]);
    }
    if (effect->frame == 0) {
        if (!g_BattlePaused) {
            effect->frame++;
            effect->angle += effect->spin;
        }
        return;
    }
    // Integer sums: &points[n] adds the operands the other way round.
    n = trail->last;
    size = trail->previous;
    last = (SVECTOR*)(n * sizeof(SVECTOR) + (s32)points);
    previous = (SVECTOR*)(size * sizeof(SVECTOR) + (s32)points);
    flat.vx = last->vx - previous->vx;
    flat.vy = 0;
    flat.vz = last->vz - previous->vz;
    VectorNormal(&flat, &flat);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &flat, &axis), &matrix, &axis);
    axis.vx = last->vx - previous->vx;
    axis.vy = last->vy - previous->vy;
    axis.vz = last->vz - previous->vz;
    VectorNormal(&axis, &axis);
    MagicRotateAboutAxis(MagicGetRotationAxis(&flat, &axis, &axis), &turn, &axis);
    MulMatrix2(&turn, &matrix);
    matrix.t[0] = last->vx;
    matrix.t[1] = last->vy;
    matrix.t[2] = last->vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    desc = NIGHT_MODEL;
    desc->model = g_MagicSoulModel;
    desc->flags = MODEL_SEMI_TRANS | MODEL_DEPTH_CUE;
    desc->uvOffset = 0;
    desc->color = 0;
    desc->tpage = 0;
    desc->clut = 0;
    if (effect->frame < 4) {
        desc->color = 0x1000 - (effect->frame * 0x200);
        level = effect->frame * 14;
    } else if (effect->frame >= 20) {
        n = effect->frame - 20;
        desc->color = n * 0x200;
        level = 112 - n * 14;
    } else {
        desc->color = 0;
        level = 112;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    size = 0x1C20;
    g_MagicSoul.color.r = g_MagicSoul.color.g = g_MagicSoul.color.b = level;
    n = trail->read;
    for (i = 0; i < trail->count; i++) {
        if (n >= SOUL_TRAIL_LENGTH) {
            n = 0;
        }
        g_MagicSoul.frameIndex = i * 2;
        BattleSetBillboardMatrix(trail->points[n], (s16)size, -(size >> 4));
        n++;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSoul, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (effect->frame >= 28) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        effect->spin += effect->spin >> 6;
        effect->pos.vy += effect->growth;
        if (effect->frame < 12) {
            effect->growth += effect->growth >> 4;
        } else {
            effect->growth += effect->growth / 12;
        }
        effect->frame++;
    }
}
