//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"
#include "weapon_model.h"

#define PAGE_SIZE 0x8000
#define HIT_FRAMES 90
#define HIT_INTERVAL 9 // for each of the ten hits
#define TRAIL_FRAME 30
#define BEAM_DELAY 15 // while the beam grows out of the weapon

typedef struct {
    s16 target;
    s16 hit; // number of the hit, as in g_BattleTargetSlots
} MagicTargetEntry;

extern MATRIX* g_MagicWeaponMatrix;
extern SVECTOR g_MagicWeaponEnd;
extern MagicSpriteEffect* g_MagicRippleEffect;
extern s32 g_MagicHitCount;
extern MagicTargetEntry g_MagicTargetOrder[NUM_BATTLE_ACTOR];
extern u8 g_BattleTargetSlots[NUM_BATTLE_ACTOR];
extern u8 g_MagicPages[2][PAGE_SIZE];
extern u_long g_MagicTexture[];
extern SVECTOR g_MagicSceneAngles;
extern MATRIX g_MagicScene;
extern s16 g_MagicCameraScript[];
extern u8 g_BattleMenuLocked;

s32 BattleCountSetBits(s32 mask);
void MagicAddTrail(void);
void MagicUpdateRipple(void);
void MagicUpdateBeam(void);
void MagicDrawFlare(void);
void MagicFadeScreen(void);
void MagicFadeStage(void);
void MagicMoveCaster(void);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

// Runs the phases beside MagicMoveCaster, and keeps the start of the beam at the end of the weapon.
void MagicUpdateSequence(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* flare;
    TargetSequenceEvent* event;
    s32 frame;

    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[g_MagicCaster].bones[0].m,
                                g_MagicWeaponMatrix);
    ApplyMatrixSV(g_MagicWeaponMatrix, &g_MagicWeaponEnd, &g_MagicBeamStart);
    g_MagicBeamStart.vx += g_MagicWeaponMatrix->t[0];
    g_MagicBeamStart.vy += g_MagicWeaponMatrix->t[1];
    g_MagicBeamStart.vz += g_MagicWeaponMatrix->t[2];
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < PHASE_DRAW) {
            if (frame == 0) {
                g_BattleStageFarColor.r = 0x40;
                g_BattleStageFarColor.g = 0x10;
                g_BattleStageFarColor.b = 0;
                BattleFixedPointRampUpdateInit(0x500, 10);
            }
            if (frame == TRAIL_FRAME) {
                BattleEffectRegister(MagicAddTrail);
                BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans),
                                  0x18C);
            }
        } else if ((frame -= PHASE_DRAW) < PHASE_JUMP) {
        } else if ((frame -= PHASE_JUMP) < PHASE_WAIT) {
            if (frame == 0) {
                g_MagicRippleEffect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRipple)];
            }
        } else if ((frame -= PHASE_WAIT) < PHASE_BEAM) {
            if (frame == 0) {
                BattleEffectRegister(MagicUpdateBeam);
                flare = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlare)];
                flare->pos = g_MagicBeamStart;
                BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicBeamStart), 0x182);
            }
            if (frame == BEAM_DELAY) {
                BattleEffectRegister(MagicFadeScreen);
            }
            if (frame >= BEAM_DELAY) {
                frame -= BEAM_DELAY;
                if (frame % HIT_INTERVAL == HIT_INTERVAL / 2 && g_MagicHitCount < NUM_BATTLE_ACTOR) {
                    event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
                    event->target = g_MagicTargetOrder[g_MagicHitCount].target;
                    event->hit = g_MagicTargetOrder[g_MagicHitCount].hit;
                    g_MagicHitCount++;
                }
            }
        } else if ((frame -= PHASE_BEAM) < PHASE_LAND) {
            if (frame == 0) {
                BattleEffectRegister(MagicFadeStage);
            }
        } else if ((frame -= PHASE_LAND) < 10) {
            if (frame == 0) {
                BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans),
                                  0x38);
            }
        } else {
            g_BattleStageHideFlags = 0;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// The effect flips the pages itself: its frame is the page in use.
void MagicFlipPage(void) {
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
    for (target = 0; target < NUM_BATTLE_ACTOR; target++) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if (g_BattleTargetSlots[i] == target) {
                g_MagicTargetOrder[count].target = target;
                g_MagicTargetOrder[count].hit = i;
                count++;
            }
        }
    }
}

void MagicStart(s32 targets, s32 caster) {
    s32 time;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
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
    g_BattleStageHideFlags |= STAGE_HIDE_RAIN;
}
