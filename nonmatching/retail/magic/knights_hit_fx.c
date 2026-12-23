//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern void* g_MagicKnightsFxA;
extern void* g_MagicKnightsFxB;
extern void* g_MagicKnightsFxC;
extern void* g_MagicKnightsFxD;

extern void MagicGetActorBonePos(s32 actor, s32 bone, SVECTOR* out);
extern void MagicKnightsSpawnAt(void* desc, SVECTOR* pos);

void MagicKnightsSpawnHitA(s32 actor) {
    SVECTOR pos;

    MagicGetActorBonePos(actor, g_BattleModels[actor].boneIndices[0], &pos);
    MagicKnightsSpawnAt(&g_MagicKnightsFxA, &pos);
}

void MagicKnightsSpawnHitB(s32 actor) {
    SVECTOR pos;

    MagicGetActorBonePos(actor, g_BattleModels[actor].boneIndices[0], &pos);
    MagicKnightsSpawnAt(&g_MagicKnightsFxB, &pos);
}

void MagicKnightsSpawnHitC(s32 actor) {
    SVECTOR pos;

    MagicGetActorBonePos(actor, g_BattleModels[actor].boneIndices[0], &pos);
    MagicKnightsSpawnAt(&g_MagicKnightsFxC, &pos);
    MagicKnightsSpawnAt(&g_MagicKnightsFxD, &pos);
}
