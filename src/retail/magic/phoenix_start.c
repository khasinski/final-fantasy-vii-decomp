//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"

#define SUMMON_DISTANCE 5000

extern u_long g_MagicTextures[];
extern MATRIX g_MagicLocal;
extern SVECTOR g_MagicAngles;
extern s32 g_MagicTargets;
extern u8 g_BattleStageHideFlags;
extern s32 g_MagicCameraScriptA[];
extern s32 g_MagicCameraScriptB[];

void MagicUpdateSequence(void);
void MagicSpawnCamera(void* script, MATRIX* view, s32 target);

void MagicInit(s32 targets, s32 target) {
    SVECTOR center;

    BattleSetLoadTimToVram(g_MagicTextures, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz > g_BattleModels[target].rootTrans.vz) {
        g_MagicLocal.t[2] = center.vz - SUMMON_DISTANCE;
    } else {
        g_MagicAngles.vy = 0x800;
        g_MagicLocal.t[2] = center.vz + SUMMON_DISTANCE;
    }
    RotMatrixYXZ(&g_MagicAngles, &g_MagicLocal);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraScriptA, &g_MagicLocal, target);
    } else {
        MagicSpawnCamera(g_MagicCameraScriptB, &g_MagicLocal, target);
    }
    BattleEffectRegister(MagicUpdateSequence);
    g_BattleStageHideFlags |= 8;
}
