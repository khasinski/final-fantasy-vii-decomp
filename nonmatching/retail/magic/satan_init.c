//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[4];
    s16 timer;
    s16 duration;
    s16 pad18[4];
} SatanSceneSlot;

typedef struct {
    void* model;
    void* verts;
} SatanScratchWork;

extern SatanSceneSlot g_BattleEffectSlots[];
extern SatanSceneSlot g_BattleDetachedSlots[];
extern s32 g_MagicFlipDir;
extern SVECTOR g_MagicSavedPos[10];
extern u8 g_MagicSavedFlags[10];
extern MATRIX g_MagicTerrainMatrix;
extern SVECTOR g_MagicTerrainDelta[309];
extern SVECTOR g_MagicTerrainTargetVerts[309];
extern u8 g_MagicTerrainCfg[];
extern u8 g_MagicCamCfg[];

extern s32 BattleDetachedRegister(void (*func)(void));
extern void MagicTickSatanScene(void);
extern void MagicInitSatanTerrain(u8* cfg);
extern void MagicBuildSatanGrid(SatanScratchWork* work);
extern void MagicDiffTerrainVerts(SVECTOR* a, SVECTOR* b, SVECTOR* out);
extern void MagicInitSatanRibbons(void);
extern void MagicInitSatanQueues(void);
extern void MagicSetupSatanTex(SatanScratchWork* work);
extern void MagicInitSatanCam(u8* cfg, MATRIX* mat, s32 casterIndex);

void MagicInitSatanScene(void) {
    SatanSceneSlot* slot;
    SVECTOR rot;
    s32 i;
    s16 rotY;

    g_BattleEffectSlots[g_BattleEffectCursor].state = -1;
    slot = &g_BattleDetachedSlots[BattleDetachedRegister(MagicTickSatanScene)];
    BattleEntityGetCenter(g_MagicTargetMask, &slot->pos);
    slot->pos.vy = 0;
    slot->timer = 0;
    slot->duration = 362;

    rotY = g_BattleModels[g_MagicCasterIndex].rootRot.vy;
    if (rotY >= 0x400 && rotY < 0xC00) {
        g_MagicFlipDir = 0;
    } else {
        g_MagicFlipDir = 1;
    }

    rot.vx = 0;
    rot.vy = g_MagicFlipDir * 0x800;
    rot.vz = 0;
    RotMatrix(&rot, &g_MagicTerrainMatrix);
    g_MagicTerrainMatrix.t[1] = 0;
    g_MagicTerrainMatrix.t[0] = slot->pos.vx;
    g_MagicTerrainMatrix.t[2] = slot->pos.vz;
    MagicInitSatanTerrain(g_MagicTerrainCfg);

    for (i = 0; i < 10; i++) {
        g_MagicSavedPos[i] = g_BattleModels[i].rootTrans;
        g_MagicSavedFlags[i] = g_BattleModels[i].specialFlags;
    }

    ((SatanScratchWork*)0x1F800000)->model = g_MagicTerrainModel;
    MagicBuildSatanGrid((SatanScratchWork*)0x1F800000);
    MagicDiffTerrainVerts((SVECTOR*)(g_MagicTerrainModel + 4), g_MagicTerrainTargetVerts, g_MagicTerrainDelta);
    MagicInitSatanRibbons();
    MagicInitSatanQueues();
    ((SatanScratchWork*)0x1F800000)->verts = g_MagicTerrainTargetVerts;
    MagicSetupSatanTex((SatanScratchWork*)0x1F800000);
    MagicInitSatanCam(g_MagicCamCfg, &g_MagicTerrainMatrix, g_MagicCasterIndex);
}
