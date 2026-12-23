//! PSYQ=3.3 CC1=2.6.3
#include "heist.h"

extern SVECTOR g_BattleCameraPos;
extern s32 g_MagicThiefModel[];
extern s32 g_MagicWingsModel[];

// Circles the target for 20 frames, then flies past the camera.
void MagicDrawThief(void) {
    SVECTOR rotation;
    SVECTOR turn;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX view;
    MATRIX wings;
    VECTOR scale;
    VECTOR direction;
    VECTOR camera;
    VECTOR axis;
    MagicHeistEffect* effect = CURRENT_EFFECT;
    s32 value;
    s32 steps;

    rotation.vx = effect->roll;
    rotation.vy = effect->tilt - 0x400 + effect->start;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    rotation.vz = effect->spin;
    RotMatrix(&rotation, &wings);
    turn.vx = 0;
    turn.vy = effect->angle + effect->start;
    turn.vz = 0;
    RotMatrix(&turn, &view);
    offset.vx = effect->radius;
    offset.vy = 0;
    offset.vz = 0;
    ApplyMatrix(&view, &offset, (VECTOR*)matrix.t);
    value = effect->frame * 3;
    offset.vx += value >= 61 ? 60 : value;
    ApplyMatrix(&view, &offset, (VECTOR*)wings.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy;
    matrix.t[2] += effect->pos.vz;
    wings.t[0] += effect->pos.vx;
    wings.t[1] += effect->pos.vy;
    wings.t[2] += effect->pos.vz;
    if (effect->route == 0 && effect->frame >= 20) {
        direction.vx = effect->pos.vx - matrix.t[0];
        direction.vy = 0;
        direction.vz = effect->pos.vz - matrix.t[2];
        camera.vx = g_BattleCameraTarget.vx - g_BattleCameraPos.vx;
        camera.vy = 0;
        camera.vz = g_BattleCameraTarget.vz - g_BattleCameraPos.vz;
        VectorNormal(&direction, &direction);
        VectorNormal(&camera, &camera);
        value = MagicGetRotationAxis(&camera, &direction, &axis);
        if (value <= 0x80) {
            effect->route = 4;
        }
        if (value >= 0x780 && value <= 0x880) {
            effect->route = 2;
        }
        if (value >= 0x380 && value <= 0x480) {
            if (axis.vy > 0) {
                effect->route = 3;
            } else {
                effect->route = 1;
            }
        }
    }
    if (effect->route != 0) {
        switch (effect->route) {
        case 2:
            steps = 16;
            turn.vx = 0x40;
            turn.vy = -0x50;
            turn.vz = 0;
            break;
        case 3:
            steps = 12;
            turn.vx = 0x20;
            turn.vy = 0x40;
            turn.vz = 0;
            break;
        case 4:
            steps = 10;
            turn.vx = -0x40;
            turn.vy = -0x60;
            turn.vz = 0;
            break;
        case 1:
            steps = 21;
            turn.vx = -0x50;
            turn.vy = 0x60;
            turn.vz = 0;
            break;
        }
        RotMatrix(&turn, &view);
        offset.vx = g_BattleCameraPos.vx - g_BattleCameraTarget.vx;
        offset.vy = g_BattleCameraPos.vy - g_BattleCameraTarget.vy;
        offset.vz = g_BattleCameraPos.vz - g_BattleCameraTarget.vz;
        ApplyMatrixSV(&g_BattleWorldView.m, &offset, &offset);
        ApplyMatrixSV(&view, &offset, &offset);
        TransposeMatrix(&g_BattleWorldView.m, &view);
        ApplyMatrixSV(&view, &offset, &offset);
        offset.vx += g_BattleCameraTarget.vx;
        offset.vy += g_BattleCameraTarget.vy;
        offset.vz += g_BattleCameraTarget.vz;
        value = effect->frame - 20;
        matrix.t[0] += (offset.vx - matrix.t[0]) / steps * value;
        matrix.t[1] += (offset.vy - matrix.t[1]) / steps * value;
        matrix.t[2] += (offset.vz - matrix.t[2]) / steps * value;
        wings.t[0] += (offset.vx - wings.t[0]) / steps * value;
        wings.t[1] += (offset.vy - wings.t[1]) / steps * value;
        wings.t[2] += (offset.vz - wings.t[2]) / steps * value;
    }
    scale.vx = scale.vy = scale.vz = effect->size;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    ScaleMatrix(&view, &scale);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    HEIST_MODEL->model = g_MagicThiefModel;
    HEIST_MODEL->flags = MODEL_DEPTH_CUE;
    HEIST_MODEL->uvOffset = 0;
    HEIST_MODEL->color = 0;
    HEIST_MODEL->tpage = 0;
    HEIST_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(HEIST_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    CompMatrix(&g_BattleWorldView.m, &wings, &view);
    view.t[2] -= effect->frame * 2;
    ScaleMatrix(&view, &scale);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    HEIST_MODEL->model = g_MagicWingsModel;
    g_MagicPrimBuffer = BattleModelAddPrims(HEIST_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 41) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->tilt -= 0x100;
        effect->spin += 0x180;
        if (effect->route != 0) {
            effect->tilt += 0x180;
            effect->roll += 0x40;
        }
        if (effect->route == 0) {
            effect->angle -= 0x100;
        }
        if (effect->frame < 20) {
            effect->size += effect->growth;
        }
        if (effect->frame < 20 || effect->route != 0) {
            effect->frame++;
        }
    }
}
