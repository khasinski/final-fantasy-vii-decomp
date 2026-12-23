//! PSYQ=3.3 CC1=2.6.3
#include "deadsef.h"

#define FLASH_SPREAD 1600

extern ModelRenderDesc g_MagicFlashDesc;
extern SVECTOR g_MagicActorPos;
extern s32 g_MagicFlashTimer;
extern MagicEffectSlot g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;

s32 MagicEaseCamera(s32 progress, s32 power);

void MagicDrawFlash(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;
    s32 frame;
    s32 size;
    VECTOR unused;

    frame = effect->frame;
    if (frame < 2) {
        size = effect->size * MagicEaseCamera(frame * 0x1000 / 2, 0x1FF) >> 12;
    } else if ((frame -= 2) < 2) {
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
        for (g_MagicFlashTimer += 128; g_MagicFlashTimer >= 256; g_MagicFlashTimer -= 256) {
            flash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
            flash->pos.vx = rand() % FLASH_SPREAD - FLASH_SPREAD / 2 + g_MagicActorPos.vx;
            flash->pos.vy = rand() % FLASH_SPREAD - FLASH_SPREAD / 2 + g_MagicActorPos.vy;
            flash->pos.vz = rand() % FLASH_SPREAD - FLASH_SPREAD / 2 + g_MagicActorPos.vz;
            flash->size = rand() % 2048;
        }
        effect->frame++;
        if (effect->frame >= 140) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Never ends by itself.
void MagicDrawWhite(void) {
    MagicEffectSlot* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
    s32 frame;
    s32 grey;

    frame = effect->frame;
    if (frame < 60) {
        grey = (frame * 0x1000 / 60) * 255 >> 12;
    } else {
        grey = 255;
    }
    g_BattlePrim = BattleAddScreenFlash(grey, grey, grey);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
