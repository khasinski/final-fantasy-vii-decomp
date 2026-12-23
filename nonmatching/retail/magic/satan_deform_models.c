//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct SatanDeformState {
    void* mesh;
    s32 pad4[3];
    s32 dir;
    s32 pad14[33];
    SVECTOR p0;
    SVECTOR p1;
    SVECTOR p2;
    s32 padB0[10];
    s32 hit;
} SatanDeformState;

extern s32 g_MagicSatanDir;
extern VECTOR g_MagicSatanCenter;
extern SVECTOR g_MagicSatanBasePos[10];
extern u8 g_MagicSatanSavedFlags[10];
extern u8 g_MagicSatanMeshData[];
extern s16 g_BattleSennkokuTargetMask;
extern s16 g_BattleSennkokuCandidateMask;

extern void MagicSatanHitTest(SatanDeformState* state, SVECTOR* pos);
extern s16 MagicSatanCalcHeight(SVECTOR* p0, SVECTOR* p1, SVECTOR* p2);

void MagicSatanDeformModels(SatanDeformState* state, s32 scale) {
    s32 minX;
    s32 maxX;
    s32 minZ;
    s32 maxZ;
    s32 i;

    state->mesh = g_MagicSatanMeshData;
    state->dir = g_MagicSatanDir;
    if (g_MagicSatanDir != 0) {
        minX = g_MagicSatanCenter.vx - 2184;
        maxX = g_MagicSatanCenter.vx + 2184;
        minZ = g_MagicSatanCenter.vz - 3416;
        maxZ = g_MagicSatanCenter.vz + 3696;
    } else {
        minX = g_MagicSatanCenter.vx - 2184;
        maxX = g_MagicSatanCenter.vx + 2184;
        minZ = g_MagicSatanCenter.vz - 3696;
        maxZ = g_MagicSatanCenter.vz + 3416;
    }

    g_BattleSennkokuTargetMask = 0;
    g_BattleSennkokuCandidateMask = 0;

    for (i = 0; i < 10; i++) {
        s32 x = g_BattleModels[i].rootTrans.vx;
        s32 z;

        if (x < minX || x > maxX) {
            continue;
        }
        z = g_BattleModels[i].rootTrans.vz;
        if (z < minZ || z > maxZ) {
            continue;
        }

        MagicSatanHitTest(state, &g_BattleModels[i].rootTrans);
        if (state->hit != 0) {
            s32 dy;

            state->p0.vy = g_MagicSatanBasePos[i].vy;
            dy = (MagicSatanCalcHeight(&state->p0, &state->p1, &state->p2) * scale) >> 12;
            g_BattleModels[i].rootTrans.vy = g_MagicSatanBasePos[i].vy - dy;
            if (dy != 0) {
                g_BattleModels[i].specialFlags |= 0x10;
            } else if ((g_MagicSatanSavedFlags[i] & 0x10) == 0) {
                g_BattleModels[i].specialFlags &= ~0x10;
            }
        }
    }
}
