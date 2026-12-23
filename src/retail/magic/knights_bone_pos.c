//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

void MagicGetBoneLocalPos(s32 actor, s32 bone, SVECTOR* out) {
    MATRIX inv;

    out->vx = g_BattleModels[actor].boneTransforms[bone].m.t[0] - g_MagicPlace.t[0];
    out->vy = g_BattleModels[actor].boneTransforms[bone].m.t[1] - g_MagicPlace.t[1];
    out->vz = g_BattleModels[actor].boneTransforms[bone].m.t[2] - g_MagicPlace.t[2];
    TransposeMatrix(&g_MagicPlace, &inv);
    ApplyMatrixSV(&inv, out, out);
}
