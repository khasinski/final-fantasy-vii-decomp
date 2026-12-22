//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Threat: a row of sprites runs from the caster to the target.

#define FLIGHT_FRAMES 16

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    SVECTOR Velocity;
    s16 Scale;
    s16 TargetIndex;
    char pad[8];
} ThreatData;

extern ThreatData g_BattleEffectSlots[];

u_long threat_texture[] = {
#include "magic_threat/threat_texture.inc"
};
u_long threat_frames[62] = {
    8227, 10, 0x10000, 256, 0xFFE0FFE0, 0, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 64, 0x7808002C, 0x400040,
    0x10000, 256, 0xFFE0FFE0, 128, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 192, 0x7808002C, 0x40003F,
    0x10000, 256, 0xFFE0FFE0, 0x400000, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 0x400040, 0x7808002C,
    0x400040, 0x10000, 256, 0xFFE0FFE0, 0x400080, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 0x4000C0,
    0x7808002C, 0x40003F, 0x10000, 256, 0xFFE0FFE0, 0x800000, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0,
    0x800040, 0x7808002C, 0x400040,
};
SpriteRenderDesc threat_sprite_desc = {threat_frames, {128, 128, 128, 44}, 0, 0};

static void ThreatRenderSprite(void) {
    ThreatData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->Pos, effect->Scale, 0);
    threat_sprite_desc.frameIndex = effect->AnimationFrame;
    g_BattlePrim = BattleSpriteAnimAdd(&threat_sprite_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame >= FRAME_COUNT(threat_frames)) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThreatAnimationUpdate(void) {
    ThreatData* child;
    ThreatData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        effect->Pos.vx += effect->Velocity.vx;
        effect->Pos.vy += effect->Velocity.vy;
        effect->Pos.vz += effect->Velocity.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(ThreatRenderSprite)];
        child->Pos = effect->Pos;
        child->Scale = 0x2000;
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= FLIGHT_FRAMES) {
            BattleSpawnHitSprite(effect->TargetIndex, 2, 0x4000);
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThreatAttachToTarget(s32 target, s32 caster) {
    SVECTOR dest;
    ThreatData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(ThreatAnimationUpdate)];
    // the two bone lookups have the actors swapped
    BattleGetPartPosition(caster, g_BattleModels[target].boneIndices[0], &effect->Pos);
    BattleGetPartPosition(target, g_BattleModels[caster].boneIndices[0], &dest);
    effect->Velocity.vx = (dest.vx - effect->Pos.vx) / FLIGHT_FRAMES;
    effect->Velocity.vy = (dest.vy - effect->Pos.vy) / FLIGHT_FRAMES;
    effect->Velocity.vz = (dest.vz - effect->Pos.vz) / FLIGHT_FRAMES;
    effect->TargetIndex = target;
}

void MAGIC_Threat(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(threat_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, ThreatAttachToTarget);
    BattlePlaySoundCentered(SFX_CONF_CAST);
}
