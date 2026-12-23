//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

#define CHUNKS 3
#define FLARES 5

extern MATRIX g_MagicScene;
extern s32 g_MagicHitTargets;
extern u8 g_BattleStageHideFlags;

void MagicAddRain(void);
void MagicUpdateDome(void);
void MagicDrawBeam(void);
void MagicDrawBeamEnd(void);
void MagicDrawChunk(void);
void MagicAddShafts(void);
void MagicDrawFlare(void);
void MagicAddColumns(void);
void MagicAttachTarget(s32 target, s32 caster);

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
                g_BattleStageFarColor.r = 0;
                g_BattleStageFarColor.g = 0;
                g_BattleStageFarColor.b = 0;
                BattleFixedPointRampUpdateInit(0x800, 10);
                BattleEffectRegister(MagicAddRain);
                BattleAkaoCommand(0x20, 0x40, 0x242);
            }
        } else if ((frame -= 14) < 8) {
        } else if ((frame -= 8) < 8) {
        } else if ((frame -= 8) < 10) {
        } else if ((frame -= 10) < 25) {
            if (frame == 0) {
                BattleEffectRegister(MagicUpdateDome);
                BattleFixedPointRampUpdateInit(0, 25);
            }
        } else if ((frame -= 25) < 10) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawBeam);
            }
        } else if ((frame -= 10) < 5) {
        } else if ((frame -= 5) < 5) {
        } else if ((frame -= 5) < 20) {
        } else if ((frame -= 20) < 10) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawBeamEnd);
                for (i = 0; i < CHUNKS; i++) {
                    part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawChunk)];
                    part->startFrame = rand() % 10;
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
        } else if ((frame -= 10) < 20) {
        } else if ((frame -= 20) < 30) {
            if (frame == 0) {
                BattleEffectRegister(MagicAddColumns);
                MagicAnimationRegister(g_MagicHitTargets, 0, 0, MagicAttachTarget);
            }
        } else {
            g_BattleStageHideFlags = 0;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
