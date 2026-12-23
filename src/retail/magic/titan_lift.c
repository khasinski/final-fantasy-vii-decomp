//! PSYQ=3.3 CC1=2.6.3
#include "titan_lift.h"

#define FIRST_ENEMY 4
#define PLATE_EDGE 5000

#define PLATE_INVERSE ((MATRIX*)0x1F800300)
#define PLATE_MATRIX ((MATRIX*)0x1F800320)
#define PLATE_POS ((SVECTOR*)0x1F800340)

// Turns what stands on the plate of ground along with it. What slides past the edge of
// the plate stays behind, the later the more.
void MagicLiftTargets(SVECTOR* rotation, s32 frame) {
    MATRIX* inverse = PLATE_INVERSE;
    MATRIX* matrix = PLATE_MATRIX;
    SVECTOR* pos = PLATE_POS;
    s32 i;

    TransposeMatrix(&g_MagicView, PLATE_INVERSE);
    RotMatrixYXZ(rotation, PLATE_MATRIX);
    for (i = FIRST_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
        if ((g_MagicTargets >> i) & 1) {
            pos->vx = g_MagicTargetPos[i].vx - g_MagicView.t[0];
            pos->vy = g_MagicTargetPos[i].vy - g_MagicView.t[1];
            pos->vz = g_MagicTargetPos[i].vz - g_MagicView.t[2];
            ApplyMatrixSV(inverse, pos, pos);
            pos->vz += frame * 100 - PLATE_EDGE;
            if (pos->vz < 0) {
                ApplyMatrixSV(matrix, pos, pos);
                pos->vz += PLATE_EDGE;
                ApplyMatrixSV(&g_MagicView, pos, pos);
                g_BattleModels[i].rootTrans.vx = pos->vx + g_MagicView.t[0];
                g_BattleModels[i].rootTrans.vy = pos->vy + g_MagicView.t[1];
                g_BattleModels[i].rootTrans.vz = pos->vz + g_MagicView.t[2];
            }
            g_BattleModels[i].rootRot.vx = rotation->vx;
        }
    }
}
