//! PSYQ=3.3 CC1=2.6.3
#include "deadsef.h"

extern MATRIX g_MagicActorMatrix;
extern MATRIX* g_MagicActorView;
extern ModelRenderDesc g_MagicActorDesc;
extern SVECTOR g_MagicLight;

void MagicMoveShards(s32 now);
void* MagicAddShardPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MagicShard** shards,
    SVECTOR** places, s16** fades);

void MagicDrawShards(void) {
    MagicShard* shards;
    SVECTOR* places;
    s16* fades;
    MagicEffectSlot* effect = CURRENT_EFFECT;
    BattleModel* actor;
    s32 i;

    if (!g_BattlePaused) {
        MagicMoveShards(effect->frame);
    }
    shards = g_MagicShards;
    places = g_MagicShardPos;
    fades = g_MagicShardFade;
    CompMatrix(&g_BattleWorldView.m, &g_MagicActorMatrix, g_MagicActorView);
    SetRotMatrix(g_MagicActorView);
    SetTransMatrix(g_MagicActorView);
    SetFarColor(0xFF, 0xFF, 0xFF);
    actor = &g_BattleModels[DEAD_ACTOR];
    for (i = 0; i < actor->numBones; i++) {
        g_MagicActorDesc.model = actor->boneModels[i];
        if (g_MagicActorDesc.model != NULL) {
            g_BattlePrim = MagicAddShardPrims(&g_MagicActorDesc, g_cDb->ot, 12, g_BattlePrim, &shards, &places, &fades);
        }
    }
    if (!g_BattlePaused) {
        g_MagicActorMatrix.t[2] -= 30;
        g_MagicLight.vz -= 30;
        effect->frame++;
        if (effect->frame >= 510) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
