//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include "model_flat.h"

// A question mark drops on the target and throws up dust.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // vx: size. Of the mark, vy: height, vz: fall. Of dust, vy and vz: speed
    s16 pad14[6];
} MagicMarkEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicMarkEffect g_BattleEffectSlots[];
extern s32 g_MagicMarkModel[];
extern SpriteRenderDesc g_MagicDust;
extern s32 g_MagicTarget;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawMark(void) {
    MagicMarkEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0xABE;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy + effect->velocity.vz;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->velocity.vx;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    MODEL_FLAT_WORK->model = g_MagicMarkModel;
    MODEL_FLAT_WORK->otLen = 12;
    MODEL_FLAT_WORK->ot = g_cDb->ot;
    MODEL_FLAT_WORK->prim = g_MagicPrimBuffer;
    g_MagicPrimBuffer = MagicAddFlatModel(MODEL_FLAT_WORK);
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == 18) {
            BattleQueueTargetImpact(g_MagicTarget);
        }
        if (effect->frame < 6) {
            effect->velocity.vz += effect->velocity.pad;
        }
        if (effect->frame == 6) {
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0xA6);
        }
        effect->frame++;
    }
}

void MagicDrawDust(void) {
    MagicMarkEffect* effect = CURRENT_EFFECT;

    g_MagicDust.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->velocity.vx, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vz;
        effect->pos.vz += effect->velocity.pad;
        effect->frame++;
    }
}

void MagicUpdateDust(void) {
    MagicMarkEffect* effect = CURRENT_EFFECT;
    MagicMarkEffect* child;
    VECTOR direction;
    s32 distance;
    s32 speed;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 6 && effect->frame < 10) {
        for (i = 0; i < 20; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            direction.vx = rand() % 1800 - 900;
            direction.vy = 0;
            direction.vz = rand() % 1800 - 900;
            VectorNormal(&direction, &direction);
            distance = rand() % 400 + 600;
            child->pos.vx = effect->pos.vx + ((distance * direction.vx) >> 12);
            child->pos.vy = 0;
            child->pos.vz = effect->pos.vz + ((distance * direction.vz) >> 12);
            child->velocity.vx = effect->velocity.vx;
            speed = rand() % 32 + 100;
            child->velocity.vz = (speed * direction.vx) >> 12;
            child->velocity.pad = (speed * direction.vz) >> 12;
        }
    }
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStartMark(void) {
    MagicMarkEffect* slots;
    MagicMarkEffect* effect;
    MagicMarkEffect* child;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    slots = g_BattleEffectSlots;
    effect = &slots[BattleEffectRegister(MagicDrawMark)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    effect->pos.vy = 0;
    effect->velocity.vx = 0xDB6;
    effect->velocity.vz = -3500;
    effect->velocity.pad = 583;
    child = &slots[BattleEffectRegister(MagicUpdateDust)];
    child->pos = effect->pos;
    child->velocity.vx = 0x1B6D;
}

void MagicStart(s32 targets, s32 caster) {
    s32 count;
    s32 i;

    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < 10; i++) {
        if ((targets >> i) & 1) {
            if (++count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicStartMark);
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x85);
}
