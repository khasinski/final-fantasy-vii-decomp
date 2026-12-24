//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include <libetc.h>

static void BattleDamagePopupStart(s32 slotIndex);
static void BattleDamagePopupStep(s32 slotIndex);
static void BattleDrawDamagePopup(s16 x, s16 y, s16 damage, s16 height, s16 flags);
static u8 BattleGetDamageDigits(s16 number, s16* digits);
static POLY_G4* BattleAddGradientBand(s16 x, s16 y, s16 w, s16 h, u8* colors);
static u_long* BattleAddScreenDarken(u8 r, u8 g, u8 b);
static u_long* BattleAddScreenFill(u8 r, u8 g, u8 b, s32 abr, u_long* ot);

u8 g_BattlePopupHeights[18] = {
    0, 2, 4, 6, 7, 8, 8, 7, 6, 4, 2, 0, 2, 4, 4, 2, 0, 0,
};
s16 g_BattleBreakApartSteps[14] = {
    -160, -160, -160, -150, -150, -150, -140, -140, -140, -130, -130, -120, -110, -100,
};
u8 g_BattleBandFadeOut[2] = {255, 0};
u8 g_BattleBandSolid[2] = {255, 255};
u8 g_BattleBandFadeIn[2] = {0, 255};
static s16 g_BattlePopupDigits[4];
BattleDetachedSlot g_BattleDetachedSlots[60];
u16 g_BattleScreenFadeB;
u16 g_BattleScreenFadeG;
u16 g_BattleScreenFadeR;

// The cursor turning over a unit. How high it floats depends on the model.
static void BattleDrawUnitCursor(s32 actorArg) {
    u8 actor = actorArg;
    BattleModelSub* bone;

    switch (g_BattleModels[actor].modelId) {
    case 1:
        g_BattleModels[actor].boneTransforms[CURSOR_BONE].trans.vy = -400;
        break;
    case 0:
        g_BattleModels[actor].boneTransforms[CURSOR_BONE].trans.vy = 0;
        break;
    case 2:
        g_BattleModels[actor].boneTransforms[CURSOR_BONE].trans.vy = 0;
        break;
    }
    bone = &g_BattleModels[actor].boneTransforms[CURSOR_BONE];
    g_BattleModels[actor].boneTransforms[CURSOR_BONE].rot.vy += 128;
    RotMatrixYXZ(&bone->rot, &bone->m);
    BattleUpdateMatrixWithSelfAndParentAndSetToGte(bone);
    g_BattlePrim = BattleModelAddPrims(g_BattleCursorModel, g_cDb->ot, 12, g_BattlePrim, 0, 0, 0,
                                       &g_BattleStagePolyCount, &g_BattleStageDrawnPolyCount);
}

void BattleDrawUnitMarkers(u8 actor) {
    if ((g_BattleData.unitPresentMask >> actor) & 1) {
        if (BattleMenuWidgetGetState(WIDGET_LIMIT) == WIDGET_STATE_OPEN) {
            if (g_BattleMenuLimitSlot == actor) {
                BattleDrawUnitCursor(actor);
            }
        } else if (BattleMenuWidgetGetState(WIDGET_COMMAND) == WIDGET_STATE_OPEN && g_BattleMenuPartySlot == actor) {
            BattleDrawUnitCursor(g_BattleMenuPartySlot);
        }
    }
}

// Pulses a party member's colour until they use their limit break.
void BattleLimitGlowTick(void) {
    s32 actor;

    if (g_BattlePaused) {
        return;
    }
    actor = g_BattleDetachedSlots[g_BattleDetachedCursor].limitGlow.actor;
    SCRATCH_S32(2) = actor;
    if (g_BattleModels[actor].currentActionId == CMD_LIMIT ||
        !(g_BattleModels[actor].specialFlags & BATTLE_MODEL_LOADED)) {
        g_BattleModels[actor].blendAlpha = 0;
        g_BattleModels[actor].colorR = g_BattleModels[actor].colorG = g_BattleModels[actor].colorB = 0;
        g_BattleDetachedSlots[g_BattleDetachedCursor].limitGlow.id = -1;
        return;
    }
    if (g_BattleModels[actor].pulsePhase < 16) {
        g_BattleModels[actor].blendAlpha -= 0x80;
    } else {
        g_BattleModels[actor].blendAlpha += 0x80;
    }
    g_BattleModels[SCRATCH_S32(2)].pulsePhase--;
    g_BattleModels[SCRATCH_S32(2)].pulsePhase &= 0x1F;
}

static void BattleModelFlashTick(void) {
    s32 actor;
    s32 framesLeft;

    if (g_BattlePaused) {
        return;
    }
    actor = g_BattleMovementSlots[g_BattleMovementCursor].modelFade.actor;
    framesLeft = g_BattleMovementSlots[g_BattleMovementCursor].modelFade.framesLeft;
    SCRATCH_S32(2) = actor;
    if (framesLeft == 0) {

        g_BattleModels[actor].blendAlpha = 0;
        g_BattleMovementSlots[g_BattleMovementCursor].modelFade.id = -1;
        return;
    }
    if (g_BattleMovementSlots[g_BattleMovementCursor].modelFade.framesLeft & 1) {
        g_BattleModels[actor].blendAlpha = 0xA00;
    } else {
        g_BattleModels[actor].blendAlpha = 0;
    }
    g_BattleMovementSlots[g_BattleMovementCursor].modelFade.framesLeft--;
}

// Flag 1 makes the digits green, for healing.
static POLY_FT4* BattleAddPopupSprite(u_long* ot, s16 x, s16 y, s16 u, u16 v, u16 w, u16 h, s32 unused, s32 flags) {
    POLY_FT4* poly = g_BattlePrim;

    SetPolyFT4(poly);
    poly->tpage = 31;
    if (!(flags & DAMAGE_HEAL)) {
        poly->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y + 7);
    } else {
        poly->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y + 4);
    }
    setRGB0(poly, 128, 128, 128);
    setUVWH(poly, u, v, w, h);
    setXYWH(poly, x, y, w, h);
    addPrim(ot, poly);
    poly++;
    return poly;
}

void BattleDamagePopupTick(void) {
    switch (g_BattleEffectSlots[g_BattleEffectCursor].damagePopup.state) {
    case 0:
        BattleDamagePopupStart(g_BattleEffectCursor);
        break;
    case 1:
        BattleDamagePopupStep(g_BattleEffectCursor);
        break;
    }
}

static void BattleDamagePopupStart(s32 slotIndex) {
    BattleDamagePopupSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].damagePopup;
    s32 actor = slot->actor;

    slot->framesLeft = 20;
    slot->frame = 0;
    slot->height = g_BattleModels[actor].boneTransforms[2].trans.vz * 4;
    BattleDamagePopupStep(slotIndex);
    slot->state = 1;
}

static void BattleDamagePopupStep(s32 slotIndex) {
    SVECTOR pos = {0, 0, 0, 0};
    BattleDamagePopupSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].damagePopup;

    if (!g_BattlePaused) {
        if (slot->framesLeft == 0) {
            slot->id = -1;
            return;
        }
        SetRotMatrix(&g_BattleModels[slot->actor].stageMatrix);
        SetTransMatrix(&g_BattleModels[slot->actor].stageMatrix);
        pos.vy = slot->height;
        SCRATCH_S32(4) = RotTransPers(&pos, &SCRATCH_S32(1), &SCRATCH_S32(2), &SCRATCH_S32(3)) >> 11;
        slot->screenX = SCRATCH_S32(1);
        slot->baseY = SCRATCH_S32(1) >> 16;
        slot->screenY = slot->baseY - g_BattlePopupHeights[slot->frame];
        BattleDrawDamagePopup(slot->screenX, slot->screenY, slot->damage, g_BattlePopupHeights[slot->frame++],
                              slot->damageFlags);
        g_BattleEffectSlots[slotIndex].damagePopup.framesLeft--;
    } else {
        BattleDrawDamagePopup(slot->screenX, slot->screenY, slot->damage, g_BattlePopupHeights[slot->frame],
                              slot->damageFlags);
    }
}

// Damage of -1 is a miss.
static void BattleDrawDamagePopup(s16 x, s16 y, s16 damage, s16 height, s16 flags) {
    BattleDamagePopupSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].damagePopup;
    s32 i;
    s32 offset;

    SCRATCH_S32(2) = BattleGetDamageDigits(damage, g_BattlePopupDigits);
    offset = SCRATCH_S32(2) * 4;
    if (damage == -1) {
        g_BattlePrim =
            BattleAddPopupSprite((u_long*)g_cDb->otFront, slot->screenX - 16, slot->screenY, 112, 144, 8, 8, 0, flags);
        g_BattlePrim =
            BattleAddPopupSprite((u_long*)g_cDb->otFront, slot->screenX - 8, slot->screenY, 120, 144, 8, 8, 0, flags);
        g_BattlePrim =
            BattleAddPopupSprite((u_long*)g_cDb->otFront, slot->screenX, slot->screenY, 128, 144, 8, 8, 0, flags);
        g_BattlePrim =
            BattleAddPopupSprite((u_long*)g_cDb->otFront, slot->screenX + 8, slot->screenY, 136, 144, 8, 8, 0, flags);
    } else {
        for (i = 0; i < SCRATCH_S32(2); i++) {
            g_BattlePrim = BattleAddPopupSprite((u_long*)g_cDb->otFront, slot->screenX + offset, slot->screenY,
                                                g_BattlePopupDigits[3 - i], 144, 8, 8, 0, flags);
            offset -= 8;
        }
    }
}

// Texture columns of the number's four digits. Returns how many are shown.
static u8 BattleGetDamageDigits(s16 number, s16* digits) {
    SCRATCH_S32(0) = number;
    for (SCRATCH_S32(1) = 0; SCRATCH_S32(1) < 4; SCRATCH_S32(1)++) {
        digits[3 - SCRATCH_S32(1)] = (SCRATCH_S32(0) % 10) * 8;
        SCRATCH_S32(0) /= 10;
        digits[3 - SCRATCH_S32(1)] += 144;
    }
    for (SCRATCH_S32(1) = 0; SCRATCH_S32(1) < 3; SCRATCH_S32(1)++) {
        if (digits[SCRATCH_S32(1)] != 144) {
            return 4 - SCRATCH_S32(1);
        }
        digits[SCRATCH_S32(1)] = 0;
    }
    return 1;
}

// The usual death of an enemy: it blends into red and disappears.
static void BattleDeathFadeStep(u8 slot) {
    s32 actor;

    if (!g_BattlePaused) {
        actor = g_BattleEffectSlots[slot].death.actor;
        if (g_BattleEffectSlots[slot].death.framesLeft == 0) {
            g_BattleEffectSlots[slot].death.id = -1;
            g_BattleModels[actor].ready = 1;
            g_BattleModels[actor].specialFlags -= BATTLE_MODEL_LOADED;
            return;
        }
        g_BattleModels[actor].blendAlpha += 0x80;
        g_BattleModels[actor].colorR -= 16;
        g_BattleEffectSlots[slot].death.framesLeft--;
    }
}

void BattleDeathFadeTick(void) {
    s32 actor;
    s32 i;

    switch (g_BattleEffectSlots[g_BattleEffectCursor].death.state) {
    case 0:
        g_BattleEffectSlots[g_BattleEffectCursor].death.framesLeft = 14;
        g_BattleEffectSlots[g_BattleEffectCursor].death.state++;
        actor = g_BattleEffectSlots[g_BattleEffectCursor].death.actor;
        g_BattleModels[actor].colorR = 248;
        g_BattleModels[actor].colorG = 0;
        g_BattleModels[actor].colorB = 0;
        g_BattleModels[actor].blendAlpha = 0x800;
        for (i = 0; i < g_BattleModels[actor].numBones; i++) {
            g_BattleModels[actor].boneFlags[i] |= MODEL_SEMI_TRANS;
        }
        if (g_BattleModels[actor].deathType & DEATH_TYPE_HAS_WEAPON) {
            for (i = 0; i < g_BattleWeaponModels[actor].numBones; i++) {
                g_BattleWeaponModels[actor].boneFlags[i] |= MODEL_SEMI_TRANS;
            }
        }
        /* fallthrough */
    case 1:
        BattleDeathFadeStep(g_BattleEffectCursor);
        break;
    }
}

// Every bone flies apart, spinning.
static void BattleDeathBreakApartStep(u8 slot) {
    s32 actor;
    s32 i;

    if (!g_BattlePaused) {
        actor = g_BattleMovementSlots[slot].death.actor;
        if (g_BattleMovementSlots[slot].death.framesLeft == 0) {
            g_BattleMovementSlots[slot].death.id = -1;
            g_BattleModels[actor].ready = 1;
            g_BattleModels[actor].specialFlags -= BATTLE_MODEL_LOADED;
        } else {
            g_BattleModels[actor].blendAlpha += 0x80;
            g_BattleModels[actor].colorR -= 16;
            for (i = 0; i < g_BattleModels[actor].numBones; i++) {
                g_BattleModels[actor].boneTransforms[i].trans.vy +=
                    g_BattleBreakApartSteps[g_BattleMovementSlots[slot].death.framesLeft - 1];
                g_BattleModels[actor].boneTransforms[i].rot.vx += 256;
                g_BattleModels[actor].boneTransforms[i].rot.vy += 256;
                g_BattleModels[actor].boneTransforms[i].rot.vz += 256;
            }
            g_BattleMovementSlots[slot].death.framesLeft--;
        }
    }
}

void BattleDeathBreakApartTick(void) {
    s32 actor;
    s32 i;

    switch (g_BattleMovementSlots[g_BattleMovementCursor].death.state) {
    case 0:
        g_BattleMovementSlots[g_BattleMovementCursor].death.framesLeft = 14;
        g_BattleMovementSlots[g_BattleMovementCursor].death.state++;
        actor = g_BattleMovementSlots[g_BattleMovementCursor].death.actor;
        g_BattleModels[actor].blendAlpha = 0x800;
        g_BattleModels[actor].colorR = 248;
        g_BattleModels[actor].colorG = 0;
        g_BattleModels[actor].colorB = 0;
        for (i = 0; i < g_BattleModels[actor].numBones; i++) {
            g_BattleModels[actor].boneFlags[i] |= MODEL_SEMI_TRANS;
            g_BattleModels[actor].boneTransforms[i].trans.vz = 0;
        }
        if (g_BattleModels[actor].deathType & DEATH_TYPE_HAS_WEAPON) {
            for (i = 0; i < g_BattleWeaponModels[actor].numBones; i++) {
                g_BattleWeaponModels[actor].boneFlags[i] |= MODEL_SEMI_TRANS;
            }
        }
        /* fallthrough */
    case 1:
        BattleDeathBreakApartStep(g_BattleMovementCursor);
        break;
    }
}

void BattleFadeToBlackTick(void) {
    switch (g_BattleEffectSlots[g_BattleEffectCursor].screenFade.state) {
    case 0:
        g_BattleScreenFadeR = 0;
        g_BattleScreenFadeG = 0;
        g_BattleScreenFadeB = 0;
        g_BattleEffectSlots[g_BattleEffectCursor].screenFade.state = 1;
        g_BattleEffectSlots[g_BattleEffectCursor].screenFade.framesLeft = 15;
        g_BattleEffectSlots[g_BattleEffectCursor].screenFade.colorStep = 16;
        g_BattleScreenFadeActive = 1;
        g_BattlePrim = BattleAddScreenDarken(g_BattleScreenFadeR, g_BattleScreenFadeG, g_BattleScreenFadeB);
        g_BattleScreenFadeG = g_BattleScreenFadeB = g_BattleScreenFadeR +=
            g_BattleEffectSlots[g_BattleEffectCursor].screenFade.colorStep;
        g_BattleEffectSlots[g_BattleEffectCursor].screenFade.framesLeft--;
        break;
    case 1:
        if (g_BattleEffectSlots[g_BattleEffectCursor].screenFade.framesLeft == 0) {
            g_BattleScreenFadeR = 0xFF;
            g_BattleScreenFadeG = 0xFF;
            g_BattleScreenFadeB = 0xFF;
            g_BattleEffectSlots[g_BattleEffectCursor].screenFade.state = 2;
            g_BattlePrim = BattleAddScreenDarken(g_BattleScreenFadeR, g_BattleScreenFadeG, g_BattleScreenFadeB);
            SetDispMask(0);
        } else {
            g_BattlePrim = BattleAddScreenDarken(g_BattleScreenFadeR, g_BattleScreenFadeG, g_BattleScreenFadeB);
            g_BattleScreenFadeG = g_BattleScreenFadeB = g_BattleScreenFadeR +=
                g_BattleEffectSlots[g_BattleEffectCursor].screenFade.colorStep;
            g_BattleEffectSlots[g_BattleEffectCursor].screenFade.framesLeft--;
        }
        break;
    case 2:
        g_BattlePrim = BattleAddScreenDarken(g_BattleScreenFadeR, g_BattleScreenFadeG, g_BattleScreenFadeB);
        SetDispMask(0);
        break;
    }
}

static void BattleOpeningBandsStep(s16 slot) {
    if (g_BattleDetachedSlots[slot].bands.framesLeft == 0) {
        g_BattleDetachedSlots[slot].base.id = -1;
        return;
    }
    g_BattlePrim =
        BattleAddGradientBand(0, g_BattleDetachedSlots[slot].bands.upperY, BATTLE_SCREEN_WIDTH, 47, g_BattleBandSolid);
    g_BattlePrim = BattleAddGradientBand(0, g_BattleDetachedSlots[slot].bands.upperY + 47, BATTLE_SCREEN_WIDTH, 32,
                                         g_BattleBandFadeOut);
    g_BattlePrim = BattleAddGradientBand(0, g_BattleDetachedSlots[slot].bands.lowerY, BATTLE_SCREEN_WIDTH, 32,
                                         g_BattleBandFadeIn);
    g_BattlePrim = BattleAddGradientBand(0, g_BattleDetachedSlots[slot].bands.lowerY + 32, BATTLE_SCREEN_WIDTH, 47,
                                         g_BattleBandSolid);
    g_BattleDetachedSlots[slot].bands.lowerY += 4;
    g_BattleDetachedSlots[slot].bands.upperY -= 4;
    g_BattleDetachedSlots[slot].bands.framesLeft--;
}

void BattleOpeningBandsTick(void) {
    s32 slot = g_BattleDetachedCursor;

    switch (g_BattleDetachedSlots[slot].bands.state) {
    case 0:
        g_BattleDetachedSlots[slot].bands.framesLeft = 21;
        g_BattleDetachedSlots[slot].bands.lowerY = 87;
        g_BattleDetachedSlots[slot].bands.upperY = 8;
        g_BattleDetachedSlots[slot].bands.state++;
        /* fallthrough */
    case 1:
        BattleOpeningBandsStep(slot);
        break;
    }
}

static POLY_G4* BattleAddGradientBand(s16 x, s16 y, s16 w, s16 h, u8* colors) {
    DR_MODE* dr0 = g_BattlePrim;
    DR_MODE* dr1;
    POLY_G4* poly;

    SetDrawMode(dr0, 1, 0, 2 << 5, NULL);
    dr1 = dr0 + 12;
    SetDrawMode(dr1, 1, 0, 1 << 5, NULL);
    poly = (POLY_G4*)(dr0 + 72);
    SetPolyG4(poly);
    SetSemiTrans(poly, 1);
    setRGB0(poly, colors[0], colors[0], colors[0]);
    setRGB1(poly, colors[0], colors[0], colors[0]);
    setRGB2(poly, colors[1], colors[1], colors[1]);
    setRGB3(poly, colors[1], colors[1], colors[1]);
    setXY4(poly, x, y, x + w, y, x, y + h, x + w, y + h);
    addPrim((u32*)g_cDb->otFront, dr1);
    addPrim((u32*)g_cDb->otFront, poly);
    addPrim((u32*)g_cDb->otFront, dr0);
    poly++;
    return poly;
}

u_long* BattleAddScreenFlash(u8 r, u8 g, u8 b) { return BattleAddScreenFill(r, g, b, 1, (u_long*)g_cDb->otFront); }

static u_long* BattleAddScreenDarken(u8 r, u8 g, u8 b) {
    return BattleAddScreenFill(r, g, b, 2, (u_long*)g_cDb->otScreen);
}

static u_long* BattleAddScreenFill(u8 r, u8 g, u8 b, s32 abr, u_long* ot) {
    DR_MODE* drMode;
    POLY_F4* poly;

    drMode = g_BattlePrim;
    SetDrawMode(drMode, 1, 0, (abr & 3) << 5, NULL);
    poly = (POLY_F4*)(drMode + 24);
    SetPolyF4(poly);
    SetSemiTrans(poly, 1);
    poly->r0 = r;
    poly->g0 = g;
    poly->b0 = b;
    poly->x0 = 0;
    poly->y0 = 8;
    poly->x1 = BATTLE_SCREEN_WIDTH;
    poly->y1 = 8;
    poly->x2 = 0;
    poly->y2 = BATTLE_VIEW_HEIGHT;
    poly->x3 = BATTLE_SCREEN_WIDTH;
    poly->y3 = BATTLE_VIEW_HEIGHT;
    addPrim(ot, poly);
    addPrim(ot, drMode);
    return (u_long*)(poly + 1);
}
