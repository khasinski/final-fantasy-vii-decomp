//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Ice2 (ブリザラ / Blizzara), tier 2: three spinning ice models shrink onto the
// target, then three more grow out of it.

typedef struct {
    s16 StartFrame; // growing ice: extra frames to hold at full size
    s16 AnimationFrame;
    s16 TargetIndex;
    s16 pad0;
    SVECTOR Rot;
    SVECTOR Pos;
    char pad1[8];
} BrizaraData;

extern BrizaraData g_BattleEffectSlots[];

extern u8 brizara_prim_buffer[2][MAGIC_PAGE_SIZE];
extern void* brizara_buffer_ptr;

// 4bpp TIM + four 16-colour CLUTs, uploaded on setup
u_long brizara_texture[] = {
#include "magic_brizara/brizara_texture.inc"
};
ModelRenderDesc brizara_spinning_ice_desc = {&brizara_texture[8232], MODEL_SEMI_TRANS, 0, 128, 32, 0};
ModelRenderDesc brizara_growing_ice_desc = {&brizara_texture[8232], MODEL_SEMI_TRANS, 0, 128, 32, 0};

static void BrizaraRenderSpinningIce(void) {
    MATRIX* matrix;
    VECTOR* scale;
    BrizaraData* effect;
    s32 frame;

    matrix = (MATRIX*)getScratchAddr(4);
    scale = (VECTOR*)getScratchAddr(0);
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    scale->vx = scale->vy = scale->vz = (-(effect->AnimationFrame * 0xC00) / 15) + 0xC00;
    frame = effect->AnimationFrame;
    if (frame < 5) {
        brizara_spinning_ice_desc.color = (frame << 7) / 5;
    } else {
        frame -= 5;
        if (frame < 10) {
            brizara_spinning_ice_desc.color = 0x80;
        } else {
            effect->StartFrame = EFFECT_DONE;
            return;
        }
    }
    RotMatrixYXZ(&effect->Rot, matrix);
    ScaleMatrix(matrix, scale);
    matrix->t[0] = effect->Pos.vx;
    matrix->t[1] = effect->Pos.vy;
    matrix->t[2] = effect->Pos.vz;
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    brizara_buffer_ptr = BattleModelAddPrims(&brizara_spinning_ice_desc, g_cDb->ot, 12, brizara_buffer_ptr);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        effect->Rot.vx += 0x100;
        effect->Rot.vy += 0x80;
        effect->Rot.vz += 0x40;
    }
}

static void BrizaraRenderGrowingIce(void) {
    MATRIX* matrix;
    VECTOR* scale;
    BrizaraData* effect;
    s16 hold;
    s32 frame;
    s32 fadeFrame;
    s32 holdFrame;

    matrix = (MATRIX*)getScratchAddr(4);
    scale = (VECTOR*)getScratchAddr(0);
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    frame = effect->AnimationFrame;
    if (frame < 5) {
        brizara_growing_ice_desc.color = 0x80;
        scale->vx = scale->vy = scale->vz = (frame << 11) / 5;
    } else {
        hold = effect->StartFrame;
        frame -= 5;
        if (frame < (hold + 5)) {
            brizara_growing_ice_desc.color = 0x80;
            scale->vx = scale->vy = scale->vz = 0x800;
        } else {
            holdFrame = frame - 5;
            fadeFrame = holdFrame - hold;
            if (fadeFrame < 5) {
                scale->vx = scale->vy = scale->vz = 0x800;
                brizara_growing_ice_desc.color = (-(fadeFrame << 7) / 5) + 0x80;
            } else {
                effect->StartFrame = EFFECT_DONE;
                return;
            }
        }
    }
    RotMatrixYXZ(&effect->Rot, matrix);
    ScaleMatrix(matrix, scale);
    matrix->t[0] = effect->Pos.vx;
    matrix->t[1] = effect->Pos.vy;
    matrix->t[2] = effect->Pos.vz;
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    brizara_buffer_ptr = BattleModelAddPrims(&brizara_growing_ice_desc, g_cDb->ot, 12, brizara_buffer_ptr);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

static void BrizaraSpawnIce(void) {
    BrizaraData* child;
    BrizaraData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BrizaraRenderSpinningIce)];
            child->Pos = effect->Pos;
            child->Rot.vx = child->Rot.vy = child->Rot.vz = 0;
            child = &g_BattleEffectSlots[BattleEffectRegister(BrizaraRenderSpinningIce)];
            child->Pos = effect->Pos;
            child->Rot.vx = child->Rot.vy = 0x200;
            child->Rot.vz = -0x200;
            child = &g_BattleEffectSlots[BattleEffectRegister(BrizaraRenderSpinningIce)];
            child->Pos = effect->Pos;
            child->Rot.vy = -0x200;
            child->Rot.vx = -0x200;
            child->Rot.vz = 0x200;
        }
        if (effect->AnimationFrame == 15) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BrizaraRenderGrowingIce)];
            child->StartFrame = 4;
            child->Pos = effect->Pos;
            child->Rot.vx = child->Rot.vy = child->Rot.vz = 0;
        }
        if (effect->AnimationFrame == 17) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BrizaraRenderGrowingIce)];
            child->StartFrame = 2;
            child->Pos = effect->Pos;
            child->Rot.vx = child->Rot.vy = 0x200;
            child->Rot.vz = -0x200;
        }
        if (effect->AnimationFrame == 19) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BrizaraRenderGrowingIce)];
            child->StartFrame = 0;
            child->Pos = effect->Pos;
            child->Rot.vx = child->Rot.vy = -0x200;
            child->Rot.vz = 0x200;
        }
        if (effect->AnimationFrame == 25) {
            BattleQueueTargetImpact(effect->TargetIndex);
            if (effect->AnimationFrame == 25) {
                effect->StartFrame = EFFECT_DONE;
            }
        }
        effect->AnimationFrame++;
    }
}

static void BrizaraAttachToTarget(s32 target, s32 callbackArg) {
    BrizaraData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(BrizaraSpawnIce)];
    effect->TargetIndex = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Pos);
}

static void BrizaraDoubleBufferFlip(void) {
    BrizaraData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    brizara_buffer_ptr = brizara_prim_buffer[effect->AnimationFrame];
    effect->AnimationFrame ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->StartFrame = EFFECT_DONE;
    }
}

void MAGIC_Brizara(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(brizara_texture, 0, 0, 0);
    BattleEffectRegister(BrizaraDoubleBufferFlip);
    MagicAnimationRegister(targetMask, callbackArg, 0, BrizaraAttachToTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_BattleCurrentTargetMask), SFX_BLIZZARA);
}
