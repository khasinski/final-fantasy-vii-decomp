//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"
#include "summon_camera.h"
#include "launch.h"

// Great Gospel: rain, darkness with a beam of light in it, then shafts and columns of light before the targets are
// reached.

#define CHUNKS 3
#define FLARES 5

void MagicAddRain(void);
void MagicUpdateDome(void);
void MagicDrawBeam(void);
void MagicDrawBeamEnd(void);
void MagicDrawChunk(void);
void MagicAddShafts(void);
void MagicDrawFlare(void);
void MagicAddColumns(void);

// The rain starts at frame 0, the darkness at 40, the beam at 65, the shafts at 105 and the columns at 135. The other
// steps of the original have nothing to do.
void MagicUpdateSequence(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    MagicGospelEffect* part;
    s32 frame;
    s32 angle;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicScene, &g_MagicView);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 14) {
            if (frame == 0) {
                g_BattleStageTint.color.r = 0;
                g_BattleStageTint.color.g = 0;
                g_BattleStageTint.color.b = 0;
                BattleFixedPointRampUpdateInit(0x800, 10);
                BattleEffectRegister(MagicAddRain);
                BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x242);
            }
        } else if ((frame -= 14) >= 8 && (frame -= 8) >= 8 && (frame -= 8) >= 10) {
            if ((frame -= 10) < 25) {
                if (frame == 0) {
                    BattleEffectRegister(MagicUpdateDome);
                    BattleFixedPointRampUpdateInit(0, 25);
                }
            } else if ((frame -= 25) < 10) {
                if (frame == 0) {
                    BattleEffectRegister(MagicDrawBeam);
                }
            } else if ((frame -= 10) >= 5 && (frame -= 5) >= 5 && (frame -= 5) >= 20) {
                if ((frame -= 20) < 10) {
                    if (frame == 0) {
                        BattleEffectRegister(MagicDrawBeamEnd);
                        for (i = 0; i < CHUNKS; i++) {
                            part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawChunk)];
                            part->startFrame = rand() % CHUNK_SHAPES;
                            angle = i * 0x1000 / CHUNKS + rand() % 341;
                            part->pos.vx = rand() % 100 + 400;
                            part->pos.vy = rand() % 1500 - 10000;
                            part->pos.vz = rand() % 40 - 20;
                            part->angles.vx = 0x200;
                            part->angles.vy = angle;
                            part->angles.vz = 0;
                            part->spin = rand() % 64 - 32;
                        }
                        BattleEffectRegister(MagicAddShafts);
                        for (i = 0; i < FLARES; i++) {
                            part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlare)];
                            part->pos.vx = 0;
                            part->pos.vy = -600;
                            part->pos.vz = 0x1000;
                            part->angles.vx = i * 200;
                            part->angles.vy = i * 240;
                            part->angles.vz = 0;
                            part->size = rand() % 768 + 256;
                        }
                    }
                } else if ((frame -= 10) >= 20) {
                    if ((frame -= 20) < 30) {
                        if (frame == 0) {
                            BattleEffectRegister(MagicAddColumns);
                            MagicAnimationRegister(g_MagicHitTargets, 0, 0, MagicAttachTarget);
                        }
                    } else {
                        g_BattleStageHideFlags = 0;
                        effect->startFrame = EFFECT_DONE;
                    }
                }
            }
        }
        effect->frame++;
    }
}

#define PAGE_SIZE 0x8000

extern u8 g_MagicPages[2][PAGE_SIZE];
extern SVECTOR g_MagicSceneAngles;
extern s16 g_MagicCameraScriptA[];
extern s16 g_MagicCameraScriptB[];

void MagicClearParticles(void);
void MagicUpdateParticles(void);

// The effect flips the pages itself: its frame is the other page.
void MagicFlipPage(void) {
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
    BattleEffectRegister(MagicFlipPage);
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
    g_BattleStageHideFlags |= STAGE_HIDE_RAIN;
}
