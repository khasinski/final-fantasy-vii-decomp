//! PSYQ=3.3 CC1=2.6.3
#include "deadsef.h"

// The light that breaks out of the actor before he falls apart: the screen flashes, rays shine out in all directions
// and small flashes light up around him. At the end the screen turns white.
#define LIGHT_FRAMES 140 // of the rays and the flashes
#define RAY_FADE_FRAMES 20
#define RAY_STAY_FRAMES 5
#define FLASH_SPREAD 1600
#define FLASH_FRAMES 2 // to grow, and again to shrink
#define WHITE_FRAMES 60

// The timers count in 1/256: so many rays and flashes come in a frame.
#define TIMER_ONE 256
#define RAYS_PER_FRAME 160
#define FLASHES_PER_FRAME 128

typedef struct {
    s32 pad[4];
    MATRIX matrix;
} MagicRayWork;

extern s16 g_MagicFlickerFrames[]; // up to -1
extern ModelRenderDesc g_MagicRayDesc;
extern MATRIX g_MagicRayView;
extern MATRIX g_MagicRayScale;
extern MagicRayWork* g_MagicRayWork;
extern s32 g_MagicRayTimer;
extern s32 g_MagicRayAngle;
extern ModelRenderDesc g_MagicFlashDesc;
extern s32 g_MagicFlashTimer;
extern MagicEffectSlot g_BattleDetachedSlots[];

s32 MagicEaseCamera(s32 progress, s32 power);

// The screen flashes white at the listed frames. startFrame counts them.
void MagicUpdateFlicker(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            effect->startFrame = 0;
        }
        if (effect->frame == g_MagicFlickerFrames[effect->startFrame]) {
            BattleFixedPointRampInit(2);
        }
        if (effect->frame == g_MagicFlickerFrames[effect->startFrame] + 2) {
            BattleFixedPointRampReconfigure(6);
            effect->startFrame++;
            if (g_MagicFlickerFrames[effect->startFrame] == -1) {
                effect->startFrame = EFFECT_DONE;
            }
        }
        effect->frame++;
    }
}

void MagicAddRayPrims(s32 fade) {
    SetFarColor(0, 0, 0);
    g_MagicRayDesc.color = fade;
    g_BattlePrim = BattleModelAddPrims(&g_MagicRayDesc, &g_cDb->ot[2], 0, g_BattlePrim);
}

void MagicDrawRay(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;
    s32 frame;
    s32 fade;

    frame = effect->frame;
    if (frame < RAY_FADE_FRAMES) {
        fade = 0x1000 - frame * 0x1000 / RAY_FADE_FRAMES;
    } else if ((frame -= RAY_FADE_FRAMES) < RAY_STAY_FRAMES) {
        fade = 0;
    } else if ((frame -= RAY_STAY_FRAMES) < RAY_FADE_FRAMES) {
        fade = frame * 0x1000 / RAY_FADE_FRAMES;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetMatrixPosition(&g_MagicLight, 0, &g_MagicRayView);
    RotMatrixYXZ(&effect->angles, &g_MagicRayWork->matrix);
    g_MagicRayWork->matrix.t[0] = g_MagicRayWork->matrix.t[1] = g_MagicRayWork->matrix.t[2] = 0;
    CompMatrix(&g_MagicRayView, &g_MagicRayWork->matrix, &g_MagicRayWork->matrix);
    g_MagicRayScale.m[0][0] = effect->size;
    g_MagicRayScale.t[1] = effect->offset;
    CompMatrix(&g_MagicRayWork->matrix, &g_MagicRayScale, &g_MagicRayWork->matrix);
    SetRotMatrix(&g_MagicRayWork->matrix);
    SetTransMatrix(&g_MagicRayWork->matrix);
    MagicAddRayPrims(fade);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicAddRays(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;
    MagicEffectSlot* ray;

    if (!g_BattlePaused) {
        for (g_MagicRayTimer += RAYS_PER_FRAME; g_MagicRayTimer >= TIMER_ONE; g_MagicRayTimer -= TIMER_ONE) {
            ray = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
            ray->angles.vx = 0;
            ray->angles.vy = 0;
            ray->angles.vz = g_MagicRayAngle += 1024 + (rand() & 0x7FF);
            ray->size = rand() % 1024 + 1024;
            ray->offset = -(rand() % 200 + 100);
        }
        effect->frame++;
        if (effect->frame >= LIGHT_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawFlash(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;
    s32 frame;
    s32 size;
    VECTOR unused; // the original reserves this space

    frame = effect->frame;
    if (frame < FLASH_FRAMES) {
        size = effect->size * MagicEaseCamera(frame * 0x1000 / FLASH_FRAMES, 0x1FF) >> 12;
    } else if ((frame -= FLASH_FRAMES) < FLASH_FRAMES) {
        size = effect->size + (-effect->size * MagicEaseCamera((frame << 12) >> 1, -0x1FF) >> 12);
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)size, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicFlashDesc, &g_cDb->ot[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicAddFlashes(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;
    MagicEffectSlot* flash;

    if (!g_BattlePaused) {
        for (g_MagicFlashTimer += FLASHES_PER_FRAME; g_MagicFlashTimer >= TIMER_ONE; g_MagicFlashTimer -= TIMER_ONE) {
            flash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
            flash->pos.vx = rand() % FLASH_SPREAD - FLASH_SPREAD / 2 + g_MagicActorPos.vx;
            flash->pos.vy = rand() % FLASH_SPREAD - FLASH_SPREAD / 2 + g_MagicActorPos.vy;
            flash->pos.vz = rand() % FLASH_SPREAD - FLASH_SPREAD / 2 + g_MagicActorPos.vz;
            flash->size = rand() % 2048;
        }
        effect->frame++;
        if (effect->frame >= LIGHT_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Fades the screen to white and keeps it so: it never ends by itself.
void MagicDrawWhite(void) {
    MagicEffectSlot* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
    s32 frame;
    s32 grey;

    frame = effect->frame;
    if (frame < WHITE_FRAMES) {
        grey = (frame * 0x1000 / WHITE_FRAMES) * 255 >> 12;
    } else {
        grey = 255;
    }
    g_BattlePrim = BattleAddScreenFlash(grey, grey, grey);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
