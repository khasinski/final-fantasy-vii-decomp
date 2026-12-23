//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[6];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern u8 g_BattleStageHideFlags;
extern MATRIX g_MagicStageMatrix;
extern SVECTOR g_MagicStageRotation;
extern RECT g_MagicPictureFrom;
extern RECT g_MagicPictureTo;
extern u16 g_MagicPicture[0x800];
extern s16 g_MagicCutLength;
extern s16 g_MagicCameraVars[];
extern s32 g_MagicTargets;
extern u8 g_MagicTim[];
extern s16 g_MagicCameraLeft[];
extern s16 g_MagicCameraRight[];

void BattleEnqueueStoreImage(RECT* rect, void* pixels);
void MagicToggleTargets(void);
void MagicInvertPicture(void);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
void MagicDrawClouds(void);
void MagicDrawMoon(void);
void MagicDrawHorizon(void);
void MagicDrawFog(void);
void MagicCutTargets(void);
void MagicDrawFlash(void);
void MagicUpdateRide(void);

void MagicUpdateAttack(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    MagicOdinEffect* child;
    s32 frame;

    CompMatrix(&g_BattleWorldView.m, &g_MagicStageMatrix, &g_MagicView);
    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < 10) {
        if (frame == 0) {
            g_BattleStageFarColor.r = 0;
            g_BattleStageFarColor.g = 0;
            g_BattleStageFarColor.b = 0;
            BattleFixedPointRampUpdateInit(0x1000, 10);
            BattleEnqueueStoreImage(&g_MagicPictureFrom, g_MagicPicture);
        }
        if (frame == 9) {
            g_BattleStageHideFlags |= 0xF;
        }
        goto next;
    }
    frame -= 10;
    if (frame < 50) {
        if (frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClouds)];
            child->pos.vx = 0;
            child->pos.vy = 0;
            child->pos.vz = -5000;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMoon)];
            child->pos.vx = 0;
            child->pos.vy = 0;
            child->pos.vz = -5000;
            BattleAkaoCommand(0x22, 0x40, 0x239, 0x23A, 0x23B);
        }
        goto next;
    }
    frame -= 50;
    if (frame < 25) {
        goto next;
    }
    frame -= 25;
    if (frame < 40) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawHorizon);
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFog)];
            child->pos.vx = 0;
            child->pos.vy = -70;
            child->pos.vz = -904;
        }
        goto next;
    }
    frame -= 40;
    if (frame < 20) {
        goto next;
    }
    frame -= 20;
    if (frame < 25) {
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x23C, 0x23D, 0x23E);
        }
        goto next;
    }
    frame -= 25;
    if (frame < 35) {
        if (frame == 0) {
            g_BattleStageHideFlags &= 0xF0;
            BattleFixedPointRampUpdateInit(0, 35);
            BattleEnqueueLoadImage(&g_MagicPictureTo, g_MagicPicture);
        }
        if (frame == 5) {
            MagicInvertPicture();
            g_MagicPictureTo.y += g_MagicPictureTo.h;
            BattleEnqueueLoadImage(&g_MagicPictureTo, g_MagicPicture);
        }
        goto next;
    }
    frame -= 35;
    if (frame < 25) {
        if (frame == 18) {
            BattleEffectRegister(MagicDrawFlash);
            MagicToggleTargets();
        }
        if (frame == 24) {
            MagicToggleTargets();
        }
        if (frame == 10) {
            BattleAkaoCommand(0x22, 0x40, 0x247, 0x248, 0x249);
        }
        goto next;
    }
    frame -= 25;
    if (frame < 15) {
        if (frame == 8) {
            BattleEffectRegister(MagicDrawFlash);
            MagicToggleTargets();
        }
        if (frame == 14) {
            MagicToggleTargets();
        }
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x247, 0x248, 0x249);
        }
        goto next;
    }
    frame -= 15;
    if (frame < 15) {
        if (frame == 8) {
            BattleEffectRegister(MagicDrawFlash);
            MagicToggleTargets();
        }
        if (frame == 14) {
            g_BattleStageFarColor.r = 0;
            g_BattleStageFarColor.g = 0;
            g_BattleStageFarColor.b = 0;
            g_BattleStageFade = 0x800;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicCutTargets)];
            child->startFrame = 0;
            MagicToggleTargets();
        }
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x247, 0x248, 0x249);
        }
        goto next;
    }
    frame -= 15;
    if (frame < 0) {
        goto next;
    }
    if (frame < g_MagicCutLength) {
        if (frame == g_MagicCutLength - 1) {
            g_BattleStageFade = 0;
        }
        goto next;
    }
    frame -= g_MagicCutLength;
    if (frame < 15) {
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x24A, 0x24B, 0x24C);
        }
        goto next;
    }
    effect->startFrame = EFFECT_DONE;
next:
    effect->frame++;
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR center;

    BattleSetLoadTimToVram(g_MagicTim, 0, 0, 0);
    g_MagicCutLength = BattleCountSetBits(targets) * 15;
    g_MagicCameraVars[0] = g_MagicCutLength;
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz > g_BattleModels[caster].rootTrans.vz) {
        g_MagicStageMatrix.t[2] = center.vz - 5000;
    } else {
        g_MagicStageRotation.vy = 0x800;
        g_MagicStageMatrix.t[2] = center.vz + 5000;
    }
    RotMatrixYXZ(&g_MagicStageRotation, &g_MagicStageMatrix);
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)].startFrame = 0;
    BattleEffectRegister(MagicUpdateRide);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraRight, &g_MagicStageMatrix, caster);
    } else {
        MagicSpawnCamera(g_MagicCameraLeft, &g_MagicStageMatrix, caster);
    }
}
