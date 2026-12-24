//! PSYQ=3.3 CC1=2.6.3
#include "altema.h"

#define PATTERN_STARS 24
#define BANDS 30
#define SHOW_STAGE_FRAME 74
#define HIT_FRAME 78
#define ATTACK_FRAMES 84

extern MagicAltemaEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];
extern s32 g_MagicTargets;
extern s16 g_MagicStageFade;
extern s16 g_MagicPatternX[];
extern s16 g_MagicPatternY[];
extern s16 g_MagicPatternZ[];

POLY_G4* MagicAddFlashBands();   // called without a prototype
POLY_G4* MagicAddHorizonBands(); // called without a prototype

// The light that covers the screen. Behind it the stage is replaced by rings, and comes back at the end.
void MagicUpdateBands(void) {
    MagicAltemaEffect* effect = CURRENT_EFFECT;
    MagicAltemaEffect* ring;
    s32 i;

    if (effect->frame < FLASH_FRAMES) {
        BAND_WORK->height = 6;
        BAND_WORK->count = BANDS;
        BAND_WORK->ot = g_cDb->ot;
        BAND_WORK->prim = g_MagicPrimBuffer;
        BAND_WORK->color = effect->u.bands.color;
        g_MagicPrimBuffer = MagicAddFlashBands(BAND_WORK, effect->frame);
    } else {
        BAND_WORK->height = 3;
        BAND_WORK->count = BANDS;
        BAND_WORK->ot = g_cDb->ot;
        BAND_WORK->prim = g_MagicPrimBuffer;
        BAND_WORK->color = effect->u.bands.colorStep;
        g_MagicPrimBuffer = MagicAddHorizonBands(BAND_WORK, effect->frame - FLASH_FRAMES);
    }
    if (effect->frame == FLASH_FRAMES) {
        ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        ring->u.ring.size = 182;
        ring->u.ring.depth = 0x200;
        ring->u.ring.speed = 10;
        ring->u.ring.x = 0;
        ring->u.ring.spacing = 263;
        ring->u.ring.last = 1;
        ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        ring->u.ring.size = 218;
        ring->u.ring.depth = 552;
        ring->u.ring.speed = 4;
        ring->u.ring.x = 0;
        ring->u.ring.spacing = 315;
        ring->u.ring.last = 1;
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        g_MagicStageFade = 0x1000;
        g_BattleStageHideFlags |= STAGE_HIDE_SCENE;
    }
    if (effect->frame >= SHOW_STAGE_FRAME) {
        if (effect->frame == SHOW_STAGE_FRAME + 1) {
            g_BattleStageHideFlags &= ~STAGE_HIDE_SCENE;
        }
        g_MagicStageFade = 0x1000 - (effect->frame - SHOW_STAGE_FRAME) * 409;
        if (g_MagicStageFade < 0) {
            g_MagicStageFade = 0;
        }
    }
    if (effect->frame >= ATTACK_FRAMES) {
        g_MagicStageFade = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageFade = g_MagicStageFade;
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame < FLASH_FRAMES) {
        effect->u.bands.color += 0x080808;
        if (effect->u.bands.color > 0xFFFFFF) {
            effect->u.bands.color = 0xFFFFFF;
        }
    } else {
        effect->u.bands.colorStep -= 0x020202;
        if (effect->u.bands.colorStep <= 0x010100) {
            effect->u.bands.colorStep = 0x010101;
        }
    }
    effect->frame++;
}

// Stars fly out of the horizon: a fixed pattern on the first frame, then two frames of random ones.
void MagicUpdateAttack(void) {
    MagicAltemaEffect* effect;
    MagicAltemaEffect* child;
    MagicAltemaEffect* bands;
    s32 index;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame <= 0) {
        index = effect->u.main.next;
        for (i = 0; i < PATTERN_STARS; i++, index++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStar)];
            child->u.star.pos.vy = HORIZON_Y;
            child->u.star.pos.vx = 0;
            child->u.star.pos.vz = 0x1000;
            child->u.star.velocity.vx = g_MagicPatternX[index] << 1;
            child->u.star.velocity.vy = g_MagicPatternY[index] << 1;
            child->u.star.velocity.vz = g_MagicPatternZ[index] << 2;
            child->u.star.velocity.pad = rand() % 0x1000 + 0x800;
            child->u.star.fading = (child->u.star.velocity.pad >> 3) & 1;
        }
        effect->u.main.next = index;
    } else if (effect->frame < 3) {
        for (i = 0; i < PATTERN_STARS; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStar)];
            child->u.star.pos.vy = HORIZON_Y;
            child->u.star.pos.vx = 0;
            child->u.star.pos.vz = 0x1000;
            child->u.star.velocity.vx = (rand() % 0x80 - 0x40) * 2;
            child->u.star.velocity.vy = (rand() % 0x80 - 0x40) * 2;
            child->u.star.velocity.vz = ((child->u.star.velocity.vx & 0xF) + 10) * 4;
            child->u.star.velocity.pad = rand() % 0x1000 + 0x800;
            child->u.star.fading = (child->u.star.velocity.pad >> 3) & 1;
        }
    }
    if (effect->frame >= 2) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->u.glow.size = 0;
        child->u.glow.growth = 18;
        child->u.glow.pad16 = 0;
        bands = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBands)];
        bands->u.bands.color = 0;
        bands->u.bands.colorStep = 0x242424;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginAttack(void) {
    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    BattleEffectRegister(MagicUpdateAttack);
}

void MagicStart(s32 targets) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAttack);
    g_MagicTargets = targets;
    BattleAkaoCommand(AKAO_PLAY_TWO_SOUNDS, AKAO_PAN_CENTER, 0x136, 0x137);
}
