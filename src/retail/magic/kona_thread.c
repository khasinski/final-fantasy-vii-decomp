//! PSYQ=3.3 CC1=2.6.3
#include "kona.h"

// Leaves an orb every other frame. Each drifts to the side its place in the thread gives it.
void MagicUpdateThread(void) {
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    s32 flag;
    MagicPowderEffect* effect = CURRENT_EFFECT;
    MagicOrb* orb;
    s16 radius;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame % 2 == 0) {
        radius = ((rsin(effect->frame << 6) * 320) >> 12) + 320;
        orb = &g_MagicOrbs[MagicAddOrb()];
        orb->pos.vx = effect->pos.vx;
        orb->pos.vy = effect->pos.vy;
        orb->pos.vz = effect->pos.vz;
        orb->picture = effect->frame >> 1;
        orb->scale = radius * 10 + 0x1000;
        orb->radius = radius;
        orb->angle = rand() % 4096;
        offset.vx = 0;
        offset.vy = 0;
        offset.vz = effect->speed;
        rotation.vx = 0;
        rotation.vy = -rsin(effect->frame * 136) / 16;
        rotation.vz = 0x200;
        RotMatrixZYX(&rotation, &matrix);
        RotMatrixY(effect->angle, &matrix);
        matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        RotTransSV(&offset, &orb->velocity, &flag);
    }
    if (++effect->frame == 32) {
        effect->startFrame = EFFECT_DONE;
    }
}
