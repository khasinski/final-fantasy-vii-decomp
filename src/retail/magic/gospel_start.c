//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

#define PAGE_SIZE 0x8000

extern u_long g_MagicTexture[];
extern u8 g_MagicPages[2][PAGE_SIZE];
extern s32 g_MagicHitTargets;
extern MATRIX g_MagicScene;
extern SVECTOR g_MagicSceneAngles;
extern s16 g_MagicCameraScriptA[];
extern s16 g_MagicCameraScriptB[];
extern u8 g_BattleMenuLocked;
extern u8 g_BattleStageHideFlags;

void MagicClearParticles(void);
void MagicUpdateParticles(void);
void MagicUpdateSequence(void);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

// The effect flips the pages itself: its frame is the other page.
void MagicSwapPages(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPages[effect->frame == 0 ? 1 : 0];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 3) {
        effect->startFrame = EFFECT_DONE;
        g_BattleMenuLocked = 0;
    }
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR center;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicSwapPages);
    g_MagicHitTargets = targets;
    BattleEntityGetCenter(targets, &center);
    g_MagicSceneAngles.vy = g_BattleModels[caster].rootRot.vy + 0x800;
    RotMatrixYXZ(&g_MagicSceneAngles, &g_MagicScene);
    g_MagicScene.t[0] = g_BattleModels[caster].rootTrans.vx;
    g_MagicScene.t[2] = g_BattleModels[caster].rootTrans.vz;
    MagicClearParticles();
    BattleEffectRegister(MagicUpdateParticles);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraScriptA, &g_MagicScene, caster);
    } else {
        MagicSpawnCamera(g_MagicCameraScriptB, &g_MagicScene, caster);
    }
    BattleEffectRegister(MagicUpdateSequence);
    g_BattleMenuLocked = 1;
    g_BattleStageHideFlags |= 8;
}
