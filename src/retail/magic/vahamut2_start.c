//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

#define SUMMON 3
#define DRAGON_FILE_SKY 5
#define DRAGON_FILE_BEAM 6

typedef struct {
    s16 pad0[6];
    u_long* buffer;
    s16 file;
} LoadFileEvent;

extern u8 g_BattleStageHideFlags;
extern SVECTOR g_MagicPlaceAngle;
extern u8 g_MagicSavedFlags[NUM_BATTLE_ACTOR];
extern s32 g_MagicTargetsHidden;
extern SVECTOR g_MagicSummonPos;
extern BattleModel* g_MagicSummonModel;
extern SVECTOR* g_MagicSummonWork;
extern u_long g_MagicTextures[];
extern s16 g_MagicPathA[];
extern s16 g_MagicPathB[];

void BattleWaitCdrom(void);
void MagicSpawnShake(s32 amplitude, s32 delay, s32 frames, s32 mode);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
void MagicDrawGroundWave(void);

void MagicStartFighter(s32 actor);
void MagicSpawnSmoke(void);
void MagicDrawGround(void);
void MagicSpawnDust(void);
void MagicSpawnRocks(void);
void MagicDrawFlareDome(void);
void MagicDrawFlareOverlay(void);
void MagicDrawFlares(void);
void MagicSpawnShafts(void);
void MagicDrawPlanet(void);
void MagicDrawSky(void);
void MagicSpawnEnergyOrbs(void);
void MagicDrawChargeBall(void);
void MagicSpawnRays(void);
void MagicDrawBeam(void);
void MagicSpawnDebris(void);
void MagicDrawImpact(void);
void MagicSpawnFallingRocks(void);
void MagicSpawnFallRays(void);

// Changes a flag of the targets for their flight, and at the second call puts the old flags back.
void MagicToggleTargetFlags(void) {
    s32 i;

    if (g_MagicTargetsHidden == 0) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                g_MagicSavedFlags[i] = g_BattleModels[i].specialFlags;
                g_BattleModels[i].specialFlags |= 0x10;
            }
        }
    } else {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                g_BattleModels[i].specialFlags = g_MagicSavedFlags[i];
            }
        }
    }
    g_MagicTargetsHidden ^= 1;
}

// The dragon rises in front of the planet, and later stands behind the beam.
void MagicMoveSummon(void) {
    Vahamut2Effect* effect = SELF;
    EffectModelStartEvent* event;
    s32 frame;
    s32 t;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 207) {
            effect->frame++;
            return;
        } else if ((frame -= 207) < 110) {
            if (frame == 0) {
                event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
                ApplyMatrixSV(&g_MagicPlace, &g_MagicSummonPos, g_MagicSummonWork);
                event->Pos.vx = g_MagicSummonWork->vx + g_MagicPlace.t[0];
                event->Pos.vy = g_MagicSummonWork->vy + g_MagicPlace.t[1];
                event->Pos.vz = g_MagicSummonWork->vz + g_MagicPlace.t[2];
                event->RotY = g_MagicPlaceAngle.vy + 0x800;
            }
            t = MagicEaseCamera((frame << 12) / 110, 0x3E0);
            g_MagicSummonPos.vy = ((t * 11200) >> 12) - 10000;
        } else if ((frame -= 110) < 112) {
            // stays there
        } else if ((frame -= 112) < 15) {
            t = MagicEaseCamera((frame << 12) / 15, 0x1C0);
            g_MagicSummonPos.vx = 0;
            g_MagicSummonPos.vy = 1200;
            g_MagicChargePos.vx = 0;
            g_MagicChargePos.vy = -1500;
            g_MagicChargePos.vz = (g_MagicSummonPos.vz = (-(t * 8000) >> 12) - 10000) + 2500;
        } else if ((frame -= 15) < 75) {
            if (frame == 74) {
                BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
            }
        } else {
            effect->state = -1;
            return;
        }
        ApplyMatrixSV(&g_MagicPlace, &g_MagicSummonPos, g_MagicSummonWork);
        g_MagicSummonModel->rootTrans.vx = g_MagicSummonWork->vx + g_MagicPlace.t[0];
        g_MagicSummonModel->rootTrans.vy = g_MagicSummonWork->vy + g_MagicPlace.t[1];
        g_MagicSummonModel->rootTrans.vz = g_MagicSummonWork->vz + g_MagicPlace.t[2];
        effect->frame++;
    }
}

// The whole attack, one act after another
void MagicUpdateSequence(void) {
    Vahamut2Effect* effect = SELF;
    Vahamut2Effect* child;
    LoadFileEvent* event;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 5) {
            if (frame == 0) {
                g_BattleStageFade = 0;
            }
            if (frame == 4) {
                MagicDrawGroundWave();
            }
        } else if ((frame -= 5) < 10) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnSmoke);
                event = (LoadFileEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
                event->file = DRAGON_FILE_SKY;
                event->buffer = g_MagicTextures;
                MagicSpawnShake(50, 0, 20, 0);
            }
            if (frame == 5) {
                g_BattleStageFarColor.r = 0;
                g_BattleStageFarColor.g = 0;
                g_BattleStageFarColor.b = 0;
                BattleFixedPointRampUpdateInit(0x800, 25);
            }
            if (frame == 0) {
                BattleAkaoCommand(0x22, 0x40, 0x288, 0x289, 0x28A);
            }
        } else if ((frame -= 10) < 10) {
            if (frame == 9) {
                MagicAnimationRegister(0x3F0, 0, 0, (void (*)(s32, s32))MagicStartFighter);
                MagicToggleTargetFlags();
            }
        } else if ((frame -= 10) < 25) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawGround);
                BattleEffectRegister(MagicSpawnDust);
                BattleEffectRegister(MagicSpawnRocks);
                MagicSpawnShake(100, 0, 45, 0);
            }
        } else if ((frame -= 25) < 20) {
            if (frame == 18) {
                BattleWaitCdrom();
                BattleSetLoadTimToVram(g_MagicTextures, 0, 0, 0);
                g_BattleStageHideFlags |= 7;
            }
        } else if ((frame -= 20) < 100) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawFlareDome);
                BattleEffectRegister(MagicDrawFlareOverlay);
                event = (LoadFileEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
                event->file = DRAGON_FILE_BEAM;
                event->buffer = g_MagicTextures;
            }
            if (frame == 15) {
                child = NEW_PART(MagicDrawFlares);
                child->pos.vx = 9600;
                child->pos.vy = -20000;
                child->pos.vz = 0;
                child->velocity.vx = child->velocity.vy = child->velocity.vz = 0;
                child->scale = 0x1F00;
            }
            if (frame == 30) {
                BattleEffectRegister(MagicSpawnShafts);
            }
            if (frame == 80) {
                BattleFixedPointRampInit(10);
            }
            if (frame == 90) {
                g_BattleStageFade = 0;
                g_BattleStageHideFlags |= 7;
            }
            if (frame == 98) {
                // The file starts with a count and the offsets of its two textures, in words.
                BattleWaitCdrom();
                BattleSetLoadTimToVram(&g_MagicTextures[g_MagicTextures[1]], 0, 0, 0);
                BattleSetLoadTimToVram(&g_MagicTextures[g_MagicTextures[2]], 0, 0, 0);
            }
        } else if ((frame -= 100) < 55) {
            if (frame == 0) {
                BattleFixedPointRampReconfigure(15);
                BattleEffectRegister(MagicDrawPlanet);
                BattleEffectRegister(MagicDrawSky);
                BattleAkaoCommand(0x22, 0x40, 0x28B, 0x28C, 0x28D);
            }
        } else if ((frame -= 55) < 163) {
            // the dragon rises
        } else if ((frame -= 163) < 42) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnEnergyOrbs);
                BattleEffectRegister(MagicDrawChargeBall);
                BattleEffectRegister(MagicSpawnRays);
                BattleAkaoCommand(0x22, 0x40, 0x28E, 0x28F, 0x290);
            }
        } else if ((frame -= 42) < 15) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawBeam);
            }
        } else if ((frame -= 15) < 45) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnDebris);
            }
        } else if ((frame -= 45) < 30) {
            // the beam covers the picture
        } else if ((frame -= 30) < 40) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawImpact);
                BattleEffectRegister(MagicSpawnFallingRocks);
                BattleEffectRegister(MagicSpawnFallRays);
            }
            if (frame == 20) {
                BattleFixedPointRampInit(10);
            }
            if (frame == 39) {
                g_BattleStageHideFlags &= ~7;
                MagicToggleTargetFlags();
            }
            if (frame == 0) {
                BattleAkaoCommand(0x22, 0x40, 0x291, 0x292, 0x293);
            }
        } else if ((frame -= 40) < 1) {
            if (frame == 0) {
                BattleFixedPointRampReconfigure(10);
            }
        } else {
            ((void (*)())SysNop)(g_BattleModels[4].specialFlags); // left from debugging
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
            g_BattleStageHideFlags = 0;
            effect->state = -1;
            return;
        }
        effect->frame++;
    }
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR center;

    BattleSetLoadTimToVram(g_MagicTextures, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicPlaceAngle.vy = 0x800;
    }
    RotMatrixYXZ(&g_MagicPlaceAngle, &g_MagicPlace);
    g_MagicPlace.t[2] = center.vz;
    // Reused as the slight tilt of the beam
    center.vx = -21;
    center.vy = center.vz = 0;
    RotMatrixYXZ(&center, &g_MagicBeamMatrix);
    g_MagicBeamMatrix.t[0] = g_MagicChargePos.vx;
    g_MagicBeamMatrix.t[1] = g_MagicChargePos.vy;
    g_MagicBeamMatrix.t[2] = g_MagicChargePos.vz;
    BattleEffectRegister(MagicMoveSummon);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicPathA, &g_MagicPlace, caster);
    } else {
        MagicSpawnCamera(g_MagicPathB, &g_MagicPlace, caster);
    }
    BattleEffectRegister(MagicUpdateSequence);
    g_BattleStageHideFlags |= 8;
    ((void (*)())SysNop)(g_BattleModels[4].specialFlags); // left from debugging
}
