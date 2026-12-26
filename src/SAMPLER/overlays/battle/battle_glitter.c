//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include <libetc.h>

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
    g_BattlePrim = BattleEffectSpriteAdd((BattleSpriteDesc*)getScratchAddr(0), g_CurrentDb->ot, 12, g_BattlePrim);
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

// v: row of the texture
static inline void BattleSpawnGlitter(s32 actor, s32 v, s32 clut) {
    BattleGlitterSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleGlitterTick)].glitter;

    slot->actor = actor;
    slot->part = 0;
    slot->v = v;
    slot->clut = clut;
}

void BattleSpawnCureGlitter(s32 actor, s32 callbackArg) { BattleSpawnGlitter(actor, 0, EFFECT_CLUT(0)); }

void BattleSpawnHiPotionGlitter(s32 actor, s32 callbackArg) { BattleSpawnGlitter(actor, 32, EFFECT_CLUT(1)); }

void BattleSpawnCuraGlitter(s32 actor, s32 callbackArg) { BattleSpawnGlitter(actor, 64, EFFECT_CLUT(5)); }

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

void BattleSpawnRegenGlitter(s32 actor, s32 callbackArg) { BattleSpawnGlitter(actor, 96, EFFECT_CLUT(2)); }

void BattleSpawnEtherGlitter(s32 actor, s32 callbackArg) { BattleSpawnGlitter(actor, 0, EFFECT_CLUT(9)); }

void BattleSpawnTurboEtherGlitter(s32 actor, s32 callbackArg) { BattleSpawnGlitter(actor, 32, EFFECT_CLUT(4)); }

void BattleSpawnPhoenixDownGlitter(s32 actor, s32 callbackArg) { BattleSpawnGlitter(actor, 32, EFFECT_CLUT(3)); }

// The healing effects reach up to four targets at once, more of them one after the other.
// Potions share the effects of the spells.
void BattleMagicCure(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnCureGlitter);
    BattlePlaySoundCentered(SFX_CURE);
}

void BattleItemHiPotion(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnHiPotionGlitter);
    BattlePlaySoundCentered(SFX_HI_POTION);
}

void BattleMagicCura(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnCuraGlitter);
    BattlePlaySoundCentered(SFX_CURA);
}

// Nothing calls this one, BattleMagicShortGlitter, BattleMagicRegen, BattleItemTurboEther and BattleItemPhoenixDown.
// The names of the last three come from the final game, where these colours belong to them.
void BattleMagicMixedGlitter(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnMixedGlitter);
}

void BattleMagicShortGlitter(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnShortGlitter);
}

void BattleMagicRegen(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnRegenGlitter);
}

void BattleItemEther(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnEtherGlitter);
    BattlePlaySoundCentered(SFX_ETHER);
}

void BattleItemTurboEther(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnTurboEtherGlitter);
}

void BattleItemPhoenixDown(s32 targetMask, s32 callbackArg) {
    MagicAnimationRegister(targetMask, callbackArg, BattleCountSetBits(targetMask) >= 5 ? 10 : 0,
                           BattleSpawnPhoenixDownGlitter);
}
