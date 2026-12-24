//! PSYQ=3.3 CC1=2.6.3
#include "vahamut.h"

#define SUMMON_DISTANCE 10000 // from the dragon to the middle of the targets

extern SVECTOR g_MagicPlaceAngle;
extern SVECTOR g_MagicSummonPos;
extern SVECTOR* g_MagicSummonWork;
extern s32 g_MagicTargets;
extern s16 g_MagicPathA[];
extern s16 g_MagicPathB[];

// The whole attack, one act after another
void MagicUpdateScene(void) {
    VahamutEffect* effect = CURRENT_EFFECT;
    VahamutEffect* wave; // also the beam
    VahamutEffect* child;
    BattleEvent* event;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 10) {
            if (frame == 0) {
                g_BattleStageTint.color.r = g_BattleStageTint.color.g = g_BattleStageTint.color.b = 0;
                BattleFixedPointRampUpdateInit(0x1000, 5);
            }
            if (frame == 9) {
                g_BattleStageHideFlags |= STAGE_HIDE_SCENE;
            }
        } else if ((frame -= 10) < 45) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnClouds);
                BattleEffectRegister(MagicDrawSky);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x27C, 0x27D, 0x27E);
            }
        } else if ((frame -= 45) >= 30) {
            if ((frame -= 30) < 10) {
                if (frame == 0) {
                    BattleEffectRegister(MagicDrawPillar);
                }
            } else if ((frame -= 10) < 60) {
                if (frame == 50) {
                    BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x27F, 0x280, 0x281);
                }
            } else if ((frame -= 60) < 55) {
                if (frame == 0) {
                    event = BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
                    event->u.file = 0;
                    event->buffer = g_MagicTexture;
                }
                if (frame == 54) {
                    BattleWaitCdrom();
                    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
                }
                if (frame == 0) {
                    g_BattleStageHideFlags &= ~STAGE_HIDE_SCENE;
                    BattleFixedPointRampUpdateInit(0x800, 55);
                    g_BattleStageTint.color.r = 0;
                    g_BattleStageTint.color.g = 0;
                    g_BattleStageTint.color.b = 0;
                }
            } else if ((frame -= 55) >= 35) {
                if ((frame -= 35) < 40) {
                    if (frame == 10) {
                        BattleEffectRegister(MagicDrawCharge);
                    }
                    if (frame == 5) {
                        BattleEffectRegister(MagicSpawnChargeLines);
                    }
                    if (frame == 10) {
                        BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x282, 0x283, 0x284);
                    }
                } else if ((frame -= 40) < 5) {
                    if (frame == 0) {
                        wave = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
                        wave->rot.vx = wave->rot.vy = wave->rot.vz = 0;
                    }
                } else if ((frame -= 5) >= 15 && (frame -= 15) >= 10) {
                    if ((frame -= 10) < 15) {
                        if (frame == 0) {
                            BattleEffectRegister(MagicSpawnBlasts);
                            MagicSpawnShake(100, 0, 15, 30);
                        }
                        if (frame < 10 && !(frame & 1)) {
                            wave = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
                            wave->pos.vx = rand() % 6000 - 3000;
                            wave->pos.vy = rand() % 5000 - 5000;
                            wave->pos.vz = rand() % 6000 + 7000;
                            wave->rot.vx = rand() & 0xFFF;
                            wave->rot.vy = rand() & 0xFFF;
                            wave->rot.vz = rand() & 0xFFF;
                            wave->scale = wave->growth = rand() % 0x80 + 0x100;
                            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
                            child->pos = wave->pos;
                            child->rot = wave->rot;
                            child->scale = child->growth = rand() % 0x200 + 0x400;
                            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
                            child->pos = wave->pos;
                            child->scale = 0x1000;
                        }
                        if (frame == 0) {
                            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x285, 0x286, 0x287);
                        }
                    } else if ((frame -= 15) < 30) {
                        if (frame == 0) {
                            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                                if ((g_MagicTargets >> i) & 1) {
                                    BattleQueueTargetImpact(i);
                                }
                            }
                        }
                    } else {
                        BattleFixedPointRampUpdateInit(0, 5);
                        g_BattleStageHideFlags = 0;
                        effect->startFrame = EFFECT_DONE;
                    }
                }
            }
        }
        effect->frame++;
    }
}

// The dragon comes down, rises a little and stays until it leaves.
void MagicMoveSummon(void) {
    VahamutEffect* effect = CURRENT_EFFECT;
    BattleModel* model = &g_BattleModels[EFFECT_MODEL_SLOT];
    BattleEvent* event;
    s32 frame;
    s32 t;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame >= 84) {
            if ((frame -= 84) < 60) {
                if (frame == 0) {
                    event = BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
                    ApplyMatrixSV(&g_MagicPlace, &g_MagicSummonPos, g_MagicSummonWork);
                    event->pos.vx = g_MagicSummonWork->vx + g_MagicPlace.t[0];
                    event->pos.vy = g_MagicSummonWork->vy + g_MagicPlace.t[1];
                    event->pos.vz = g_MagicSummonWork->vz + g_MagicPlace.t[2];
                    event->u.rotY = g_MagicPlaceAngle.vy + 0x800;
                    g_BattleModels[EFFECT_MODEL_SLOT].scale = 0xC00;
                }
                t = MagicEaseCamera((frame << 12) / 60, 0x280);
                g_MagicSummonPos.vy = (t * 23500 >> 12) - 27500;
            } else if ((frame -= 60) < 65) {
                t = MagicEaseCamera((frame << 12) / 65, -0x1FF);
                g_MagicSummonPos.vy = (t * -3000 >> 12) - 4000;
            } else if ((frame -= 65) < 105) {
                if (frame == 0) {
                    g_MagicSummonPos.vy = -7000;
                }
                if (frame == 104) {
                    BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
                    effect->startFrame = EFFECT_DONE;
                }
            }
        }
        ApplyMatrixSV(&g_MagicPlace, &g_MagicSummonPos, g_MagicSummonWork);
        model->rootTrans.vx = g_MagicSummonWork->vx + g_MagicPlace.t[0];
        model->rootTrans.vy = g_MagicSummonWork->vy + g_MagicPlace.t[1];
        model->rootTrans.vz = g_MagicSummonWork->vz + g_MagicPlace.t[2];
        effect->frame++;
    }
}

// Places the scene 10000 before the middle of the targets, on the side of the caster.
void MagicStart(s32 targets, s32 caster) {
    SVECTOR center;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicPlace.t[2] = center.vz + SUMMON_DISTANCE;
        g_MagicPlaceAngle.vy = 0x800;
    } else {
        g_MagicPlace.t[2] = center.vz - SUMMON_DISTANCE;
    }
    RotMatrixYXZ(&g_MagicPlaceAngle, &g_MagicPlace);
    BattleEffectRegister(MagicMoveSummon);
    BattleEffectRegister(MagicUpdateScene);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicPathA, &g_MagicPlace, caster);
    } else {
        MagicSpawnCamera(g_MagicPathB, &g_MagicPlace, caster);
    }
    g_BattleStageHideFlags |= STAGE_HIDE_RAIN;
}
