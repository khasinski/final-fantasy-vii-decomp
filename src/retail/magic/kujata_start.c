//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

void MagicStartKujata(s32 targetMask, s32 caster) {
    SVECTOR center;

    BattleSetLoadTimToVram(g_MagicTimData, 0, 0, 0);
    g_MagicTargetMask = targetMask;
    BattleEntityGetCenter(targetMask, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicStartRot.vy = 0x800;
    }
    RotMatrixYXZ(&g_MagicStartRot, &g_MagicStartMat);
    g_MagicTimPtr = g_MagicTimData;
    g_MagicTimPtr2 = g_MagicTimData + 0x8C0;
    g_MagicStartMat.t[2] = center.vz;
    if (rand() & 0x100) {
        MagicStartCamScript(&g_MagicCamScriptB, &g_MagicStartMat, caster);
    } else {
        MagicStartCamScript(&g_MagicCamScriptA, &g_MagicStartMat, caster);
    }
    BattleEffectRegister(MagicUpdateKujataMain);
    g_BattleStageHideFlags |= 8;
}
