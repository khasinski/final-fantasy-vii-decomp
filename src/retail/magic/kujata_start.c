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
    RotMatrixYXZ(&g_MagicStartRot, &g_MagicPlace);
    g_MagicShardBurst = (SVECTOR*)g_MagicTimData;
    g_MagicShardPlaces = (SVECTOR*)g_MagicTimData + KUJATA_SHARDS;
    g_MagicPlace.t[2] = center.vz;
    if (rand() & 0x100) {
        MagicStartCamScript(&g_MagicCamScriptB, &g_MagicPlace, caster);
    } else {
        MagicStartCamScript(&g_MagicCamScriptA, &g_MagicPlace, caster);
    }
    BattleEffectRegister(MagicUpdateKujataMain);
    g_BattleStageHideFlags |= 8;
}
