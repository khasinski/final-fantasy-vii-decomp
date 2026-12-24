//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include <libetc.h>
#undef BOX

u8 g_BattleGlitterFrameU[9] = {0, 32, 64, 96, 128, 160, 192, 224, 0};
u16 g_BattleGlitterCluts[5] = {EFFECT_CLUT(0), EFFECT_CLUT(1), EFFECT_CLUT(5), EFFECT_CLUT(2), EFFECT_CLUT(3)};

void BattleGlitterParticleTick(void) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].glitter;
    BattleSpriteDesc* sprite = (BattleSpriteDesc*)getScratchAddr(0);

    BattleSetBillboardMatrix(&slot->pos, slot->scale, -500);
    sprite->x = sprite->y = -16;
    sprite->u = g_BattleGlitterFrameU[slot->frame];
    sprite->v = slot->v;
    sprite->w = 31;
    sprite->h = 31;
    sprite->tpage = 0x3A;
    sprite->clut = slot->clut;
    *(u32*)&sprite->r = 0x2E808080;
    g_BattlePrim = BattleEffectSpriteAdd((BattleSpriteDesc*)getScratchAddr(0), g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (slot->frame++ >= 8) {
            slot->id = -1;
        }
    }
}

// Scatters two particles a frame over the parts of an actor.
void BattleGlitterTick(void) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].glitter;
    BattleGlitterSlot* particle;
    s32 i;

    if (g_BattlePaused == 0) {
        for (i = 0; i < 2; i++) {
            slot->part = (slot->part + (rand() & 3) + 1) % g_BattleModels[slot->actor].numBones;
            particle = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterParticleTick)].glitter;
            BattleGetPartPosition(slot->actor, slot->part, &particle->pos);
            particle->pos.vx += rand() % 500 - 250;
            particle->pos.vy += rand() % 500 - 250;
            particle->pos.vz += rand() % 500 - 250;
            particle->v = slot->v;
            particle->clut = slot->clut;
            particle->scale = (rand() & 0xFFF) + 0x1000;
        }
        if (++slot->frame >= 30) {
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = slot->actor;
            slot->id = -1;
        }
    }
}

// BattleGlitterTick where every particle takes one of three pictures and of five palettes at random.
void BattleMixedGlitterTick(void) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].glitter;
    BattleGlitterSlot* particle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        particle = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterParticleTick)].glitter;
        slot->part = (slot->part + (rand() & 3) + 1) % g_BattleModels[slot->actor].numBones;
        BattleGetPartPosition(slot->actor, slot->part, &particle->pos);
        particle->pos.vx += rand() % 500 - 250;
        particle->pos.vy += rand() % 500 - 250;
        particle->pos.vz += rand() % 500 - 250;
        particle->v = (rand() % 3) * 32;
        particle->clut = g_BattleGlitterCluts[rand() % LEN(g_BattleGlitterCluts)];
        particle->scale = (rand() & 0xFFF) + 0x1000;
    }
    if (++slot->frame >= 30) {
        *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = slot->actor;
        slot->id = -1;
    }
}

// BattleGlitterTick for half the time, with two kinds of particles.
void BattleShortGlitterTick(void) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].glitter;
    BattleGlitterSlot* particle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        particle = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterParticleTick)].glitter;
        slot->part = (slot->part + (rand() & 3) + 1) % g_BattleModels[slot->actor].numBones;
        BattleGetPartPosition(slot->actor, slot->part, &particle->pos);
        particle->pos.vx += (rand() & 500) - 250;
        particle->pos.vy += (rand() & 500) - 250;
        particle->pos.vz += (rand() & 500) - 250;
        particle->v = (rand() & 1) * 96 + 32;
        particle->clut = EFFECT_CLUT(2);
        particle->scale = (rand() & 0xFFF) + 0x1000;
    }
    if (slot->frame++ >= 15) {
        *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = slot->actor;
        slot->id = -1;
    }
}

void BattleSpawnCureGlitter(s32 actor, s32 callbackArg) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
    slot->v = 0;
    slot->clut = EFFECT_CLUT(0);
}

void BattleSpawnCure2Glitter(s32 actor, s32 callbackArg) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
    slot->v = 32;
    slot->clut = EFFECT_CLUT(1);
}

void BattleSpawnCure3Glitter(s32 actor, s32 callbackArg) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
    slot->v = 64;
    slot->clut = EFFECT_CLUT(5);
}

void BattleSpawnMixedGlitter(s32 actor, s32 callbackArg) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleMixedGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
}

void BattleSpawnShortGlitter(s32 actor, s32 callbackArg) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleShortGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
}

void BattleSpawnGlitter2(s32 actor, s32 callbackArg) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
    slot->v = 96;
    slot->clut = EFFECT_CLUT(2);
}

void BattleSpawnEtherGlitter(s32 actor, s32 callbackArg) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
    slot->v = 0;
    slot->clut = EFFECT_CLUT(9);
}

void BattleSpawnGlitter4(s32 actor, s32 callbackArg) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
    slot->v = 32;
    slot->clut = EFFECT_CLUT(4);
}

void BattleSpawnGlitter3(s32 actor, s32 callbackArg) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
    slot->v = 32;
    slot->clut = EFFECT_CLUT(3);
}

// The healing effects reach up to four targets at once, more of them one after the other.
// Potions share the effects of the spells.
void BattleMagicCure(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnCureGlitter);
    BattlePlaySoundCentered(SFX_CURE);
}

void BattleMagicCure2(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnCure2Glitter);
    BattlePlaySoundCentered(SFX_HI_POTION);
}

void BattleMagicCure3(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnCure3Glitter);
    BattlePlaySoundCentered(SFX_CURA);
}

void BattleMagicMixedGlitter(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnMixedGlitter);
}

void BattleMagicShortGlitter(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnShortGlitter);
}

void BattleMagicGlitter2(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0, BattleSpawnGlitter2);
}

void BattleItemEther(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnEtherGlitter);
    BattlePlaySoundCentered(SFX_ETHER);
}

void BattleMagicGlitter4(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0, BattleSpawnGlitter4);
}

void BattleMagicGlitter3(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0, BattleSpawnGlitter3);
}
