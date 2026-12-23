//! PSYQ=3.3 CC1=2.6.3
#include "deadsef.h"

#define PARTY 3

typedef struct {
    u8 pad0[0xC];
    s16 flags;
    u8 padE[0x66];
} MagicActorState;

extern MagicActorState g_BattleActorStates[];
extern s16 g_MagicCameraScript[];
extern MATRIX g_MagicCameraView;
extern SVECTOR g_MagicActorPos;
extern SVECTOR g_MagicLight;
extern MATRIX g_MagicActorMatrix;
extern u8 g_BattleMenuLocked;
extern CVECTOR g_BattleStageFarColor;

void MagicUpdateFlicker(void);
void MagicAddRays(void);
void MagicAddFlashes(void);
void MagicSplitActor(void);
void MagicDrawShards(void);
void MagicDrawWhite(void);
void MagicSpawnCamera(void* script, MATRIX* view, s32 target);

void MagicUpdateSequence(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;
    s32 frame;
    s32 i;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 200) {
            if (frame == 0) {
                g_BattleStageFarColor.r = 0;
                g_BattleStageFarColor.g = 0;
                g_BattleStageFarColor.b = 0;
                BattleFixedPointRampUpdateInit(0x400, 10);
                g_BattleActorStates[DEAD_ACTOR].flags |= 2;
                BattleEffectRegister(MagicUpdateFlicker);
                g_BattleModels[DEAD_ACTOR].colorR = 0xFF;
                g_BattleModels[DEAD_ACTOR].colorG = 0xFF;
                g_BattleModels[DEAD_ACTOR].colorB = 0xFF;
                g_BattleModels[DEAD_ACTOR].blendAlpha = 0;
            }
            if (frame == 60) {
                BattleEffectRegister(MagicAddRays);
                BattleEffectRegister(MagicAddFlashes);
            }
            if (frame == 199) {
                MagicSplitActor();
                g_BattleModels[DEAD_ACTOR].specialFlags |= 2;
                g_BattleActorStates[DEAD_ACTOR].flags &= ~2;
            }
            g_BattleModels[DEAD_ACTOR].blendAlpha = (u32)((rsin((frame << 12) * 3 / 200 + 0xC00) + 0x1000) / 2) >> 1;
        } else if ((frame -= 200) < 510) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawShards);
            }
            if (frame == 450) {
                BattleDetachedRegister(MagicDrawWhite);
            }
        } else {
            g_BattleModels[DEAD_ACTOR].specialFlags = (g_BattleModels[DEAD_ACTOR].specialFlags & ~2) | 4;
            for (i = 0; i < PARTY; i++) {
                g_BattleModels[i].specialFlags = (g_BattleModels[i].specialFlags & ~2) | 4;
            }
            g_BattleMenuLocked = 0;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

void MagicInit(void) {
    s32 i;

    BattleGetPartPosition(DEAD_ACTOR, g_BattleModels[DEAD_ACTOR].boneIndices[0], &g_MagicActorPos);
    g_MagicLight.vx = g_MagicActorPos.vx;
    g_MagicLight.vy = g_MagicActorPos.vy;
    g_MagicCameraView.t[0] = g_MagicActorPos.vx;
    g_MagicCameraView.t[1] = g_MagicActorPos.vy;
    g_MagicLight.vz = g_MagicActorPos.vz;
    g_MagicCameraView.t[2] = g_MagicActorPos.vz;
    BattleEffectRegister(MagicUpdateSequence);
    for (i = 0; i < PARTY; i++) {
        g_BattleModels[i].specialFlags |= 2;
    }
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicCameraView, 0);
    g_BattleMenuLocked = 1;
    BattleAkaoCommand(0x21, 0x40, 0x2DA, 0x2DB);
}
