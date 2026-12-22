//! PSYQ=3.3 CC1=2.6.3

#include "camera.h"

extern MATRIX g_MagicKnightScene;

void MagicGetKnightPart(MATRIX* part, SVECTOR* pos) {
    MATRIX inverse;

    pos->vx = part->t[0] - g_MagicKnightScene.t[0];
    pos->vy = part->t[1] - g_MagicKnightScene.t[1];
    pos->vz = part->t[2] - g_MagicKnightScene.t[2];
    TransposeMatrix(&g_MagicKnightScene, &inverse);
    ApplyMatrixSV(&inverse, pos, pos);
}
