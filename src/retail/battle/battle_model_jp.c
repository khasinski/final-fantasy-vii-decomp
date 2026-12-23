//! PSYQ=3.3 CC1=2.6.3 COMM=true
// The first Japanese release takes the size of the shadow of an effect model from its file.
#include "battle/battle_private.h"

typedef struct {
    s32 offsets[8];
    u16 pad0;
    u16 shadowScaleX;
    u16 shadowScaleZ;
} EffectModelParts;

void BattleLoadEffectModel(void) {
    EffectModelHeader* header = &g_BattleEffectModel->header;
    s32* offsets;
    s32 i;

    if (g_BattleEffectOnlyAction == 0) {
        header->offsets[1] += (s32)g_BattleEffectModel;
        offsets = (s32*)header->offsets[1];
        for (i = 0; i < 8; i++) {
            offsets[i] += header->offsets[1];
        }
        BattleUnitInitBonesAndMatrixes(EFFECT_MODEL_SLOT,
                                       g_BattleEffectModel->bytes + header->offsets[EFFECT_MODEL_SKELETON], 0);
        // offsets[1] is an address by now, so this reads the wrong place; later releases store 0
        offsets = (s32*)(g_BattleEffectModel->bytes + header->offsets[1]);
        g_BattleModels[EFFECT_MODEL_SLOT].shadowScaleX = ((EffectModelParts*)offsets)->shadowScaleX;
        g_BattleModels[EFFECT_MODEL_SLOT].shadowScaleZ = ((EffectModelParts*)offsets)->shadowScaleZ;
        g_BattleModels[EFFECT_MODEL_SLOT].deathType = 0;
        g_BattleModels[EFFECT_MODEL_SLOT].scale = 0x1000;
        g_BattleActorStates[EFFECT_MODEL_SLOT].animSpeed = ANIM_SPEED_NORMAL;
        g_BattleActorStates[EFFECT_MODEL_SLOT].cameraHeight = 0;
        g_BattleActorStates[EFFECT_MODEL_SLOT].cameraScale[0] = 448;
        g_BattleActorStates[EFFECT_MODEL_SLOT].cameraScale[1] = 512;
        g_BattleActorStates[EFFECT_MODEL_SLOT].cameraScale[2] = 448;
        g_BattleActorStates[EFFECT_MODEL_SLOT].cameraScale[3] = 0;
        for (i = 0; i < LEN(g_BattleActorStates[EFFECT_MODEL_SLOT].cameraViews[0]); i++) {
            g_BattleActorStates[EFFECT_MODEL_SLOT].cameraViews[0][i] = g_BattleEffectModelCamera[i];
            g_BattleActorStates[EFFECT_MODEL_SLOT].cameraViews[1][i] = g_BattleEffectModelCamera[i + 6];
        }
        g_BattleModels[EFFECT_MODEL_SLOT].blendAlpha = g_BattleModels[EFFECT_MODEL_SLOT].clutOffset = 0;
        g_BattleActorStates[EFFECT_MODEL_SLOT].textureOffset = 0;
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vz = 0;
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy = 0;
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vx = 0;
        g_BattleModels[EFFECT_MODEL_SLOT].rootRot.vz = 0;
        g_BattleModels[EFFECT_MODEL_SLOT].rootRot.vx = 0;
        g_BattleModels[EFFECT_MODEL_SLOT].rootRot.vy = 0;
        for (i = 0; i < LEN(g_BattleModels[EFFECT_MODEL_SLOT].boneIndices); i++) {
            g_BattleModels[EFFECT_MODEL_SLOT].boneIndices[i] = 0;
        }
        BattleSetLoadTimToVram((u_long*)(g_BattleEffectModel->bytes + header->offsets[header->numOffsets - 1]), 0, 0,
                               0);
    }
    g_BattleModels[EFFECT_MODEL_SLOT].specialFlags = BATTLE_MODEL_LOADED;
    g_BattleModels[EFFECT_MODEL_SLOT].animControlFlags = ANIM_CTRL_RESTART;
    g_BattleIdleAnimIds[EFFECT_MODEL_SLOT] = 0;
    g_BattleModels[EFFECT_MODEL_SLOT].animId = 0;
}
