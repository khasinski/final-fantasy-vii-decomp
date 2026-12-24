//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

enum {
    KNIGHT_FILE_SCENE = 0xB, // textures
    KNIGHT_FILE_FIRST = 0xC, // of the 13 knights
    KNIGHT_FILE_TEXTURES = 0x19,
};

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 sounds[3];
    s16 pad0A[11];
} KnightSequenceEffect;

extern KnightSequenceEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicPlaceAngle;
extern u_long g_MagicKnightFileA[];
extern u_long* g_MagicKnightFiles[2]; // one is shown while the other is loaded
extern s32 g_MagicKnightSlot;
extern u8 g_MagicTunnelPrims[2][0x5A00];
extern s32 g_MagicTunnelPage;
extern s16 g_MagicKnightsCamera[];

void MagicLoadKnightFile(s32 file, u_long* dest) {
    BattleEvent* event = BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);

    event->u.file = file;
    event->buffer = dest;
}

void MagicPlayDelayedSounds(void) {
    KnightSequenceEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == effect->startFrame) {
            BattleAkaoCommand(AKAO_PLAY_SLOT2, AKAO_PAN_CENTER, effect->sounds[0]);
            BattleAkaoCommand(AKAO_PLAY_SLOT1, AKAO_PAN_CENTER, effect->sounds[1]);
            if (effect->sounds[2] != 0) {
                BattleAkaoCommand(AKAO_PLAY_SLOT0, AKAO_PAN_CENTER, effect->sounds[2]);
            }
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

void MagicDelaySounds(s16 delay, s16 soundA, s16 soundB, s16 soundC) {
    KnightSequenceEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicPlayDelayedSounds)];

    effect->startFrame = delay;
    effect->sounds[0] = soundA;
    effect->sounds[1] = soundB;
    effect->sounds[2] = soundC;
}

// Starts the knight whose file has been loaded; the next one uses the other slot.
#define START_KNIGHT(update)                                                                                           \
    MagicStartKnight(                                                                                                  \
        (s32*)g_MagicKnightFiles[g_MagicKnightSlot], &g_MagicKnightModels[g_MagicKnightSlot], update                   \
    );                                                                                                                 \
    g_MagicKnightSlot ^= 1

#define LOAD_KNIGHT(number) MagicLoadKnightFile(KNIGHT_FILE_FIRST + (number)-1, g_MagicKnightFiles[g_MagicKnightSlot])

// All scenes in a row. Empty branches are pauses, some of them without a length.
void MagicUpdateKnights(void) {
    KnightSequenceEffect* effect;
    s32 frame;
    s32 i;
    s32 others;

    g_MagicTunnelDrawn = 0;
    g_MagicTunnelPrim = g_MagicTunnelPrims[g_MagicTunnelPage];
    g_MagicTunnelPage ^= 1;
    effect = CURRENT_EFFECT;
    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame >= 5) {
            if ((frame -= 5) < 20) {
                if (frame == 10) {
                    BattleEffectRegister(MagicUpdatePortal);
                    BattleEffectRegister(MagicSpawnDebris);
                    MagicAnimationRegister(g_MagicTargets, 0, 0, MagicSpawnFallingTarget);
                    others = g_MagicHiddenUnits & ~g_MagicTargets;
                    if (others != 0) {
                        MagicAnimationRegister(others, 0, 0, MagicSpawnFallingTarget);
                    }
                    MagicSpawnShake(50, 0, 10, 30);
                    BattleAkaoCommand(AKAO_PLAY_SLOT2, AKAO_PAN_CENTER, 0x2B1);
                    BattleAkaoCommand(AKAO_PLAY_SLOT1, AKAO_PAN_CENTER, 0x2B2);
                    BattleAkaoCommand(AKAO_PLAY_SLOT0, AKAO_PAN_CENTER, 0x2B3);
                }
            } else if ((frame -= 20) < 30) {
                if (frame == 0) {
                    BattleEffectRegister(MagicUpdatePillar);
                }
            } else if ((frame -= 30) < 30) {
                if (frame == 0) {
                    g_BattleStageTint.color.r = g_BattleStageTint.color.g = g_BattleStageTint.color.b = 0;
                    BattleFixedPointRampUpdateInit(0x1000, 30);
                }
                if (frame == 29) {
                    g_BattleStageHideFlags |= STAGE_HIDE_SCENE;
                    for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
                        if (!((g_MagicHiddenUnits >> i) & 1)) {
                            g_BattleModels[i].specialFlags |= BATTLE_MODEL_HIDDEN;
                        }
                    }
                }
                if (frame == 0) {
                    MagicLoadKnightFile(KNIGHT_FILE_SCENE, g_MagicKnightFileA);
                }
                if (frame == 28) {
                    BattleWaitCdrom();
                    BattleSetLoadTimToVram(g_MagicKnightFileA, 0, 0, 0);
                }
            } else if ((frame -= 30) < 25) {
                if (frame == 0) {
                    BattleEffectRegister(MagicStartTunnelA);
                    MagicDelaySounds(20, 0x2B4, 0x2B5, 0x2D2);
                }
                if (frame == 1) {
                    LOAD_KNIGHT(1);
                }
            } else if ((frame -= 25) >= 5) {
                if ((frame -= 5) < 5) {
                    if (frame == 0) {
                        START_KNIGHT(MagicUpdateFirstKnight);
                    }
                } else if ((frame -= 5) < 49) {
                    if (frame == 1) {
                        LOAD_KNIGHT(2);
                    }
                } else if ((frame -= 49) >= 0) {
                    if ((frame -= 0) < 32) {
                        if (frame == 0) {
                            START_KNIGHT(MagicUpdateKnight2);
                            MagicDelaySounds(20, 0x2B6, 0x2B7, 0);
                        }
                    } else if ((frame -= 32) < 27) {
                        if (frame == 0) {
                            BattleEffectRegister(MagicStartTunnelB);
                        }
                        if (frame == 1) {
                            LOAD_KNIGHT(3);
                        }
                    } else if ((frame -= 27) < 33) {
                        if (frame == 0) {
                            START_KNIGHT(MagicUpdateKnight3);
                            MagicDelaySounds(5, 0x2B8, 0x2B9, 0x2D3);
                        }
                    } else if ((frame -= 33) < 11) {
                        if (frame == 1) {
                            LOAD_KNIGHT(4);
                        }
                    } else if ((frame -= 11) < 34) {
                        if (frame == 0) {
                            START_KNIGHT(MagicUpdateKnight4);
                            MagicDelaySounds(35, 0x2BA, 0x2BB, 0);
                        }
                    } else if ((frame -= 34) < 30) {
                        if (frame == 0) {
                            BattleEffectRegister(MagicStartTunnelRays);
                        }
                        if (frame == 1) {
                            LOAD_KNIGHT(5);
                        }
                    } else if ((frame -= 30) >= 0) {
                        if ((frame -= 0) < 35) {
                            if (frame == 0) {
                                START_KNIGHT(MagicUpdateKnight5);
                                MagicDelaySounds(0, 0x2BC, 0x2BD, 0);
                            }
                        } else if ((frame -= 35) < 16) {
                            if (frame == 1) {
                                LOAD_KNIGHT(6);
                            }
                        } else if ((frame -= 16) < 5) {
                            if (frame == 0) {
                                START_KNIGHT(MagicUpdateKnight6);
                                MagicDelaySounds(0, 0x2BE, 0x2BF, 0);
                            }
                        } else if ((frame -= 5) < 37) {
                            if (frame == 0) {
                                BattleEffectRegister(MagicStartTunnelMist);
                            }
                            if (frame == 1) {
                                LOAD_KNIGHT(7);
                            }
                        } else if ((frame -= 37) < 6) {
                            if (frame == 0) {
                                START_KNIGHT(MagicUpdateKnight7);
                                MagicDelaySounds(0, 0x2C0, 0x2C1, 0x2D4);
                            }
                        } else if ((frame -= 6) < 58) {
                            if (frame == 1) {
                                LOAD_KNIGHT(8);
                            }
                        } else if ((frame -= 58) < 7) {
                            if (frame == 0) {
                                START_KNIGHT(MagicUpdateKnight8);
                                MagicDelaySounds(10, 0x2C2, 0x2C3, 0);
                            }
                        } else if ((frame -= 7) < 36) {
                            if (frame == 0) {
                                BattleEffectRegister(MagicStartTunnelPulse);
                            }
                            if (frame == 1) {
                                LOAD_KNIGHT(9);
                            }
                        } else if ((frame -= 36) < 8) {
                            if (frame == 0) {
                                START_KNIGHT(MagicUpdateKnight9);
                                MagicDelaySounds(0, 0x2C4, 0x2C5, 0);
                            }
                        } else if ((frame -= 8) < 108) {
                            if (frame == 1) {
                                LOAD_KNIGHT(10);
                            }
                            if (frame == 0) {
                                BattleEffectRegister(MagicStartTunnelCore);
                            }
                        } else if ((frame -= 108) >= 0) {
                            if ((frame -= 0) < 9) {
                                if (frame == 0) {
                                    START_KNIGHT(MagicUpdateKnight10);
                                    MagicDelaySounds(15, 0x2C6, 0x2C7, 0);
                                }
                            } else if ((frame -= 9) < 57) {
                                if (frame == 1) {
                                    LOAD_KNIGHT(11);
                                }
                                if (frame == 0) {
                                    BattleEffectRegister(MagicStartOutwardRays);
                                }
                            } else if ((frame -= 57) >= 0) {
                                if ((frame -= 0) < 10) {
                                    if (frame == 0) {
                                        START_KNIGHT(MagicUpdateKnight11);
                                        MagicDelaySounds(20, 0x2C8, 0x2C9, 0);
                                    }
                                } else if ((frame -= 10) < 51) {
                                    if (frame == 1) {
                                        LOAD_KNIGHT(12);
                                    }
                                } else if ((frame -= 51) >= 0) {
                                    if ((frame -= 0) < 11) {
                                        if (frame == 0) {
                                            START_KNIGHT(MagicUpdateKnight12);
                                            MagicDelaySounds(30, 0x2CA, 0x2CB, 0);
                                        }
                                    } else if ((frame -= 11) >= 60) {
                                        if ((frame -= 60) < 15) {
                                            if (frame == 0) {
                                                BattleAkaoCommand(AKAO_PLAY_SLOT2, AKAO_PAN_CENTER, 0x2CC);
                                                BattleAkaoCommand(AKAO_PLAY_SLOT1, AKAO_PAN_CENTER, 0x2CD);
                                                BattleAkaoCommand(AKAO_PLAY_SLOT0, AKAO_PAN_CENTER, 0x2CE);
                                            }
                                        } else if ((frame -= 15) >= 15) {
                                            if ((frame -= 15) < 15) {
                                                if (frame == 1) {
                                                    LOAD_KNIGHT(13);
                                                }
                                            } else if ((frame -= 15) < 48) {
                                                if (frame == 0) {
                                                    START_KNIGHT(MagicUpdateArthur);
                                                    MagicDelaySounds(5, 0x2CF, 0x2D0, 0x2D1);
                                                }
                                            } else if ((frame -= 48) >= 18 && (frame -= 18) >= 54 && (frame -= 54) >= 10 && (frame -= 10) >= 5 && (frame -= 5) >= 5 && (frame -= 5) >= 5) {
                                                if ((frame -= 5) < 10) {
                                                    if (frame == 0) {
                                                        g_BattleStageTint.level = 0;
                                                        g_BattleStageHideFlags &= ~STAGE_HIDE_SCENE;
                                                        for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
                                                            if (!((g_MagicHiddenUnits >> i) & 1)) {
                                                                g_BattleModels[i].specialFlags =
                                                                    (g_BattleModels[i].specialFlags & ~BATTLE_MODEL_HIDDEN) |
                                                                    (g_MagicSavedFlags[i] & BATTLE_MODEL_HIDDEN);
                                                            }
                                                        }
                                                        BattleEffectRegister(MagicDrawShatter);
                                                    }
                                                } else if ((frame -= 10) >= 10 && (frame -= 10) >= 10) {
                                                    if ((frame -= 10) < 45) {
                                                        if (frame == 10) {
                                                            BattleAkaoCommand(AKAO_PLAY_SLOT2, AKAO_PAN_CENTER, 0x2D8);
                                                        }
                                                    } else if ((frame -= 45) < 15) {
                                                        if (frame == 1) {
                                                            MagicLoadKnightFile(KNIGHT_FILE_TEXTURES, g_MagicKnightFileA);
                                                        }
                                                        if (frame == 13) {
                                                            BattleWaitCdrom();
                                                            BattleSetLoadTimToVram(g_MagicKnightFileA, 0, 0, 0);
                                                        }
                                                    } else {
                                                        BattleDetachedRegister(BattleFadeInAfterSummon);
                                                        g_BattleStageHideFlags = 0;
                                                        effect->startFrame = EFFECT_DONE;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        effect->frame++;
    }
}

// Units at the place of a target are hidden and shown together with it.
void MagicStart(s16 targets, s32 caster) {
    SVECTOR center;
    s32 i;
    s32 j;

    BattleSetLoadTimToVram(&g_MagicKnightFileA[g_MagicKnightFileA[1]], 0, 0, 0);
    BattleEnqueueLoadImage((RECT*)&g_MagicKnightFileA[g_MagicKnightFileA[2]],
                           &g_MagicKnightFileA[g_MagicKnightFileA[2] + 2]);
    BattleEnqueueLoadImage((RECT*)&g_MagicKnightFileA[g_MagicKnightFileA[3]],
                           &g_MagicKnightFileA[g_MagicKnightFileA[3] + 2]);
    BattleEnqueueLoadImage((RECT*)&g_MagicKnightFileA[g_MagicKnightFileA[4]],
                           &g_MagicKnightFileA[g_MagicKnightFileA[4] + 2]);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicPlaceAngle.vy = 0x800;
    }
    RotMatrixYXZ(&g_MagicPlaceAngle, &g_MagicPlace);
    g_MagicPlace.t[2] = center.vz;
    g_MagicHiddenUnits = g_MagicTargets;
    g_MagicFollowers = 0;
    for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
        g_MagicSavedFlags[i] = g_BattleModels[i].specialFlags;
        if (((g_MagicTargets >> i) & 1) && !((g_MagicFollowers >> i) & 1)) {
            for (j = START_ENEMY; j < NUM_BATTLE_ACTOR; j++) {
                if (i != j && g_BattleModels[i].rootTrans.vx == g_BattleModels[j].rootTrans.vx &&
                    g_BattleModels[i].rootTrans.vz == g_BattleModels[j].rootTrans.vz) {
                    g_MagicLeaders[j] = i;
                    g_MagicHiddenUnits |= 1 << j;
                    g_MagicFollowers |= 1 << j;
                }
            }
        }
    }
    BattleEffectRegister(MagicUpdateKnights);
    MagicSpawnCamera(g_MagicKnightsCamera, &g_MagicPlace, caster);
    g_BattleStageHideFlags |= STAGE_HIDE_RAIN;
    // Left from a debugging print.
    ((void (*)())SysNop)(&g_BattleModels[4].rootTrans, &g_BattleModels[5].rootTrans);
}
