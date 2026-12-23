//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"
#include "model_prims_scatter.h"

extern KujataEffect g_BattleEffectSlots[];

#define SHARD_BURST_LENGTH 2000
// too large for VectorNormal
#define IS_LARGE(x) ((u32)((x) + 0x4000) > 0x8000)

// Works out where the shards of the crystal fly when it bursts: along the normal of each face.
void MagicCalcShardBurst(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    u8* vertices = g_MagicCrystalData.vertices;
    MagicShardFace* face;
    SVECTOR* normal;
    s16 count;
    s32 i;
    s32 length;

    g_MagicShardBurst = (SVECTOR*)g_MagicTimData;
    normal = g_MagicShardBurst;
    face = (MagicShardFace*)(vertices + g_MagicCrystalData.vertexBytes);
    count = *(s32*)face;
    face = (MagicShardFace*)((s32*)face + 1);
    for (i = 0; i < count; i++) {
        SVECTOR* v0 = (SVECTOR*)(vertices + face->v0);
        SVECTOR* v1 = (SVECTOR*)(vertices + face->v1);
        SVECTOR* v2 = (SVECTOR*)(vertices + face->v2);

        g_MagicNormalWork->edgeA.vx = v2->vx - v1->vx;
        g_MagicNormalWork->edgeA.vy = v2->vy - v1->vy;
        g_MagicNormalWork->edgeA.vz = v2->vz - v1->vz;
        g_MagicNormalWork->edgeB.vx = v1->vx - v0->vx;
        g_MagicNormalWork->edgeB.vy = v1->vy - v0->vy;
        g_MagicNormalWork->edgeB.vz = v1->vz - v0->vz;
        OuterProduct0(&g_MagicNormalWork->edgeA, &g_MagicNormalWork->edgeB, &g_MagicNormalWork->normal);
        while (IS_LARGE(g_MagicNormalWork->normal.vx) || IS_LARGE(g_MagicNormalWork->normal.vy) ||
               IS_LARGE(g_MagicNormalWork->normal.vz)) {
            g_MagicNormalWork->normal.vx >>= 1;
            g_MagicNormalWork->normal.vy >>= 1;
            g_MagicNormalWork->normal.vz >>= 1;
        }
        VectorNormal(&g_MagicNormalWork->normal, &g_MagicNormalWork->normal);
        length = SHARD_BURST_LENGTH;
        normal->vx = (g_MagicNormalWork->normal.vx * length) >> 12;
        normal->vy = (g_MagicNormalWork->normal.vy * length) >> 12;
        normal->vz = (g_MagicNormalWork->normal.vz * length) >> 12;
        face++;
        normal++;
    }
    slot->state = -1;
}
