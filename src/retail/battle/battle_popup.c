//! PSYQ=3.3 CC1=2.6.3 COMM=true
// Death effects, status changes of models and loading of effects in the retail release.
#include "battle/battle_private.h"
#include <libetc.h>

POLY_G4* BattleAddGradientBand(s16 x, s16 y, s16 w, s16 h, u8* colors);
u_long* BattleAddScreenDarken(u8 r, u8 g, u8 b);
u_long* BattleAddScreenFill(u8 r, u8 g, u8 b, s32 abr, u_long* ot);
void BattleModelScaleTick(void);
void* BattleAddRainSplash(OT_TYPE* ot, s16 texture);
void* BattleAddRainDrop(OT_TYPE** ot);
void BattlePlayDeathSound(u8 actor, s16 sound, u8 enabled);
void BattleDeathFadeStep(u8 slot);

void BattleDeathFadeTick(void) {
    s32 actor;

    switch (g_BattleEffectSlots[g_BattleEffectCursor].death.state) {
    case 0:
        g_BattleEffectSlots[g_BattleEffectCursor].death.framesLeft = 14;
        g_BattleEffectSlots[g_BattleEffectCursor].death.state++;
        actor = g_BattleEffectSlots[g_BattleEffectCursor].death.actor;
        BattlePlayDeathSound(actor, SFX_ENEMY_DEATH, g_BattleEffectSlots[g_BattleEffectCursor].death.playSound);
        g_BattleModels[actor].colorR = 248;
        g_BattleModels[actor].colorG = 0;
        g_BattleModels[actor].colorB = 0;
        g_BattleModels[actor].blendAlpha = 0x800;
        BattleModelSetSemiTransparent(actor);
        /* fallthrough */
    case 1:
        BattleDeathFadeStep(g_BattleEffectCursor);
        break;
    }
}

// Every bone flies apart, spinning.
void BattleDeathBreakApartStep(u8 slot) {
    s32 actor = g_BattleMovementSlots[slot].death.actor;
    s32 i;

    if (g_BattleMovementSlots[slot].death.framesLeft == 0) {
        g_BattleMovementSlots[slot].death.id = -1;
        g_BattleModels[actor].specialFlags &= ~BATTLE_MODEL_LOADED;
        g_BattleActorStates[actor].flags &= ~ACTOR_DYING;
        g_BattleModels[actor].ready = 1;
        BattleModelResetPose(actor);
    } else {
        g_BattleModels[actor].blendAlpha += 128;
        if (g_BattleModels[actor].colorR != 0) {
            g_BattleModels[actor].colorR -= 16;
        }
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

void BattleDeathBreakApartTick(void) {
    s32 actor;

    switch (g_BattleMovementSlots[g_BattleMovementCursor].death.state) {
    case 0:
        g_BattleMovementSlots[g_BattleMovementCursor].death.framesLeft = 14;
        g_BattleMovementSlots[g_BattleMovementCursor].death.state++;
        actor = g_BattleMovementSlots[g_BattleMovementCursor].death.actor;
        BattlePlayDeathSound(actor, SFX_ENEMY_DEATH, g_BattleMovementSlots[g_BattleMovementCursor].death.playSound);
        g_BattleModels[actor].blendAlpha = 0x800;
        g_BattleModels[actor].colorR = g_BattleMovementSlots[g_BattleMovementCursor].death.red;
        g_BattleModels[actor].colorG = 0;
        g_BattleModels[actor].colorB = 0;
        BattleModelSetSemiTransparent(actor);
        /* fallthrough */
    case 1:
        BattleDeathBreakApartStep(g_BattleMovementCursor);
        break;
    }
}

// Melts into the ground.
void BattleDeathMeltStep(u8 slot) {
    s32 actor = g_BattleEffectSlots[slot].death.actor;

    if (g_BattleEffectSlots[slot].death.framesLeft == 0) {
        g_BattleEffectSlots[slot].death.id = -1;
        g_BattleModels[actor].specialFlags &= ~BATTLE_MODEL_LOADED;
        g_BattleActorStates[actor].flags &= ~ACTOR_DYING;
        g_BattleModels[actor].ready = 1;
        BattleModelResetPose(actor);
    } else {
        g_BattleModels[actor].blendAlpha += 128;
        g_BattleModels[actor].colorR -= 16;
        g_BattleActorStates[actor].scaleX += 256;
        g_BattleActorStates[actor].scaleY -= 256;
        g_BattleActorStates[actor].scaleZ += 256;
        g_BattleEffectSlots[slot].death.framesLeft--;
    }
}

void BattleDeathMeltTick(void) {
    s32 actor;

    switch (g_BattleEffectSlots[g_BattleEffectCursor].death.state) {
    case 0:
        g_BattleEffectSlots[g_BattleEffectCursor].death.framesLeft = 14;
        g_BattleEffectSlots[g_BattleEffectCursor].death.state++;
        actor = g_BattleEffectSlots[g_BattleEffectCursor].death.actor;
        BattlePlayDeathSound(actor, SFX_ENEMY_DEATH, g_BattleEffectSlots[g_BattleEffectCursor].death.playSound);
        g_BattleModels[actor].colorR = 248;
        g_BattleModels[actor].colorG = 0;
        g_BattleModels[actor].colorB = 0;
        g_BattleModels[actor].blendAlpha = 0x800;
        BattleModelSetSemiTransparent(actor);
        /* fallthrough */
    case 1:
        BattleDeathMeltStep(g_BattleEffectCursor);
        break;
    }
}

void BattleDeathShakeTick(void) {
    s16 framesLeft = g_BattleDetachedSlots[g_BattleDetachedCursor].modelShake.framesLeft;
    s32 actor = g_BattleDetachedSlots[g_BattleDetachedCursor].modelShake.actor;
    s32 slot = g_BattleDetachedCursor;

    if (framesLeft == 0) {
        g_BattleDetachedSlots[slot].base.id = -1;
        return;
    }
    if (framesLeft == 58 || framesLeft == 64) {
        g_BattlePrim = BattleAddScreenFlash(250, 250, 250);
    }
    if (g_BattleDetachedSlots[slot].modelShake.framesLeft & 1) {
        g_BattleModels[actor].rootTrans.vz = g_BattleDetachedSlots[slot].modelShake.baseZ + 64;
    } else {
        g_BattleModels[actor].rootTrans.vz = g_BattleDetachedSlots[slot].modelShake.baseZ - 64;
    }
    g_BattleDetachedSlots[slot].modelShake.framesLeft--;
}

// A boss shakes and flashes for two seconds, then is gone.
void BattleDeathBossStep(u8 slot) {
    s32 actor = g_BattleEffectSlots[slot].death.actor;

    if (g_BattleEffectSlots[slot].death.framesLeft == 1) {
        g_BattleEffectSlots[slot].death.id = -1;
        g_BattleModels[actor].specialFlags &= ~BATTLE_MODEL_LOADED;
        g_BattleActorStates[actor].flags &= ~ACTOR_DYING;
        g_BattleModels[actor].ready = 1;
        g_BattleModels[actor].colorR = 0;
        g_BattleModels[actor].blendAlpha = 0x1000;
        BattleModelResetPose(actor);
    } else {
        g_BattleModels[actor].blendAlpha += 32;
        g_BattleModels[actor].colorR -= 4;
        g_BattleEffectSlots[slot].death.framesLeft--;
    }
}

void BattleDeathBossTick(void) {
    s32 actor;
    s32 slot;

    switch (g_BattleEffectSlots[g_BattleEffectCursor].death.state) {
    case 0:
        g_BattleEffectSlots[g_BattleEffectCursor].death.framesLeft = 64;
        g_BattleEffectSlots[g_BattleEffectCursor].death.state++;
        actor = g_BattleEffectSlots[g_BattleEffectCursor].death.actor;
        BattlePlayDeathSound(actor, SFX_1C0, g_BattleEffectSlots[g_BattleEffectCursor].death.playSound);
        slot = BattleDetachedRegister(BattleDeathShakeTick);
        g_BattleDetachedSlots[slot].modelShake.actor = actor;
        g_BattleDetachedSlots[slot].modelShake.framesLeft = 64;
        g_BattleDetachedSlots[slot].modelShake.baseZ = g_BattleModels[actor].rootTrans.vz;
        g_BattleModels[actor].colorR = 255;
        g_BattleModels[actor].colorG = 0;
        g_BattleModels[actor].colorB = 0;
        g_BattleModels[actor].blendAlpha = 0x800;
        BattleModelSetSemiTransparent(actor);
        /* fallthrough */
    case 1:
        BattleDeathBossStep(g_BattleEffectCursor);
        break;
    }
}

// Morphed into an item: spins, squeezed flat, and turns white.
void BattleDeathMorphStep(u8 slot) {
    s32 actor = g_BattleEffectSlots[slot].death.actor;

    if (g_BattleEffectSlots[slot].death.framesLeft == 0) {
        g_BattleEffectSlots[slot].death.id = -1;
        g_BattleModels[actor].specialFlags &= ~BATTLE_MODEL_LOADED;
        g_BattleActorStates[actor].flags &= ~ACTOR_DYING;
        g_BattleModels[actor].ready = 1;
    } else {
        g_BattleModels[actor].blendAlpha += 128;
        g_BattleModels[actor].colorR -= 8;
        g_BattleModels[actor].colorG -= 8;
        g_BattleModels[actor].colorB -= 8;
        g_BattleActorStates[actor].scaleX = 0;
        g_BattleActorStates[actor].scaleY = 0x1000;
        g_BattleActorStates[actor].scaleZ = 0x1000;
        g_BattleModels[actor].rootRot.vy += 256;
        g_BattleEffectSlots[slot].death.framesLeft--;
    }
}

void BattleDeathMorphTick(void) {
    s32 actor;

    switch (g_BattleEffectSlots[g_BattleEffectCursor].death.state) {
    case 0:
        g_BattleEffectSlots[g_BattleEffectCursor].death.framesLeft = 16;
        g_BattleEffectSlots[g_BattleEffectCursor].death.state++;
        actor = g_BattleEffectSlots[g_BattleEffectCursor].death.actor;
        BattlePlayDeathSound(actor, SFX_ENEMY_DEATH, g_BattleEffectSlots[g_BattleEffectCursor].death.playSound);
        g_BattleModels[actor].colorR = 128;
        g_BattleModels[actor].colorG = 128;
        g_BattleModels[actor].colorB = 128;
        g_BattleModels[actor].blendAlpha = 0;
        BattleModelSetSemiTransparent(actor);
        /* fallthrough */
    case 1:
        BattleDeathMorphStep(g_BattleEffectCursor);
        break;
    }
}

// Killed outright: rises, flat, and turns white.
void BattleDeathRiseStep(u8 slot) {
    s32 actor = g_BattleEffectSlots[slot].death.actor;

    if (g_BattleEffectSlots[slot].death.framesLeft == 0) {
        g_BattleEffectSlots[slot].death.id = -1;
        g_BattleModels[actor].specialFlags &= ~BATTLE_MODEL_LOADED;
        g_BattleActorStates[actor].flags &= ~ACTOR_DYING;
        g_BattleModels[actor].ready = 1;
    } else {
        g_BattleModels[actor].blendAlpha += 128;
        g_BattleModels[actor].colorR -= 8;
        g_BattleModels[actor].colorG -= 8;
        g_BattleModels[actor].colorB -= 8;
        g_BattleActorStates[actor].scaleX = 0x1000;
        g_BattleActorStates[actor].scaleY = 0x1000;
        g_BattleActorStates[actor].scaleZ = 0;
        g_BattleModels[actor].rootTrans.vy -= 128;
        g_BattleEffectSlots[slot].death.framesLeft--;
    }
}

void BattleDeathRiseTick(void) {
    s32 actor;

    switch (g_BattleEffectSlots[g_BattleEffectCursor].death.state) {
    case 0:
        g_BattleEffectSlots[g_BattleEffectCursor].death.framesLeft = 16;
        g_BattleEffectSlots[g_BattleEffectCursor].death.state++;
        actor = g_BattleEffectSlots[g_BattleEffectCursor].death.actor;
        BattlePlayDeathSound(actor, SFX_ENEMY_DEATH, g_BattleEffectSlots[g_BattleEffectCursor].death.playSound);
        g_BattleModels[actor].colorR = 128;
        g_BattleModels[actor].colorG = 128;
        g_BattleModels[actor].colorB = 128;
        g_BattleModels[actor].blendAlpha = 0;
        BattleModelSetSemiTransparent(actor);
        /* fallthrough */
    case 1:
        BattleDeathRiseStep(g_BattleEffectCursor);
        break;
    }
}

void BattleFadeToBlackTick(void) {
    switch (g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.state) {
    case 0:
        g_BattleScreenFadeR = 0;
        g_BattleScreenFadeG = 0;
        g_BattleScreenFadeB = 0;
        g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.state = 1;
        g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.framesLeft = 15;
        g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.colorStep = 16;
        g_BattleScreenFadeActive = 1;
        g_BattlePrim = BattleAddScreenDarken(g_BattleScreenFadeR, g_BattleScreenFadeG, g_BattleScreenFadeB);
        g_BattleScreenFadeG = g_BattleScreenFadeB = g_BattleScreenFadeR +=
            g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.colorStep;
        g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.framesLeft--;
        break;
    case 1:
        if (g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.framesLeft == 0) {
            g_BattleScreenFadeR = 255;
            g_BattleScreenFadeG = 255;
            g_BattleScreenFadeB = 255;
            g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.state = 2;
            g_BattlePrim = BattleAddScreenDarken(g_BattleScreenFadeR, g_BattleScreenFadeG, g_BattleScreenFadeB);
            SetDispMask(0);
        } else {
            g_BattlePrim = BattleAddScreenDarken(g_BattleScreenFadeR, g_BattleScreenFadeG, g_BattleScreenFadeB);
            g_BattleScreenFadeG = g_BattleScreenFadeB = g_BattleScreenFadeR +=
                g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.colorStep;
            g_BattleDetachedSlots[g_BattleDetachedCursor].screenFade.framesLeft--;
        }
        break;
    case 2:
        g_BattlePrim = BattleAddScreenDarken(g_BattleScreenFadeR, g_BattleScreenFadeG, g_BattleScreenFadeB);
        SetDispMask(0);
        break;
    }
}

void BattleOpeningBandsStep(s16 slot) {
    if (g_BattleDetachedSlots[slot].bands.framesLeft == 0) {
        g_BattleDetachedSlots[slot].base.id = -1;
        return;
    }
    g_BattlePrim = BattleAddGradientBand(0, g_BattleDetachedSlots[slot].bands.upperY, 320, 47, g_BattleBandSolid);
    g_BattlePrim =
        BattleAddGradientBand(0, g_BattleDetachedSlots[slot].bands.upperY + 47, 320, 32, g_BattleBandFadeOut);
    g_BattlePrim = BattleAddGradientBand(0, g_BattleDetachedSlots[slot].bands.lowerY, 320, 32, g_BattleBandFadeIn);
    g_BattlePrim = BattleAddGradientBand(0, g_BattleDetachedSlots[slot].bands.lowerY + 32, 320, 47, g_BattleBandSolid);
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
    case 1:
        BattleOpeningBandsStep(slot);
        break;
    }
}

// colors: grey levels of the top and the bottom edge
POLY_G4* BattleAddGradientBand(s16 x, s16 y, s16 w, s16 h, u8* colors) {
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
    addPrim((u32*)g_cDb->otScreen, dr1);
    addPrim((u32*)g_cDb->otScreen, poly);
    addPrim((u32*)g_cDb->otScreen, dr0);
    poly++;
    return poly;
}

u_long* BattleAddScreenFlash(u8 r, u8 g, u8 b) { return BattleAddScreenFill(r, g, b, 1, (u_long*)&g_cDb->otFront[1]); }

u_long* BattleAddScreenDarken(u8 r, u8 g, u8 b) { return BattleAddScreenFill(r, g, b, 2, (u_long*)&g_cDb->otScreen); }

u_long* BattleAddScreenFill(u8 r, u8 g, u8 b, s32 abr, u_long* ot) {
    DR_MODE* drMode = g_BattlePrim;
    POLY_F4* poly;

    SetDrawMode(drMode, 1, 0, (abr & 3) << 5, NULL);
    poly = (POLY_F4*)(drMode + 24);
    SetPolyF4(poly);
    SetSemiTrans(poly, 1);
    setRGB0(poly, r, g, b);
    setXY4(poly, 0, 8, 320, 8, 0, 166, 320, 166);
    addPrim(ot, poly);
    addPrim(ot, drMode);
    return (u_long*)(poly + 1);
}

// Swaps the model of a unit for the frog's and back, following its status.
void BattleUpdateFrogModel(u8 actor) {
    BattleModelFile* file;
    s32 model;
    s32 frame;

    if (g_BattleActorStates[actor].status & STATUS_FROG) {
        if (g_BattleActorStates[actor].flags & ACTOR_FROG) {
            return;
        }
        g_BattleActorStates[actor].flags |= ACTOR_FROG;
        g_BattleActorStates[actor].modelFile = FROG_MODEL_FILE;
        g_BattleModels[actor].animId = 5;
    } else {
        if (!(g_BattleActorStates[actor].flags & ACTOR_FROG)) {
            return;
        }
        g_BattleActorStates[actor].flags &= ~ACTOR_FROG;
        if (actor < START_ENEMY) {
            g_BattleActorStates[actor].modelFile = actor;
            BattleRestorePlayerAnimScriptsPtr();
        } else {
            g_BattleActorStates[actor].modelFile = 0;
#ifndef RETAIL_JP
            g_BattleModels[actor].ready = 1;
#endif
        }
    }
#ifdef RETAIL_JP
    g_BattleModels[actor].ready = 1;
#endif
    g_BattleModels[actor].animControlFlags |= ANIM_CTRL_RESTART;
    if (actor < START_ENEMY) {
        BattlePlayerInitModelWithSettings(actor);
        if (actor == g_BattleActingSlot) {
            if (g_BattleModels[actor].animId == 29 || g_BattleModels[actor].animId == 30 ||
                g_BattleModels[actor].animId == 31 || g_BattleModels[actor].animId == 32 ||
                g_BattleModels[actor].animId == 33) {
                g_BattleModels[actor].ready = 0;
                g_BattleModels[actor].animId = 16;
            }
        }
        model = g_BattleActorStates[actor].modelFile;
        file = g_BattleModelFiles[model];
        BattleExecuteUnitAnimScript(actor, file->settings->animScripts, file->animations, file);
    } else {
        BattleEnemyInitModelWithSettings(actor);
        BattleUpdateEnemyAnim(actor, model, frame);
    }
}

void BattleUpdateSmallScale(u8 actor) {
    s32 slot;

    if (g_BattleActorStates[actor].status & STATUS_SMALL) {
        if (!(g_BattleActorStates[actor].flags & ACTOR_SMALL)) {
            g_BattleActorStates[actor].flags |= ACTOR_SMALL;
            slot = BattleDetachedRegister(BattleModelScaleTick);
            g_BattleDetachedSlots[slot].modelScale.actor = actor;
            g_BattleDetachedSlots[slot].modelScale.framesLeft = 16;
            g_BattleDetachedSlots[slot].modelScale.scaleStep = -128;
        }
    } else {
        if (g_BattleActorStates[actor].flags & ACTOR_SMALL) {
            g_BattleActorStates[actor].flags &= ~ACTOR_SMALL;
            slot = BattleDetachedRegister(BattleModelScaleTick);
            g_BattleDetachedSlots[slot].modelScale.actor = actor;
            g_BattleDetachedSlots[slot].modelScale.framesLeft = 16;
            g_BattleDetachedSlots[slot].modelScale.scaleStep = 128;
        }
    }
}

void BattleModelScaleTick(void) {
    if (g_BattleDetachedSlots[g_BattleDetachedCursor].modelScale.framesLeft == 0) {
        g_BattleDetachedSlots[g_BattleDetachedCursor].base.id = -1;
        return;
    }
    g_BattleModels[g_BattleDetachedSlots[g_BattleDetachedCursor].modelScale.actor].scale +=
        g_BattleDetachedSlots[g_BattleDetachedCursor].modelScale.scaleStep;
    g_BattleDetachedSlots[g_BattleDetachedCursor].modelScale.framesLeft--;
}

void BattleQueuedModelScaleTick(void) {
    if (g_BattleEffectSlots[g_BattleEffectCursor].modelScale.framesLeft == 0) {
        g_BattleEffectSlots[g_BattleEffectCursor].base.id = -1;
        g_BattleModels[g_BattleEffectSlots[g_BattleEffectCursor].modelScale.actor].ready = 1;
        return;
    }
    g_BattleModels[g_BattleEffectSlots[g_BattleEffectCursor].modelScale.actor].scale +=
        g_BattleEffectSlots[g_BattleEffectCursor].modelScale.scaleStep;
    g_BattleEffectSlots[g_BattleEffectCursor].modelScale.framesLeft--;
}

void BattleInitRain(void) {
    StageParticles* particles = &g_BattleStage.stage.particles;
    BattleModelSub* bone = particles->bones;
    u8* state = particles->state[0];
    s32 i;

    for (i = 0; i < NUM_RAIN_DROPS; i++, bone++, state += 2) {
        bone->trans.vx = (BattleGetRndU16() & 0x3FFF) - 0x2000;
        bone->trans.vy = -10000 - BattleGetRndU16() / 2;
        bone->trans.vz = (BattleGetRndU16() & 0x3FFF) - 0x2000;
        bone->rot.vx = 0;
        bone->rot.vy = 0;
        bone->rot.vz = 0;
        bone->parentMatrix = &g_BattleWorldView.m;
        state[0] = 0;
        state[1] = 0;
    }
}

void BattleDrawRain(void) {
    StageParticles* particles = &g_BattleStage.stage.particles;
    BattleModelSub* bone = particles->bones;
    u8* state = particles->state[0];
    s32 i;

    for (i = 0; i < NUM_RAIN_DROPS; bone++, state += 2, i++) {
        switch (state[0]) {
        case 0:
            if (bone->trans.vy > 0) {
                state[0] = 1;
            } else {
                bone->trans.vy += 400;
            }
            break;
        case 8:
            state[0] = 0;
            bone->trans.vy = -10000 - BattleGetRndU16() / 2;
            break;
        default:
            bone->trans.vy = 0;
            break;
        }
        RotMatrixYXZ(&bone->rot, &bone->m);
        BattleUpdateMatrixWithSelfAndParentAndSetToGte(bone);
        if (state[0] == 0) {
            g_BattlePrim = BattleAddRainDrop(g_cDb->ot);
        } else {
            state[0]++;
            state[1] += 32;
            g_BattlePrim = BattleAddRainSplash(g_cDb->otShadow, state[1]);
        }
    }
}

void* BattleAddRainSplash(OT_TYPE* ot, s16 texture) {
    POLY_FT4* poly = g_BattlePrim;

    SetPolyFT4(poly);
    poly->tpage = 0x28A;
    poly->clut = GetClut(320, 510);
    setRGB0(poly, 128, 128, 128);
    RotTransPers4(&g_BattleRainSplashCorners[0], &g_BattleRainSplashCorners[1], &g_BattleRainSplashCorners[2],
                  &g_BattleRainSplashCorners[3], (s32*)&poly->x0, (s32*)&poly->x1, (s32*)&poly->x2, (s32*)&poly->x3,
                  &SCRATCH_S32(0), &SCRATCH_S32(2));
    setUV4(poly, texture, 160, texture + 32, 160, texture, 192, texture + 32, 192);
    addPrim(ot, poly);
    return poly + 1;
}

void* BattleAddRainDrop(OT_TYPE** ot) {
    s32 p;
    s32 flag;
    LINE_G2* line = g_BattlePrim;
    s32 depth;
    s32 result;
    u8 color;

    SetLineG2(line);
    RotTransPers(&g_BattleRainDropEnds[0], (s32*)&line->x0, &p, &flag);
    result = RotTransPers(&g_BattleRainDropEnds[1], (s32*)&line->x1, &p, &flag);
    color = 128;
    setRGB1(line, color, color, color);
    color = 1;
    depth = result >> 2;
    setRGB0(line, color, color, color);
    if (depth >= 2) {
        if (depth > 0x1000) {
            depth = 0x1000;
        }
    } else {
        depth = 2;
    }
    addPrim(ot[depth], line);
    return line + 1;
}

void BattleResetMessages(void) {
    s32 i;

    for (i = 0; i < LEN(g_BattleMessageQueue); i++) {
        g_BattleMessageQueue[i].stringId = -1;
    }
}

void BattleShowMessage(s32 id, s32 delay, s32 duration, s32 playSound) {
    s32 i = 0;
    s32 empty = -1;
    u8* durationPtr;
    BattleBannerMessage* slot;

    delay += 255;
    durationPtr = &g_BattleMessageQueue[0].duration;
    slot = g_BattleMessageQueue;
    for (; i < LEN(g_BattleMessageQueue); i++) {
        if (slot->stringId == empty) {
            slot->stringId = id;
            g_BattleMessageQueue[i].delay = delay;
            g_BattleMessageQueue[i].playSound = playSound;
            if (!(u8)duration) {
                *durationPtr = BattleGetMessageDuration();
            } else {
                *durationPtr = duration;
            }
            return;
        }
        durationPtr += sizeof(BattleBannerMessage);
        slot++;
    }
}

void BattleUpdateMessages(void) {
    s32 i;
    s32 j;

    g_BattleWaitFlags |= BATTLE_WAIT_MESSAGE;
    if (g_BattleMessageQueue[0].stringId != -1) {
        if (g_BattleMessageQueue[0].delay == 0) {
            if (g_BattleMessageQueue[0].playSound != 0) {
                BattlePlaySoundCentered(SFX_2D7);
                g_BattleMessageQueue[0].playSound = 0;
            }
            if (g_BattleMessageQueue[0].duration == 0) {
                g_BattleMessageQueue[0].stringId = -1;
                for (i = 0; i < LEN(g_BattleMessageQueue); i++) {
                    if (g_BattleMessageQueue[0].stringId == -1) {
                        for (j = 0; j < LEN(g_BattleMessageQueue) - 1; j++) {
                            g_BattleMessageQueue[j].stringId = g_BattleMessageQueue[j + 1].stringId;
                            g_BattleMessageQueue[j].delay = g_BattleMessageQueue[j + 1].delay;
                            g_BattleMessageQueue[j].duration = g_BattleMessageQueue[j + 1].duration;
                            g_BattleMessageQueue[j].playSound = g_BattleMessageQueue[j + 1].playSound;
                        }
                        g_BattleMessageQueue[LEN(g_BattleMessageQueue) - 1].stringId = -1;
                    }
                }
            } else {
                BattleBannerSetMessage(g_BattleMessageQueue[0].stringId);
                g_BattleMessageQueue[0].duration--;
            }
            return;
        }
        g_BattleMessageQueue[0].delay--;
    }
    BattleBannerSetMessage(-1);
    g_BattleWaitFlags &= ~BATTLE_WAIT_MESSAGE;
}

void BattleSelectPlayerModelFiles(void) {
    s32 i;
    s32 pass;
    s32 file;
    s32 actor;

    for (i = 0; i < NUM_PARTY; i++) {
        if (g_BattleData.actors[i].charId == -1) {
            g_BattlePlayerModelFiles[i].file = NO_PLAYER_MODEL_FILE;
        } else {
            switch (g_BattleData.actors[i].charId) {
            case CHAR_BARRET:
                switch (SysGetPartyPlayerStructureAddressByPartyId(i)->weapon.weaponModel & 0xF0) {
                case 0x10:
                    g_BattlePlayerModelFiles[i].file = 11;
                    break;
                case 0x20:
                    g_BattlePlayerModelFiles[i].file = 12;
                    break;
                case 0x30:
                    g_BattlePlayerModelFiles[i].file = 13;
                    break;
                default:
                    g_BattlePlayerModelFiles[i].file = 1;
                    break;
                }
                break;
            case CHAR_VINCENT:
                switch (SysGetPartyPlayerStructureAddressByPartyId(i)->weapon.weaponModel & 0xF0) {
                case 0x10:
                    g_BattlePlayerModelFiles[i].file = 14;
                    break;
                case 0x20:
                    g_BattlePlayerModelFiles[i].file = 15;
                    break;
                default:
                    g_BattlePlayerModelFiles[i].file = 7;
                    break;
                }
                break;
            default:
                if (g_BattleData.activeEncounter.setup.stageID == STAGE_ID_FINAL &&
                    g_BattleData.actors[i].charId == CHAR_CLOUD) {
                    g_BattlePlayerModelFiles[i].file = 16;
                } else {
                    g_BattlePlayerModelFiles[i].file = g_BattleData.actors[i].charId;
                }
                break;
            }
        }
        g_BattlePlayerModelFiles[i].actor = i;
    }

    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < 2; i++) {
            if (g_BattlePlayerModelFiles[i].file > g_BattlePlayerModelFiles[i + 1].file) {
                file = g_BattlePlayerModelFiles[i].file;
                g_BattlePlayerModelFiles[i].file = g_BattlePlayerModelFiles[i + 1].file;
                g_BattlePlayerModelFiles[i + 1].file = file;
                actor = g_BattlePlayerModelFiles[i].actor;
                g_BattlePlayerModelFiles[i].actor = g_BattlePlayerModelFiles[i + 1].actor;
                g_BattlePlayerModelFiles[i + 1].actor = actor;
            }
        }
    }
}

s32 BattleGetMessageDuration(void) { return Savemap.battle_msg_speed / 4 + 4; }

void BattleWaitCdrom(void) {
    while (g_BattleCdromBusy) {
        BattleCdromReadChain();
    }
}
