//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <libc.h>

// The caller supplies a non-empty target mask. Use the root bone of each actor.
void MagicGetTargetCenter(s16 mask, SVECTOR* center) {
    VECTOR sum;
    SVECTOR pos;
    s16 count = 0;
    s16 i;

    sum.vx = sum.vy = sum.vz = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((mask >> i) & 1) {
            BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &pos);
            sum.vx += pos.vx;
            sum.vy += pos.vy;
            sum.vz += pos.vz;
            count++;
        }
    }
    center->vx = sum.vx / count;
    center->vy = sum.vy / count;
    center->vz = sum.vz / count;
}

void MagicRandomOffset(s16 length, s16 spread, SVECTOR* offset) {
    SVECTOR displacement;
    SVECTOR angles;
    MATRIX matrix;

    displacement.vx = displacement.vz = 0;
    displacement.vy = length + (rand() % spread * 2 - spread);
    angles.vy = 0;
    angles.vx = rand() % 800 - 400;
    angles.vz = rand() % 800 - 400;
    RotMatrix(&angles, &matrix);
    ApplyMatrixSV(&matrix, &displacement, offset);
}
