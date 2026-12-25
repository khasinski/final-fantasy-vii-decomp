//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include <libetc.h>
#undef BOX

u_long s_HitSpriteAnim0[50] = {
    8227, 8, 0x10000, 256, 0xFFF0FFF0, 0, 0x7E07003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 32, 0x7E07003C, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 64, 0x7E07003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 96, 0x7E07003C, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 128, 0x7E07003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 160, 0x7E07003C, 0x200020, 0x10000, 256,
    0xFFF0FFF0, 192, 0x7E07003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 224, 0x7E07003C, 0x20001F,
};
u_long s_HitSpriteAnim1[50] = {
    8227, 8, 0x10000, 256, 0xFFF0FFF0, 0x200000, 0x7DC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200020,
    0x7DC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200040, 0x7DC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0,
    0x200060, 0x7DC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200080, 0x7DC7003C, 0x200020, 0x10000, 256,
    0xFFF0FFF0, 0x2000A0, 0x7DC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x2000C0, 0x7DC7003C, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 0x2000E0, 0x7DC7003C, 0x20001F,
};
u_long s_HitSpriteAnim2[50] = {
    8227, 8, 0x10000, 256, 0xFFF0FFF0, 0x400000, 0x7D87003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x400020,
    0x7D87003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x400040, 0x7D87003C, 0x200020, 0x10000, 256, 0xFFF0FFF0,
    0x400060, 0x7D87003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x400080, 0x7D87003C, 0x200020, 0x10000, 256,
    0xFFF0FFF0, 0x4000A0, 0x7D87003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x4000C0, 0x7D87003C, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 0x4000E0, 0x7D87003C, 0x20001F,
};
u_long s_HitSpriteAnim3[] = {
#include "battle/HitSpriteAnim3.inc"
};
u_long s_HitSpriteAnim4[55] = {
    8227, 8, 0x20000, 256, 0x8FF60, 0xA00000, 0x7CC7003C, 0x200020, 256, 0xFFF0FFF0, 0xA00000, 0x7CC7003C, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 0xA00020, 0x7CC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0xA00040, 0x7CC7003C,
    0x200020, 0x10000, 256, 0xFFF0FFF0, 0xA00060, 0x7CC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0xA00080,
    0x7CC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0xA000A0, 0x7CC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0,
    0xA000C0, 0x7CC7003C, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0xA000E0, 0x7CC7003C, 0x20001F,
};
u_long s_HitSpriteAnim5[] = {
#include "battle/HitSpriteAnim5.inc"
};
SpriteAnim* g_BattleHitSpriteAnims[6] = {s_HitSpriteAnim0, s_HitSpriteAnim1, s_HitSpriteAnim2, s_HitSpriteAnim3, s_HitSpriteAnim4, s_HitSpriteAnim5};

void BattleHitSpriteTick(void) {
    BattleHitSpriteSlot* slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].hitSprite;
    SpriteRenderDesc* sprite = (SpriteRenderDesc*)getScratchAddr(0);

    sprite->frames = slot->anim;
    sprite->frameIndex = slot->frame;
    *(u32*)&sprite->color = 0x2C808080;
    BattleSetBillboardMatrix(&slot->pos, slot->scale, slot->depthBias);
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)getScratchAddr(0), g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++slot->frame >= slot->anim->frameCount) {
            slot->id = -1;
        }
    }
}

// Every other frame a glow on the ground and a sprite at a random part of the actor.
void BattleHitSpriteBurstTick(void) {
    SVECTOR pos;
    BattleHitSpriteSlot* slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].hitSprite;
    BattleHitSpriteSlot* sprite;

    if (g_BattlePaused) {
        return;
    }
    if (!(slot->frame & 1)) {
        BattleGetPartPosition(slot->actor, rand() % g_BattleModels[slot->actor].numBones, &pos);
        BattleSpawnGroundGlow(&pos);
        sprite = &g_BattleDetachedSlots[BattleDetachedRegister(BattleHitSpriteTick)].hitSprite;
        sprite->anim = g_BattleHitSpriteAnims[1];
        sprite->pos = pos;
        sprite->scale = 0x2000;
        sprite->depthBias = slot->depthBias;
    }
    slot->frame++;
    if (slot->frame >= slot->scale) {
        slot->id = -1;
    }
}

// Types 0 to 5 are single sprites, 6 is a burst of them.
void BattleSpawnHitSprite(s32 actor, s32 type, s32 scale) {
    BattleHitSpriteSlot* slot;

    switch (type) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleHitSpriteTick)].hitSprite;
        slot->anim = g_BattleHitSpriteAnims[type];
        BattleGetPartPosition(actor, g_BattleModels[actor].boneIndices[0], &slot->pos);
        slot->scale = scale;
        slot->depthBias = -g_BattleModels[actor].collisionRadius;
        break;
    case 6:
        slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleHitSpriteBurstTick)].hitSprite;
        slot->scale = 8; // number of frames
        slot->actor = actor;
        slot->depthBias = -g_BattleModels[actor].collisionRadius;
        break;
    }
}
