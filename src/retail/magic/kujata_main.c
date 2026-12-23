//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

#define ALL_ENEMIES 0x3F0 // the bits of the actors 4 to 9

#define KUJATA_ACTOR 3 // the model of the summon

typedef union {
    EffectModelStartEvent start;
    LoadFileEvent load;
} KujataEvent;

// The whole summon, one act after another.
void MagicUpdateAttack(void) {
    KujataEffect* slot = CURRENT_EFFECT;
    KujataEffect* child;
    KujataEvent* event;
    s32* parts;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame < 5) {
            if (frame == 0) {
                g_BattleStageFarColor.r = 0x40;
                g_BattleStageFarColor.g = 0x40;
                g_BattleStageFarColor.b = 0;
                BattleFixedPointRampUpdateInit(0xA00, 5);
                BattleEffectRegister(MagicUpdateRamp);
            }
        } else if ((frame -= 5) < 10) {
            if (frame == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnMeteors)];
                child->state = 10; // how many
                BattleEffectRegister(MagicGatherCrystal);
                BattleEffectRegister(MagicSpawnFlashStars);
            }
            if (frame == 5) {
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x26F, 0x270, 0x271);
            }
        } else if ((frame -= 10) < 35) {
            if (frame == 0) {
                BattleEffectRegister(MagicCalcShardBurst);
            }
        } else if ((frame -= 35) < 30) {
            if (frame == 15) {
                MagicStartColorLerp(&g_MagicStageColors[0], 5);
                BattleEffectRegister(MagicDrawCrystal);
            }
        } else if ((frame -= 30) < 20) {
            if (frame == 10) {
                BattleEffectRegister(MagicSpawnIceShards);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x272, 0x273, 0x274);
            }
            if (frame == 15) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIceBurst)];
                child->pos.vx = 0;
                child->pos.vy = -1000;
                child->pos.vz = 0;
            }
        } else if ((frame -= 20) < 20) {
        } else if ((frame -= 20) < 15) {
            if (frame == 0) {
                MagicStartColorLerp(&g_MagicStageColors[1], 5);
                BattleEffectRegister(MagicDrawIceRing);
            }
        } else if ((frame -= 15) < 30) {
            if (frame == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWhirl)];
                child->pos.vx = child->pos.vy = child->pos.vz = 0;
                child->rot.vx = child->rot.vy = child->rot.vz = 0;
                BattleEffectRegister(MagicSpawnPillars);
                BattleEffectRegister(MagicSpawnBoltFlashes);
            }
        } else if ((frame -= 30) < 25) {
            if (frame == 0) {
                MagicStartColorLerp(&g_MagicStageColors[2], 5);
                MagicResetSmoke();
                BattleEffectRegister(MagicSpawnFlames);
            }
            if (frame == 1) {
                BattleEffectRegister(MagicDrawSmoke);
            }
            if (frame == 0) {
                event = (KujataEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
                event->load.file = 4;
                event->load.buffer = g_MagicTimData;
            }
            if (frame == 15) {
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x275, 0x276, 0x277);
            }
        } else if ((frame -= 25) < 25) {
            if (frame == 24) {
                // The file begins with the offsets of its parts in words.
                BattleWaitCdrom();
                parts = (s32*)g_MagicTimData;
                for (i = 1; i < 3; i++) {
                    BattleSetLoadTimToVram(&g_MagicTimData[parts[i] * 4], 0, 0, 0);
                }
            }
        } else if ((frame -= 25) < 15) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawSphere);
                BattleEffectRegister(MagicSpawnBolts);
            }
            if (frame == 14) {
                event = (KujataEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
                SetRotMatrix(&g_MagicPlace);
                SetTransMatrix(&g_MagicPlace);
                RotTrans(&g_MagicBodyStart, &g_MagicBodyStartWork->pos, &g_MagicBodyStartWork->flag);
                event->start.Pos.vx = g_MagicBodyStartWork->pos.vx;
                event->start.Pos.vy = g_MagicBodyStartWork->pos.vy;
                event->start.Pos.vz = g_MagicBodyStartWork->pos.vz;
                event->start.RotY = g_MagicPlaceAngle.vy + 0x800;
                g_BattleModels[KUJATA_ACTOR].scale = 0xD00;
            }
        } else if ((frame -= 15) < 30) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawBody);
                BattleFixedPointRampUpdateInit(0, 10);
            }
        } else if ((frame -= 30) < 45) {
            if (frame == 0) {
                BattleEffectRegister(MagicUpdateWave);
                MagicAnimationRegister(ALL_ENEMIES, 0, 0, MagicStartFloatOnWave);
            }
            if (frame == 8) {
                MagicSpawnShake(120, 0, 20, 10);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x278, 0x279, 0x27A);
            }
        }

        // The original has no `else` here; only the frames after the last act get to 0 and more.
        frame -= 45;
        if (frame < 30) {
            if (frame == 0) {
                for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                    if ((g_MagicTargetMask >> i) & 1) {
                        BattleQueueTargetImpact(i);
                    }
                }
            }
            if (frame == 28) {
                BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
            }
        } else {
            g_BattleStageHideFlags = 0;
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
