//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Threat: a row of sprites runs from the caster to the target.

#define FLIGHT_FRAMES 16

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 target;
    char pad[8];
} MagicThreatEffect;

extern MagicThreatEffect g_BattleEffectSlots[];

u_long g_MagicTexture[] = {
#include "magic_threat/g_MagicTexture.inc"
};
u_long g_MagicSpriteFrames[62] = {
    8227, 10, 0x10000, 256, 0xFFE0FFE0, 0, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 64, 0x7808002C, 0x400040,
    0x10000, 256, 0xFFE0FFE0, 128, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 192, 0x7808002C, 0x40003F,
    0x10000, 256, 0xFFE0FFE0, 0x400000, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 0x400040, 0x7808002C,
    0x400040, 0x10000, 256, 0xFFE0FFE0, 0x400080, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 0x4000C0,
    0x7808002C, 0x40003F, 0x10000, 256, 0xFFE0FFE0, 0x800000, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0,
    0x800040, 0x7808002C, 0x400040,
};
SpriteRenderDesc g_MagicSprite = {g_MagicSpriteFrames, {128, 128, 128, 44}, 0, 0};

static void MagicDrawSprite(void) {
    MagicThreatEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicSprite.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSprite, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->frame >= FRAME_COUNT(g_MagicSpriteFrames)) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void MagicUpdateThreat(void) {
    MagicThreatEffect* child;
    MagicThreatEffect* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSprite)];
        child->pos = effect->pos;
        child->scale = 0x2000;
        effect->frame++;
        if (effect->frame >= FLIGHT_FRAMES) {
            BattleSpawnHitSprite(effect->target, 2, 0x4000);
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void MagicAttachTarget(s32 target, s32 caster) {
    SVECTOR dest;
    MagicThreatEffect* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateThreat)];
    // the two bone lookups have the actors swapped
    BattleGetPartPosition(caster, g_BattleModels[target].boneIndices[0], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[caster].boneIndices[0], &dest);
    effect->velocity.vx = (dest.vx - effect->pos.vx) / FLIGHT_FRAMES;
    effect->velocity.vy = (dest.vy - effect->pos.vy) / FLIGHT_FRAMES;
    effect->velocity.vz = (dest.vz - effect->pos.vz) / FLIGHT_FRAMES;
    effect->target = target;
}

void MAGIC_Threat(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicAttachTarget);
    BattlePlaySoundCentered(SFX_THREAT);
}
