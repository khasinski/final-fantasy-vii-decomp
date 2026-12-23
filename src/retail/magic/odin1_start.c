//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
typedef struct {
    s32 size; // of the vertices, in bytes
    SVECTOR vertices[1];
} MagicVertexList;

#define ODIN_DISTANCE 3400

extern SVECTOR g_MagicStageRotation;
extern MATRIX g_MagicStageMatrix;
extern u8 g_BattleStageHideFlags;
extern s32 g_MagicVictim;
extern u8 g_MagicTim[];
extern MagicVertexList g_MagicShellModel;
extern MagicVertexList g_MagicCoreModel;
extern SVECTOR g_MagicShellShape[];
extern SVECTOR g_MagicCoreShape[];
extern SVECTOR g_MagicShellDeltas[];
extern SVECTOR g_MagicCoreDeltas[];
extern s16 g_MagicCameraFar[];
extern s16 g_MagicCameraNear[];

void MagicGetVertexDeltas(MagicVertexList* from, SVECTOR* to, SVECTOR* deltas);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
void MagicUpdateAttack(void);

void MagicStart(s32 targets, s32 caster) {
    SVECTOR pos;
    s32 i;

    BattleSetLoadTimToVram(g_MagicTim, 0, 0, 0);
    for (i = 0; i < 10; i++) {
        if ((targets >> i) & 1) {
            g_MagicVictim = i;
            break;
        }
    }
    BattleGetPartPosition(g_MagicVictim, g_BattleModels[g_MagicVictim].boneIndices[0], &pos);
    if (pos.vz > g_BattleModels[caster].rootTrans.vz) {
        g_MagicStageMatrix.t[2] = pos.vz - ODIN_DISTANCE;
    } else {
        g_MagicStageRotation.vy = 0x800;
        g_MagicStageMatrix.t[2] = pos.vz + ODIN_DISTANCE;
    }
    g_MagicStageMatrix.t[0] = pos.vx;
    RotMatrixYXZ(&g_MagicStageRotation, &g_MagicStageMatrix);
    MagicGetVertexDeltas(&g_MagicShellModel, g_MagicShellShape, g_MagicShellDeltas);
    MagicGetVertexDeltas(&g_MagicCoreModel, g_MagicCoreShape, g_MagicCoreDeltas);
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)].pos = pos;
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraNear, &g_MagicStageMatrix, caster);
    } else {
        MagicSpawnCamera(g_MagicCameraFar, &g_MagicStageMatrix, caster);
    }
    g_BattleStageHideFlags |= 8;
}
