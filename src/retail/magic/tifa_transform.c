//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

void MagicTransformPoint(MATRIX* mat, SVECTOR* in, SVECTOR* out) {
    SVECTOR diff;
    MATRIX invCam;
    MATRIX rel;

    diff.vx = mat->t[0] - g_BattleWorldView.m.t[0];
    diff.vy = mat->t[1] - g_BattleWorldView.m.t[1];
    diff.vz = mat->t[2] - g_BattleWorldView.m.t[2];
    TransposeMatrix(&g_BattleWorldView.m, &invCam);
    ApplyMatrixSV(&invCam, &diff, &diff);
    MulMatrix0(&invCam, mat, &rel);
    ApplyMatrixSV(&rel, in, out);
    out->vx += diff.vx;
    out->vy += diff.vy;
    out->vz += diff.vz;
}
