//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"
#include "view.h"

// Transform the origin into camera space. Move along the view ray before
// applying the local rotation and uniform scale.
// The Japanese release does not have this function: in all its overlays MagicFlipPage follows directly on the code of
// targets.c. Only the other versions match here.
void MagicSetViewTransform(SVECTOR* pos, SVECTOR* angles, s16 scale, s32 depth) {
    MATRIX transform;
    MATRIX rotation;
    VECTOR direction;
    s32 flag;
    s16 i;

    for (i = 0; i < 3; i++) {
        transform.m[0][i] = transform.m[1][i] = transform.m[2][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(pos, (VECTOR*)transform.t, &flag);
    if (depth) {
        VectorNormal((VECTOR*)transform.t, &direction);
        transform.t[0] += (depth * direction.vx) >> 12;
        transform.t[1] += (depth * direction.vy) >> 12;
        transform.t[2] += (depth * direction.vz) >> 12;
    }
    transform.m[0][0] = transform.m[1][1] = transform.m[2][2] = scale;
    RotMatrixYXZ(angles, &rotation);
    MulMatrix(&transform, &rotation);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
}
