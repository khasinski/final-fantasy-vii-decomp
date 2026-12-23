//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

#define SUMMON 3
#define FIRST_ENEMY 4
#define ACTORS 10

// Files of this effect that are loaded over the first one while it runs.
#define VAHAMUT0_FILE_PLANETS 7
#define VAHAMUT0_FILE_FACE 8
#define VAHAMUT0_FILE_FLASH 9
#define VAHAMUT0_FILE_BLAST 10

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR rotA;
    SVECTOR rotB;
    s16 pad14[6];
} Vahamut0SequenceEffect;

typedef struct {
    s16 pad00[6];
    void* buffer;
    s16 file;
} LoadFileEvent;

extern Vahamut0SequenceEffect g_BattleEffectSlots[];
extern MATRIX g_MagicPlace;
extern SVECTOR g_MagicPlaceAngle;
extern SVECTOR g_MagicSummonPos;
extern Vahamut0TurnWork* g_MagicSummonWork;
extern Vahamut0TurnWork* g_MagicTurnWork;
extern s32 g_MagicTargets;
extern u8 g_MagicSavedFlags[ACTORS];
extern s16 g_MagicCameraPath[];
extern u8 g_BattleStageHideFlags;

void BattleWaitCdrom(void);
void BattleEnqueueLoadImage(RECT* rect, u_long* image);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
void MagicClearSubEffects(void);
void MagicUpdateSubEffects(void);
void MagicDrawClouds(void);
void MagicDrawSkyModel(void);
void MagicDrawStars(void);
void MagicSpawnPlanets(void);
void MagicSpawnBeams(void);
void MagicDrawFlareCore(void);
void MagicSpawnVahamutRings(void);
void MagicDrawMouthGlow(void);
void MagicSpawnVahamutSparks(void);
void MagicDrawBeamShaft(void);
void MagicDrawShock(void);
void MagicDrawShockGlow(void);
void MagicDrawFace(void);
void MagicDrawBgFlash(void);
void MagicDrawGleam(void);
void MagicVahamut0GlobeTick(void);
void MagicDrawColumn(void);
void MagicSpawnSmoke(void);
void MagicDrawHitFlash(void);
void MagicDrawDome(void);
void MagicVahamut0WaveDraw(void);
void MagicSpawnWaveRings(void);
void MagicSpawnRays(void);

// Turns the space scene around the camera while Bahamut flies up.
void MagicTurnSpace(s32 frame) {
    s32 t;

    if (frame < 45) {
        t = MagicEaseZero((frame << 12) / 45, -0x1FF);
        g_MagicTurnWork->angles.vx = 0;
        g_MagicTurnWork->angles.vy = (t * 0x400) >> 12;
        g_MagicTurnWork->angles.vz = 0;
    } else if ((frame -= 45) < 45) {
        t = MagicEaseZero((frame << 12) / 45, 0x2FF);
        g_MagicTurnWork->angles.vx = 0;
        g_MagicTurnWork->angles.vy = ((t * 0x400) >> 12) + 0x400;
        g_MagicTurnWork->angles.vz = (t * 0x200) >> 12;
    } else if ((frame -= 45) < 45) {
        t = MagicEaseZero((frame << 12) / 45, -0x3FF);
        g_MagicTurnWork->angles.vx = (t * 0x600) >> 12;
        g_MagicTurnWork->angles.vy = ((t * 0x400) >> 12) + 0x800;
        g_MagicTurnWork->angles.vz = (-(t * 0x300) >> 12) + 0x200;
    } else {
        frame -= 45;
        t = MagicEaseZero((frame << 12) / 45, 0x2FF);
        g_MagicTurnWork->angles.vx = (-(t * 0x600) >> 12) + 0x600;
        g_MagicTurnWork->angles.vy = ((t * 0x400) >> 12) + 0xC00;
        g_MagicTurnWork->angles.vz = ((t * 0x100) >> 12) - 0x100;
    }
    // Only the turn around the vertical axis is left.
    g_MagicTurnWork->angles.vx = g_MagicTurnWork->angles.vz = 0;
    RotMatrixYXZ(&g_MagicTurnWork->angles, &g_MagicTurnWork->mat);
    g_MagicTurnWork->mat.t[0] = g_MagicTurnWork->mat.t[1] = g_MagicTurnWork->mat.t[2] = 0;
    CompMatrix(&g_MagicTurnWork->mat, &g_MagicView, &g_MagicView);
}

// The whole summon, one act after another. Each file is asked for while the act before runs.
void MagicUpdateSequence(void) {
    Vahamut0SequenceEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut0SequenceEffect* child;
    LoadFileEvent* event;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame < 5) {
            // not yet
        } else if ((frame -= 5) < 30) {
            if (frame == 0) {
                event = (LoadFileEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
                event->file = VAHAMUT0_FILE_PLANETS;
                event->buffer = g_MagicFile;
            }
            if (frame == 28) {
                BattleWaitCdrom();
                BattleEnqueueLoadImage((RECT*)&g_MagicFile[g_MagicFile[1]], &g_MagicFile[g_MagicFile[1] + 2]);
                BattleEnqueueLoadImage((RECT*)&g_MagicFile[g_MagicFile[2]], &g_MagicFile[g_MagicFile[2] + 2]);
                BattleEnqueueLoadImage((RECT*)&g_MagicFile[g_MagicFile[3]], &g_MagicFile[g_MagicFile[3] + 2]);
            }
            if (frame == 0) {
                BattleFixedPointRampInit(25);
            }
            if (frame == 29) {
                g_BattleStageHideFlags |= 7;
                for (i = FIRST_ENEMY; i < ACTORS; i++) {
                    g_MagicSavedFlags[i] = g_BattleModels[i].specialFlags;
                    g_BattleModels[i].specialFlags |= 2;
                }
            }
            if (frame == 0) {
                BattleAkaoCommand(0x22, 0x40, 0x2A2, 0x2A3, 0x2A4);
            }
        } else if ((frame -= 30) < 20) {
            if (frame == 5) {
                BattleFixedPointRampReconfigure(15);
            }
            if (frame == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClouds)];
                child->rotA.vx = child->rotA.vy = child->rotA.vz = 0;
                child->rotB.vx = child->rotB.vy = child->rotB.vz = 0;
                BattleEffectRegister(MagicDrawSkyModel);
                BattleEffectRegister(MagicDrawStars);
            }
        } else if ((frame -= 20) < 180) {
            MagicTurnSpace(frame);
        } else if ((frame -= 180) < 30) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnPlanets);
            }
            if (frame == 5) {
                BattleAkaoCommand(0x22, 0x40, 0x2A5, 0x2A6, 0x2A7);
            }
        } else if ((frame -= 30) < 15) {
            // Nothing new starts in the next seven acts, only their lengths count.
        } else if ((frame -= 15) < 10) {
        } else if ((frame -= 10) < 15) {
        } else if ((frame -= 15) < 20) {
        } else if ((frame -= 20) < 20) {
        } else if ((frame -= 20) < 20) {
        } else if ((frame -= 20) < 30) {
        } else if ((frame -= 30) < 30) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnBeams);
                BattleEffectRegister(MagicDrawFlareCore);
            }
        } else if ((frame -= 30) < 15) {
        } else if ((frame -= 15) < 90) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnVahamutRings);
                BattleEffectRegister(MagicDrawMouthGlow);
                BattleEffectRegister(MagicSpawnVahamutSparks);
            }
            if (frame == 75) {
                BattleEffectRegister(MagicDrawBeamShaft);
            }
            if (frame == 0) {
                BattleAkaoCommand(0x22, 0x40, 0x2A8, 0x2A9, 0x2AA);
            }
        } else if ((frame -= 90) < 55) {
            if (frame == 15) {
                BattleEffectRegister(MagicDrawShock);
                BattleEffectRegister(MagicDrawShockGlow);
            }
            if (frame == 35) {
                event = (LoadFileEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
                event->file = VAHAMUT0_FILE_FACE;
                event->buffer = g_MagicFaceFile;
            }
            if (frame == 46) {
                BattleFixedPointRampInit(6);
            }
            if (frame == 52) {
                BattleWaitCdrom();
                BattleSetLoadTimToVram(FILE_PART(g_MagicFaceFile, 1), 0, 0, 0);
            }
        } else if ((frame -= 55) < 70) {
            if (frame == 0) {
                event = (LoadFileEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
                event->file = VAHAMUT0_FILE_FLASH;
                event->buffer = g_MagicFile;
                BattleFixedPointRampReconfigure(6);
                BattleEffectRegister(MagicDrawFace);
                BattleEffectRegister(MagicDrawBgFlash);
                BattleEffectRegister(MagicDrawGleam);
            }
            if (frame == 25) {
                BattleEffectRegister(MagicVahamut0GlobeTick);
            }
            if (frame == 55) {
                BattleWaitCdrom();
                BattleSetLoadTimToVram(FILE_PART(g_MagicFile, 1), 0, 0, 0);
            }
            if (frame == 57) {
                event = (LoadFileEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
                event->file = VAHAMUT0_FILE_BLAST;
                event->buffer = g_MagicFile;
            }
            if (frame == 10) {
                BattleAkaoCommand(0x22, 0x40, 0x2AB, 0x2AC, 0x2AD);
            }
        } else if ((frame -= 70) < 10) {
            if (frame == 0) {
                g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
                g_BattleStageFade = 0;
                g_BattleStageHideFlags &= 0xF8;
                BattleFixedPointRampUpdateInit(0x1000, 10);
                for (i = FIRST_ENEMY; i < ACTORS; i++) {
                    g_BattleModels[i].specialFlags = g_MagicSavedFlags[i];
                }
            }
            if (frame == 0) {
                BattleWaitCdrom();
                BattleSetLoadTimToVram(FILE_PART(g_MagicFile, 5), 0, 0, 0);
            }
            if (frame == 9) {
                g_BattleStageHideFlags |= 7;
            }
        } else if ((frame -= 10) < 90) {
            if (frame == 0) {
                g_MagicSubSlots = (Vahamut0SubSlot*)FILE_PART(g_MagicFile, 5);
                MagicClearSubEffects();
                BattleEffectRegister(MagicDrawColumn);
                BattleEffectRegister(MagicSpawnSmoke);
                BattleEffectRegister(MagicUpdateSubEffects);
            }
            if (frame == 1) {
                BattleEffectRegister(MagicDrawHitFlash);
                BattleEffectRegister(MagicDrawDome);
                BattleEffectRegister(MagicVahamut0WaveDraw);
                BattleEffectRegister(MagicSpawnWaveRings);
                BattleEffectRegister(MagicSpawnRays);
            }
            if (frame == 60) {
                BattleFixedPointRampInit(15);
            }
            if (frame == 0) {
                BattleAkaoCommand(0x22, 0x40, 0x2AE, 0x2AF, 0x2B0);
            }
        } else {
            BattleFixedPointRampReconfigure(15);
            g_BattleStageFade = 0;
            g_BattleStageHideFlags &= 0xF8;
            for (i = 0; i < ACTORS; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
            g_BattleStageHideFlags = 0;
            slot->state = -1;
        }
        slot->frame++;
    }
}

// How far the model goes in one frame, seen from itself.
#define SUMMON_STEP_X 40
#define SUMMON_STEP_Y -200
#define SUMMON_STEP_Z -360

// Bahamut flies away in a curve, waits above the clouds for the shot and is seen once more.
void MagicMoveSummon(void) {
    Vahamut0SequenceEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleModel* model = &g_BattleModels[SUMMON];
    EffectModelStartEvent* event;
    s32 frame;
    s32 flight;
    s32 t;

    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame < 264) {
            // not there yet
        } else if ((frame -= 264) < 25) {
            if (frame == 0) {
                event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
                ApplyMatrixSV(&g_MagicPlace, &g_MagicSummonPos, &g_MagicSummonWork->angles);
                event->Pos.vx = g_MagicSummonWork->angles.vx + g_MagicPlace.t[0];
                event->Pos.vy = g_MagicSummonWork->angles.vy + g_MagicPlace.t[1];
                event->Pos.vz = g_MagicSummonWork->angles.vz + g_MagicPlace.t[2];
                event->RotY = g_MagicPlaceAngle.vy;
                g_BattleModels[SUMMON].scale = 0x10;
            }
            g_MagicSummonWork->angles.vx = g_MagicSummonWork->angles.vz = 0;
            g_MagicSummonWork->angles.vy = 0x1000;
            if (frame >= 2) {
                RotMatrixYXZ(&g_MagicSummonWork->angles, &g_MagicSummonWork->mat);
                g_MagicSummonWork->angles.vx = SUMMON_STEP_X;
                g_MagicSummonWork->angles.vy = SUMMON_STEP_Y;
                g_MagicSummonWork->angles.vz = SUMMON_STEP_Z;
                ApplyMatrixSV(&g_MagicSummonWork->mat, &g_MagicSummonWork->angles, &g_MagicSummonWork->angles);
                g_MagicSummonPos.vx += g_MagicSummonWork->angles.vx;
                g_MagicSummonPos.vy += g_MagicSummonWork->angles.vy;
                g_MagicSummonPos.vz += g_MagicSummonWork->angles.vz;
            }
            t = (frame << 12) / 25;
            g_BattleModels[SUMMON].scale = ((t * 0x1F0) >> 12) + 0x10;
        } else if ((frame -= 25) < 55) {
            flight = frame;
            if (frame == 0) {
                g_BattleModels[SUMMON].scale = 0x200;
            }
            if (frame < 15) {
                MagicEaseZero((frame << 12) / 15, -0x1FF);
            } else if ((frame -= 15) < 20) {
                t = (frame << 12) / 20;
                g_BattleModels[SUMMON].rootRot.vy = g_MagicPlaceAngle.vy + (-(t * 0x800) >> 12);
            } else {
                frame -= 20;
                MagicEaseZero((frame << 12) / 20, 0x1FF);
                g_BattleModels[SUMMON].rootRot.vy = g_MagicPlaceAngle.vy - 0x800;
            }
            g_MagicSummonWork->angles.vx = g_MagicSummonWork->angles.vz = 0;
            g_MagicSummonWork->angles.vy = model->rootRot.vy - g_MagicPlaceAngle.vy;
            RotMatrixYXZ(&g_MagicSummonWork->angles, &g_MagicSummonWork->mat);
            g_MagicSummonWork->angles.vx = SUMMON_STEP_X;
            g_MagicSummonWork->angles.vy = SUMMON_STEP_Y;
            g_MagicSummonWork->angles.vz = SUMMON_STEP_Z;
            ApplyMatrixSV(&g_MagicSummonWork->mat, &g_MagicSummonWork->angles, &g_MagicSummonWork->angles);
            t = 0x1000 - MagicEaseZero((flight << 12) / 55, 0x2C0);
            g_MagicSummonPos.vx += (g_MagicSummonWork->angles.vx * t) >> 12;
            g_MagicSummonPos.vy += (g_MagicSummonWork->angles.vy * t) >> 12;
            g_MagicSummonPos.vz += (g_MagicSummonWork->angles.vz * t) >> 12;
        } else if ((frame -= 55) < 50) {
            if (frame == 0) {
                g_MagicSummonPos.vx = 0;
                g_MagicSummonPos.vy = -9750;
                g_MagicSummonPos.vz = -10500;
                g_BattleModels[SUMMON].scale = 0x1000;
            }
        } else if ((frame -= 50) < 120) {
            if (frame == 0) {
                g_BattleModels[SUMMON].colorR = 0xFF;
                g_BattleModels[SUMMON].colorG = 0xFF;
                g_BattleModels[SUMMON].colorB = 0xFF;
                g_BattleModels[SUMMON].scale = 0x200;
            }
            g_BattleModels[SUMMON].blendAlpha = (((rsin((frame << 12) / 8) + 0x1000) / 2) * 0x400) >> 12;
            if (frame == 45) {
                g_BattleModels[SUMMON].scale = 0x1000;
            }
        } else if ((frame -= 120) < 15) {
            if (frame == 0) {
                g_BattleModels[SUMMON].blendAlpha = 0;
            }
        } else if ((frame -= 15) < 35) {
            if (frame == 0) {
                g_MagicSummonPos.vx = 0;
                g_MagicSummonPos.vy = -10050;
                g_MagicSummonPos.vz = -10650;
                g_BattleModels[SUMMON].rootRot.vx = 0x180;
                g_BattleModels[SUMMON].scale = 0x200;
            }
            if (frame == 34) {
                BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
                slot->state = -1;
            }
        }
        ApplyMatrixSV(&g_MagicPlace, &g_MagicSummonPos, &g_MagicSummonWork->angles);
        model->rootTrans.vx = g_MagicSummonWork->angles.vx + g_MagicPlace.t[0];
        model->rootTrans.vy = g_MagicSummonWork->angles.vy + g_MagicPlace.t[1];
        model->rootTrans.vz = g_MagicSummonWork->angles.vz + g_MagicPlace.t[2];
        slot->frame++;
    }
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR center;

    BattleSetLoadTimToVram(g_MagicFile, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicPlaceAngle.vy = 0x800;
    }
    RotMatrixYXZ(&g_MagicPlaceAngle, &g_MagicPlace);
    g_MagicPlace.t[2] = center.vz;
    BattleEffectRegister(MagicUpdateSequence);
    BattleEffectRegister(MagicMoveSummon);
    rand();
    MagicSpawnCamera(g_MagicCameraPath, &g_MagicPlace, caster);
    g_BattleStageHideFlags |= 8;
}
