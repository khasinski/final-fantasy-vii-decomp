//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include <psxsdk/inline_o.h>
#include <libetc.h>
#undef BOX

static void BattleTintModelClut(u8 actor);
static void BattleSummonTick(void);
static void BattleUpdateEffectModelAnim(void);
static void BattleLoadEffectModel(void);

u8 g_BattleEffectModelState;
u8 g_BattleMenuLocked;
s32 g_BattleShadowModel[] = {
#include "battle/g_BattleShadowModel.inc"
};
s32 g_BattleCursorModel[34] = {
    32, -63569920, 0, -77660160, 65384, -77594755, 76, -77660029, 76, 0, 0, 4, 1048584, 24, 805371903, 30875, 55551,
    1572864, 16, 805316403, 55551, 30875, 524288, 24, 805316403, 65535, 55551, 1048576, 8, 805316403, 30875, 65535,
    0, 8388608,
};
EffectModel* g_BattleEffectModel;
BattleUnitClut g_BattleUnitCluts[NUM_BATTLE_ACTOR];
u16 g_BattleTintedCluts[NUM_BATTLE_ACTOR][3][16];

void BattleStoreUnitClut(u_long* pTim, s32 unit) {
    TIM_IMAGE tim;
    s32 unused[2]; // only the stack frame shows it
    u_long* dst = (u_long*)&g_BattleUnitCluts[(u8)unit];
    s32 i;

    OpenTIM(pTim);
    ReadTIM(&tim);
    for (i = 0; i < 24; i++) {
        *dst++ = *tim.caddr++;
    }
}

void BattleUpdateModelCluts(void) {
    RECT rect;
    s32 i;

    for (i = 0; i < NUM_BATTLE_UNIT; i++) {
        BattleTintModelClut(i);
    }
    rect.x = 0;
    rect.y = 480;
    rect.w = 16;
    rect.h = 3 * NUM_BATTLE_UNIT;
    LoadImage(&rect, (u_long*)g_BattleTintedCluts);
}

// Blends the palettes of a model towards its tint; colour 0 of each is transparent.
static void BattleTintModelClut(u8 actor) {
    ClutTintScratch* scratch = (ClutTintScratch*)getScratchAddr(8);
    s16 i;
    s16 j;
    u16 color;

    SetFarColor(g_BattleModels[actor].colorR, g_BattleModels[actor].colorG, g_BattleModels[actor].colorB);
    scratch->depth = g_BattleModels[actor].blendAlpha;
    for (i = 0; i < 3; i++) {
        for (j = 1; j < 16; j++) {
            color = g_BattleUnitCluts[actor].colors[i][j];
            scratch->semiTransBit = 0x8000;
            scratch->in.b = (color & 0x7C00) >> 7;
            scratch->in.g = (color & 0x3E0) >> 2;
            scratch->in.r = (color & 0x1F) << 3;
            gte_ldrgb(&scratch->in);
            gte_lddp(scratch->depth);
            gte_dpcs();
            gte_strgb(&scratch->out);
            scratch->out.b >>= 3;
            scratch->out.g >>= 3;
            scratch->out.r >>= 3;
            g_BattleTintedCluts[actor][i][j] =
                scratch->semiTransBit + (scratch->out.b << 10) + (scratch->out.g << 5) + scratch->out.r;
        }
    }
}

void BattleStartSummon(void) {
    g_BattleEffectModel = &g_BattleLeviathanModel;
    BattleEffectRegister(BattleSummonTick);
}

static void BattleSummonTick(void) {
    switch (g_BattleEffectSlots[g_BattleEffectCursor].fade.state) {
    case 0:
        g_BattleMenuLocked = 1;
        g_BattleEffectSlots[g_BattleEffectCursor].fade.framesLeft = 14;
        g_BattleEffectSlots[g_BattleEffectCursor].fade.state++;
        BattlePlaySoundCentered(SFX_SUMMON_DISAPPEAR);
        g_BattleModels[0].animControlFlags |= ANIM_CTRL_FADE_OUT;
        g_BattleModels[1].animControlFlags |= ANIM_CTRL_FADE_OUT;
        g_BattleModels[2].animControlFlags |= ANIM_CTRL_FADE_OUT;
        break;
    case 1:
        if (g_BattleEffectSlots[g_BattleEffectCursor].fade.framesLeft == 0) {
            g_BattleEffectSlots[g_BattleEffectCursor].fade.state++;
            g_BattleEffectSlots[g_BattleEffectCursor].fade.framesLeft = 45;
            MAGIC_Riva(g_BattleCurrentTargetMask, g_BattleActingSlot);
            BattleLoadEffectModel();
            g_BattleEffectSlots[g_BattleEffectCursor].base.id = -1;
        } else {
            g_BattleEffectSlots[g_BattleEffectCursor].fade.framesLeft--;
        }
        break;
    }
}

static void BattleFadeInAfterSummon(void) {
    if (g_BattleDetachedSlots[g_BattleDetachedCursor].fade.state == 0) {
        if (g_BattleEffectCount == 0) {
            g_BattleModels[0].animControlFlags |= ANIM_CTRL_FADE_IN;
            g_BattleModels[1].animControlFlags |= ANIM_CTRL_FADE_IN;
            g_BattleModels[2].animControlFlags |= ANIM_CTRL_FADE_IN;
            g_BattleDetachedSlots[g_BattleDetachedCursor].fade.state = 1;
            g_BattleDetachedSlots[g_BattleDetachedCursor].fade.framesLeft = 14;
        }
    } else if (g_BattleDetachedSlots[g_BattleDetachedCursor].fade.framesLeft == 0) {
        g_BattleDetachedSlots[g_BattleDetachedCursor].base.id = -1;
        g_BattleMenuLocked = 0;
    } else {
        g_BattleDetachedSlots[g_BattleDetachedCursor].fade.framesLeft--;
    }
}

void BattleEffectModelTick(void) {
    if (g_BattleEffectModelState == EFFECT_MODEL_ENDING) {
        g_BattleEffectSlots[g_BattleEffectCursor].base.id = -1;
        BattleDetachedRegister(BattleFadeInAfterSummon);
    }
    if (g_BattleEffectModelState == EFFECT_MODEL_STARTING) {
        g_BattleEffectModelState = EFFECT_MODEL_RUNNING;
        g_BattleCameraReturning = 1;
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vx = g_BattleEffectModelStartPos.vx;
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy = g_BattleEffectModelStartPos.vy;
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vz = g_BattleEffectModelStartPos.vz;
    }
    BattleUpdateEffectModelAnim();
    BattleDrawModel(EFFECT_MODEL_SLOT);
}

static void BattleUpdateEffectModelAnim(void) {
    EffectModel* model = g_BattleEffectModel;

    BattleExecuteUnitAnimScript(EFFECT_MODEL_SLOT, model->header.offsets[1], &model->header.offsets[2], model);
}

static void BattleLoadEffectModel(void) {
    EffectModelHeader* header = &g_BattleEffectModel->header;
    BattleEffectModelSettings* settings;
    s32 i;

    header->offsets[1] += (s32)g_BattleEffectModel;
    settings = (BattleEffectModelSettings*)header->offsets[1];
    for (i = 0; i < NUM_ENEMY_ANIM_SCRIPTS; i++) {
        settings->animScripts[i] += header->offsets[1];
    }
    BattleUnitInitBonesAndMatrixes(EFFECT_MODEL_SLOT,
                                   g_BattleEffectModel->bytes + header->offsets[EFFECT_MODEL_SKELETON]);
    // offsets[1] is an address by now, so this adds the base a second time and reads the wrong place
    settings = (BattleEffectModelSettings*)(g_BattleEffectModel->bytes + header->offsets[1]);
    g_BattleModels[EFFECT_MODEL_SLOT].collisionRadius = settings->collisionRadius;
    g_BattleModels[EFFECT_MODEL_SLOT].shadowScaleX = settings->shadowScaleX;
    g_BattleModels[EFFECT_MODEL_SLOT].shadowScaleZ = settings->shadowScaleZ;
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vz = 0;
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy = 0;
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vx = 0;
    g_BattleModels[EFFECT_MODEL_SLOT].rootRot.vz = 0;
    g_BattleModels[EFFECT_MODEL_SLOT].rootRot.vx = 0;
    g_BattleModels[EFFECT_MODEL_SLOT].rootRot.vy = 0;
    for (i = 0; i < LEN(g_BattleModels[EFFECT_MODEL_SLOT].boneIndices); i++) {
        g_BattleModels[EFFECT_MODEL_SLOT].boneIndices[i] = settings->boneIndices[i];
    }
    g_BattleModels[EFFECT_MODEL_SLOT].animControlFlags = ANIM_CTRL_RESTART;
    g_BattleModels[EFFECT_MODEL_SLOT].animId = 0;
    BattleSetLoadTimToVram((u_long*)(g_BattleEffectModel->bytes + header->offsets[header->numOffsets - 1]), 0, 0, 0);
}
