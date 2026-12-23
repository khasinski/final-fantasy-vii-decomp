//! PSYQ=3.3 CC1=2.6.3
#include "lasboss.h"

extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern SVECTOR g_MagicCameraRotation;
extern MATRIX g_MagicCameraMatrix;
extern u8 g_BattleMenuLocked;
extern u_long g_MagicTexture[];
extern u_long g_MagicCameraScript[];

void MagicSpawnCamera(void* script, MATRIX* matrix, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    MagicRiseEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[15], &effect->pos);
    BattleEntityGetCenter(g_MagicTargets, &effect->velocity);
    g_MagicCameraMatrix.t[0] = g_MagicCameraMatrix.t[1] = 0;
    g_MagicCameraMatrix.t[2] = 0;
    RotMatrixYXZ(&g_MagicCameraRotation, &g_MagicCameraMatrix);
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicCameraMatrix, caster);
    BattleEffectRegister(MagicUpdateShake);
    g_BattleMenuLocked = 1;
}
