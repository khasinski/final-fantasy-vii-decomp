//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"
#include "weapon_model.h"

#define PAGE_SIZE 0x8000
#define TARGETS 10
#define HIT_FRAMES 90

typedef struct {
    s16 target;
    s16 index;
} MagicTargetEntry;

typedef struct {
    s16 target;
    s16 pad2[7];
    s16 index;
} MagicSequenceEvent;

extern MATRIX* g_MagicWeaponMatrix;
extern SVECTOR g_MagicWeaponEnd;
extern MagicSpriteEffect* g_MagicRippleEffect;
extern s32 g_MagicHitCount;
extern MagicTargetEntry g_MagicTargetOrder[TARGETS];
extern u8 g_BattleTargetSlots[TARGETS];
extern u8 g_MagicPages[2][PAGE_SIZE];
extern u_long g_MagicTexture[];
extern s32 g_MagicHitTargets;
extern SVECTOR g_MagicSceneAngles;
extern MATRIX g_MagicScene;
extern s32 g_MagicMoveTime;
extern s32 g_MagicTurnTime;
extern s32 g_MagicStayTime;
extern s16 g_MagicCameraScript[];
extern u8 g_BattleMenuLocked;
extern u8 g_BattleStageHideFlags;

s32 BattleCountSetBits(s32 mask);
void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out);
void MagicAddTrail(void);
void MagicUpdateRipple(void);
void MagicUpdateBeam(void);
void MagicDrawFlare(void);
void MagicFadeScreen(void);
void MagicFadeStage(void);
void MagicMoveCaster(void);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

void MagicUpdateSequence(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* flare;
    MagicSequenceEvent* event;
    s32 frame;

    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[g_MagicCaster].bones[0].m,
                                g_MagicWeaponMatrix);
    ApplyMatrixSV(g_MagicWeaponMatrix, &g_MagicWeaponEnd, &g_MagicBeamStart);
    g_MagicBeamStart.vx += g_MagicWeaponMatrix->t[0];
    g_MagicBeamStart.vy += g_MagicWeaponMatrix->t[1];
    g_MagicBeamStart.vz += g_MagicWeaponMatrix->t[2];
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 54) {
            if (frame == 0) {
                g_BattleStageFarColor.r = 0x40;
                g_BattleStageFarColor.g = 0x10;
                g_BattleStageFarColor.b = 0;
                BattleFixedPointRampUpdateInit(0x500, 10);
            }
            if (frame == 30) {
                BattleEffectRegister(MagicAddTrail);
                BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans), 0x18C);
            }
        } else if ((frame -= 54) < 10) {
        } else if ((frame -= 10) < 19) {
            if (frame == 0) {
                g_MagicRippleEffect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRipple)];
            }
        } else if ((frame -= 19) < 115) {
            if (frame == 0) {
                BattleEffectRegister(MagicUpdateBeam);
                flare = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlare)];
                flare->pos = g_MagicBeamStart;
                BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicBeamStart), 0x182);
            }
            if (frame == 15) {
                BattleEffectRegister(MagicFadeScreen);
            }
            if (frame >= 15) {
                frame -= 15;
                if (frame % 9 == 4 && g_MagicHitCount < TARGETS) {
                    event = (MagicSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
                    event->target = g_MagicTargetOrder[g_MagicHitCount].target;
                    event->index = g_MagicTargetOrder[g_MagicHitCount].index;
                    g_MagicHitCount++;
                }
            }
        } else if ((frame -= 115) < 10) {
            if (frame == 0) {
                BattleEffectRegister(MagicFadeStage);
            }
        } else if ((frame -= 10) < 10) {
            if (frame == 0) {
                BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans), 0x38);
            }
        } else {
            g_BattleStageHideFlags = 0;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// The effect flips the pages itself: its frame is the page in use.
void MagicSwapPages(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPages[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
        g_BattleMenuLocked = 0;
    }
}

// The beam goes from one actor to the next, so the hits have to be sorted by the actor.
void MagicSortTargets(void) {
    s32 target;
    s32 count;
    s32 i;

    count = 0;
    for (target = 0; target < TARGETS; target++) {
        for (i = 0; i < TARGETS; i++) {
            if (g_BattleTargetSlots[i] == target) {
                g_MagicTargetOrder[count].target = target;
                g_MagicTargetOrder[count].index = i;
                count++;
            }
        }
    }
}

void MagicStart(s32 targets, s32 caster) {
    s32 time;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicSwapPages);
    g_MagicHitTargets = targets;
    g_MagicCaster = caster;
    BattleEntityGetCenter(targets, &g_MagicBeamTarget);
    if (g_MagicBeamTarget.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicSceneAngles.vy = 0x800;
    }
    RotMatrixYXZ(&g_MagicSceneAngles, &g_MagicScene);
    g_MagicScene.t[0] = 0;
    g_MagicScene.t[1] = 0;
    g_MagicScene.t[2] = g_MagicBeamTarget.vz;
    time = HIT_FRAMES / BattleCountSetBits(targets);
    g_MagicMoveTime = time;
    g_MagicTurnTime = time / 2;
    g_MagicStayTime = time - time / 2;
    MagicSortTargets();
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSequence)].pos = g_MagicBeamTarget;
    BattleEffectRegister(MagicMoveCaster);
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicScene, caster);
    g_BattleMenuLocked = 1;
    g_BattleStageHideFlags |= 8;
}
