//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Lv5 Death (レベル5デス / Level 5 Death).

#define LV5DETH_PAGE_SIZE 0xC000

#define TARGET_LIFETIME 45
#define FADE_IN_FRAMES 8
#define FADE_OUT_START_FRAME 37
#define RESULT_POPUP_FRAME 35

#define FAR_DEPTH_PER_FRAME 320
#define FAR_DEPTH_MAX 2560
#define SCREEN_FADE_LIFETIME 53

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    u16 Scale;
    union {
        s16 TargetIndex;       // ring / sprite / attach effects
        s16 FadeOutStartFrame; // screen-fade effect only
    } u;
    char pad[0x10];
} Lv5DeathData;

extern Lv5DeathData g_BattleEffectSlots[];

// Flat 16-point ring of radius 976 lying in the XY plane at z = -21.

static void Lv5DeathMainSetup(s32 targetMask, s32 callbackArg);

// 8bpp TIM + 256-colour CLUT, uploaded on setup
u_long lv5deth_texture[] = {
#include "magic_lv5deth/lv5deth_texture.inc"
};
s32 lv5deth_ring_model[] = {
#include "magic_lv5deth/lv5deth_ring_model.inc"
};
SpriteRenderDesc lv5deth_sprite_desc = {&lv5deth_texture[16456], {128, 128, 128, 46}, 0, 0};
u8 lv5deth_prim_buffer[2][LV5DETH_PAGE_SIZE];
void* lv5deth_buffer_ptr;
Lv5DeathData* lv5deth_flip_effect; // slot running Lv5DeathDoubleBufferFlip
s32 lv5deth_targets_remaining;

static void Lv5DeathDoubleBufferFlip(void) {
    u8* buf;

    buf = lv5deth_prim_buffer[1];
    if (g_dbIndex == 0) {
        buf = lv5deth_prim_buffer[0];
    }
    lv5deth_buffer_ptr = buf;
    if (g_BattleEffectCount < 2) {
        *(s32*)lv5deth_flip_effect = EFFECT_DONE;
    }
}

void MAGIC_Lv5Death(s32 targetMask, s32 callbackArg) { Lv5DeathMainSetup(targetMask, callbackArg); }

static void Lv5DeathRenderRing(void) {
    // Not used: BattleSetBillboardMatrix does the work for which other effects keep these three.
    SVECTOR unusedRotation;
    MATRIX unusedMatrix;
    VECTOR unusedScale; // see above
    Lv5DeathData* effect;
    s32 scale;
    s32 frame;
    ModelRenderDesc* desc;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    scale = effect->Scale << 16;
    BattleSetBillboardMatrix(&effect->Pos, scale >> 16, -(scale >> 19));

    desc = (ModelRenderDesc*)getScratchAddr(0);
    desc->model = lv5deth_ring_model;
    desc->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    desc->uvOffset = 0;
    desc->color = 0x800;
    desc->tpage = 0;
    desc->clut = 0;

    frame = effect->AnimationFrame;
    if (frame < FADE_IN_FRAMES) {
        frame <<= 8;
        desc->color = 0x1000 - frame;
    } else if (frame >= FADE_OUT_START_FRAME) {
        desc->color = (frame << 8) - 0x1D00;
    }

    SetFarColor(0, 0, 0);
    lv5deth_buffer_ptr = BattleModelAddPrims(desc, g_cDb->ot, 12, lv5deth_buffer_ptr);

    if (effect->AnimationFrame >= TARGET_LIFETIME) {
        effect->StartFrame = EFFECT_DONE;
    }
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

static void Lv5DeathRenderTargetSprite(void) {
    Lv5DeathData* effect;
    s32 frame;
    u8 intensity;
    s16 scale;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    lv5deth_sprite_desc.frameIndex = effect->AnimationFrame & 7;

    frame = effect->AnimationFrame;
    if (frame < FADE_IN_FRAMES) {
        intensity = frame * 16;
    } else if (frame >= FADE_OUT_START_FRAME) {
        intensity = -128 - ((frame - FADE_OUT_START_FRAME) * 16);
    } else {
        intensity = 128;
    }
    lv5deth_sprite_desc.color.r = lv5deth_sprite_desc.color.g = lv5deth_sprite_desc.color.b = intensity;

    scale = effect->Scale;
    BattleSetBillboardMatrix(&effect->Pos, scale, -(scale >> 2));
    lv5deth_buffer_ptr = BattleSpriteAnimAdd(&lv5deth_sprite_desc, g_cDb->ot, 12, lv5deth_buffer_ptr);

    if (effect->AnimationFrame >= TARGET_LIFETIME) {
        effect->StartFrame = EFFECT_DONE;
        lv5deth_targets_remaining--;
    }
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == RESULT_POPUP_FRAME) {
            BattleQueueTargetImpact(effect->u.TargetIndex);
        }
        effect->AnimationFrame++;
    }
}

static void Lv5DeathScreenFade(void) {
    Lv5DeathData* effect;
    s32 farDepth;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (effect->AnimationFrame < FADE_IN_FRAMES) {
        g_BattleStageTint.color.r = g_BattleStageTint.color.g = g_BattleStageTint.color.b = 0;
        farDepth = effect->AnimationFrame * FAR_DEPTH_PER_FRAME;
    } else if (lv5deth_targets_remaining <= 0) {
        if (effect->u.FadeOutStartFrame == 0) {
            effect->u.FadeOutStartFrame = effect->AnimationFrame;
        }
        farDepth = FAR_DEPTH_MAX - (effect->AnimationFrame - effect->u.FadeOutStartFrame) * FAR_DEPTH_PER_FRAME;
    } else {
        farDepth = FAR_DEPTH_MAX;
    }

    if (effect->AnimationFrame >= SCREEN_FADE_LIFETIME) {
        farDepth = 0;
        effect->StartFrame = EFFECT_DONE;
    }

    g_BattleStageTint.level = farDepth;
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

static void Lv5DeathAttachToTarget(s32 target, s32 callbackArg) {
    Lv5DeathData* effect;
    Lv5DeathData* ring;

    effect = &g_BattleEffectSlots[BattleEffectRegister(Lv5DeathRenderTargetSprite)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Pos);
    effect->Scale = 0x1CCC;
    effect->u.TargetIndex = target;

    ring = &g_BattleEffectSlots[BattleEffectRegister(Lv5DeathRenderRing)];
    ring->Pos = effect->Pos;
    ring->Scale = 0x13DC;

    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->Pos), SFX_LV5DETH);
}

static void Lv5DeathMainSetup(s32 targetMask, s32 callbackArg) {
    Lv5DeathData* effect;
    s32 count;
    s32 i;

    lv5deth_flip_effect = &g_BattleEffectSlots[BattleEffectRegister(Lv5DeathDoubleBufferFlip)];
    BattleSetLoadTimToVram(lv5deth_texture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(Lv5DeathScreenFade)];
    effect->u.FadeOutStartFrame = 0;
    MagicAnimationRegister(targetMask, callbackArg, 2, Lv5DeathAttachToTarget);

    i = 0;
    count = 0;
    while (i < NUM_BATTLE_ACTOR) {
        if ((targetMask >> i++) & 1) {
            count++;
        }
    }
    lv5deth_targets_remaining = count;
}
