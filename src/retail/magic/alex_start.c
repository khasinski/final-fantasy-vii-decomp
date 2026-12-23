//! PSYQ=3.3 CC1=2.6.3
#include "alex_beam.h"

extern s16 g_MagicCameraNear[];
extern s16 g_MagicCameraFar[];

void MagicSubReset200(void);
void MagicUpdateSubEffects200(void);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

void MagicStart(s32 targets, s32 caster) {
    SVECTOR center;
    s16* script;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicSceneRotation.vy = 0x800;
        g_MagicScene.t[2] = center.vz + 5000;
    } else {
        g_MagicScene.t[2] = center.vz - 5000;
    }
    RotMatrixYXZ(&g_MagicSceneRotation, &g_MagicScene);
    MagicSubReset200();
    BattleEffectRegister(MagicUpdateSubEffects200);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraNear, &g_MagicScene, caster);
    } else {
        MagicSpawnCamera(g_MagicCameraFar, &g_MagicScene, caster);
    }
    BattleEffectRegister(MagicUpdateAlexander);
    g_BattleStageHideFlags |= 8;
}
