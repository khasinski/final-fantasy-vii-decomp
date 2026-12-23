//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

typedef union {
    EffectModelStartEvent start;
    LoadFileEvent load;
} SequenceEvent;

extern TuponEffect g_BattleEffectSlots[];
extern s16 g_BattleHitTargetMask;
extern SVECTOR g_MagicFlarePosA;
extern SVECTOR g_MagicFlarePosB;
extern s32 g_MagicTargets;
extern s16 g_MagicSavedHeights[NUM_BATTLE_ACTOR];
extern s16 g_MagicCameraVars[];
extern s16 g_MagicCameraScript[];

void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

// One white flash while the world turns over
void MagicFlashWhite(void) {
    TuponEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            MagicStartWhiteFade(4);
        } else if (effect->frame == 4) {
            MagicFadeOutWhite(4);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// The whole attack, one act after another. The acts without code only let the time pass.
void MagicUpdateSequence(void) {
    TuponEffect* effect = CURRENT_EFFECT;
    TuponEffect* child;
    SequenceEvent* event;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 5) {
            if (frame == 0) {
                BattleEffectRegister(MagicCycleFarColor);
                BattleFixedPointRampUpdateInit(0x1000, 5);
            }
        } else if ((frame -= 5) < 50) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnTuponDust);
                BattleEffectRegister(MagicSpawnTuponWhirl);
                event = (SequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
                event->load.file = 3;
                event->load.buffer = g_MagicTextures;
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x21A, 0x21B, 0x21C);
            }
        } else if ((frame -= 50) < 10) {
        } else if ((frame -= 10) < 10) {
            if (frame == 9) {
                event = (SequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
                event->start.Pos.vx = 0;
                event->start.Pos.vy = SKY_HEIGHT;
                event->start.Pos.vz = g_MagicPlace.t[2];
                event->start.RotY = g_MagicAngles.vy + 0x800;
                BattleEffectRegister(MagicShowSummon);
            }
        } else if ((frame -= 10) < 15) {
            if (frame == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTwinFlare)];
                child->pos = g_MagicFlarePosA;
                child->velocity = g_MagicFlarePosB;
            }
        } else if ((frame -= 15) < 30) {
        } else if ((frame -= 30) < 35) {
            if (frame == 0) {
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x21D, 0x21E, 0x21F);
            }
            if (frame == 34) {
                MagicDrawGroundWave();
            }
        } else if ((frame -= 35) < 15) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnTuponRocks);
            }
        } else if ((frame -= 15) < 30) {
            if (frame == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTuponTube)];
                child->pos.vx = rand() & 0xFFF;
                child->pos.vy = rand() & 0xFFF;
                child->pos.vz = rand() & 0xFFF;
                child->velocity.vx = child->velocity.vy = child->velocity.vz = 0;
                BattleEffectRegister(MagicSpawnDebrisRocks);
            }
        } else if ((frame -= 30) < 20) {
        } else if ((frame -= 20) < 30) {
        } else if ((frame -= 30) < 35) {
            if (frame == 34) {
                BattleWaitCdrom();
                BattleSetLoadTimToVram(g_MagicTextures, 0, 0, 0);
                BattleEffectRegister(MagicFlipWorld);
            }
            if (frame == 30) {
                BattleEffectRegister(MagicFlashWhite);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x220, 0x221, 0x222);
            }
        } else if ((frame -= 35) < 25) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawSpinGlobe);
            }
            if (frame == 23) {
                BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
            }
        } else if ((frame -= 25) < 45) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnFallingGround);
                BattleEffectRegister(MagicDrawHoles);
                BattleEffectRegister(MagicWhitenSky);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x223, 0x224, 0x225);
            }
            if (frame == 10 && g_BattleHitTargetMask != 0) {
                MagicAnimationRegister(g_BattleHitTargetMask, 0, 2, (void (*)(s32, s32))MagicDropTarget);
            }
        } else if ((frame -= 45) < 50) {
            if (frame == 25) {
                MagicStartWhiteFade(15);
            }
            if (frame == 49) {
                for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                    if ((g_MagicTargets >> i) & 1) {
                        g_BattleModels[i].rootTrans.vy = g_MagicSavedHeights[i];
                    }
                }
                g_BattleStageFade = 0;
                g_BattleStageHideFlags &= ~STAGE_HIDE_GROUND;
            }
        } else {
            MagicFadeOutWhite(5);
            if (g_MagicTargets & ~g_BattleHitTargetMask) {
                for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                    if (((g_MagicTargets & ~g_BattleHitTargetMask) >> i) & 1) {
                        BattleQueueTargetImpact(i);
                    }
                }
            }
            g_BattleStageHideFlags = 0;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// Looks from the side of the caster at the middle of the targets.
void MagicStart(s32 targets, s32 caster) {
    SVECTOR center;
    s32 i;

    BattleSetLoadTimToVram(g_MagicTextures, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicAngles.vy = 0x800;
        g_MagicPlace.t[2] = center.vz + SUMMON_DISTANCE;
    } else {
        g_MagicPlace.t[2] = center.vz - SUMMON_DISTANCE;
    }
    RotMatrixYXZ(&g_MagicAngles, &g_MagicPlace);
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_MagicSavedHeights[i] = g_BattleModels[i].rootTrans.vy;
    }
    MagicResetSubFuncs300();
    BattleEffectRegister(MagicUpdateParticles);
    if (g_MagicTargets & ~g_BattleHitTargetMask) {
        g_MagicCameraVars[0] = 15;
    } else {
        g_MagicCameraVars[0] = 0;
    }
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicPlace, caster);
    BattleEffectRegister(MagicUpdateSequence);
    g_BattleStageHideFlags |= STAGE_HIDE_RAIN;
}
