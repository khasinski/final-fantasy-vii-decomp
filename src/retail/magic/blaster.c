//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicBlastEffect;

extern MagicBlastEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicPuff;
extern SpriteAnim* g_MagicPuffFrames[2];
extern SVECTOR g_MagicShellRotation;
extern VECTOR g_MagicShellScale;
extern ModelRenderDesc g_MagicShell;
extern s16 g_MagicCoreLevel;
extern ModelRenderDesc g_MagicCore;
extern VECTOR g_MagicCoreScale;
extern u_long g_MagicCoreModel[];
extern u_long g_MagicCoreGlowModel[];
extern SpriteRenderDesc g_MagicCoreLight;
extern ModelRenderDesc g_MagicHit;
extern u_long g_MagicHitModel[];
extern SVECTOR g_MagicSmokeRotation;
extern ModelRenderDesc g_MagicSmoke;
extern MATRIX g_MagicBurstBasis;
extern void* g_BattlePrim;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

// The first kind rises and spreads.
void MagicDrawPuff(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->kind == 0 ? 0x4000 : 0x5000, 0);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPuff.frames = g_MagicPuffFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->kind == 0) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vz += effect->velocity.vz;
            effect->pos.vy -= 100;
        }
        if (++effect->frame >= g_MagicPuffFrames[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawShell(void) {
    MATRIX view;
    MATRIX matrix;
    MagicBlastEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicShellRotation, &matrix);
    g_MagicShellScale.vx = g_MagicShellScale.vy = g_MagicShellScale.vz = 0x4000 - effect->frame * 800;
    ScaleMatrix(&matrix, &g_MagicShellScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicShell.color = effect->frame * 6;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShell, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A ball inside a turning shell, and a light on top.
void MagicDrawCore(void) {
    MATRIX view;
    MATRIX matrix;
    SVECTOR rotation;
    MagicBlastEffect* effect = CURRENT_EFFECT;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    g_MagicCoreScale.vx = g_MagicCoreScale.vy = g_MagicCoreScale.vz = effect->scale;
    ScaleMatrix(&matrix, &g_MagicCoreScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicCore.color = 0x1000 - g_MagicCoreLevel * 512;
    g_MagicCore.model = g_MagicCoreModel;
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCore, g_cDb->ot, 12, g_MagicPrimBuffer);
    rotation.vx = effect->frame << 8;
    rotation.vy = effect->frame << 9;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    g_MagicCoreScale.vx = g_MagicCoreScale.vy = g_MagicCoreScale.vz = effect->scale;
    ScaleMatrix(&matrix, &g_MagicCoreScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicCore.model = g_MagicCoreGlowModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCore, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicCoreLight.color.r = g_MagicCoreLight.color.g = g_MagicCoreLight.color.b = g_MagicCoreLevel * 16;
    g_MagicCoreLight.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicCoreLight, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 9) {
            g_MagicCoreLevel++;
        }
        if (effect->frame >= 23) {
            g_MagicCoreLevel--;
            effect->scale -= 1300;
        } else {
            effect->scale += 500;
        }
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A single frame of light when the blast goes off.
void MagicDrawHit(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 2) {
        BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
        SetFarColor(0, 0, 0);
        g_MagicHit.model = g_MagicHitModel;
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHit, g_cDb->ot, 12, g_MagicPrimBuffer);
        g_MagicHit.model = g_MagicHitModel;
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHit, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (effect->frame == 3) {
        g_BattlePrim = BattleAddScreenFlash(128, 128, 128);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicDrawSmoke(void) {
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    MagicBlastEffect* effect = CURRENT_EFFECT;

    if (effect->frame >= 2) {
        RotMatrixYXZ(&g_MagicSmokeRotation, &matrix);
        MulMatrix0(&g_MagicBurstBasis, &matrix, &matrix);
        scale.vx = scale.vy = scale.vz = 0x2000 - effect->frame * 800;
        ScaleMatrix(&matrix, &scale);
        matrix.t[0] = effect->pos.vx;
        matrix.t[1] = effect->pos.vy;
        matrix.t[2] = effect->pos.vz;
        CompMatrix(&g_BattleWorldView.m, &matrix, &view);
        SetRotMatrix(&view);
        SetTransMatrix(&view);
        SetFarColor(0, 0, 0);
        g_MagicSmoke.color = effect->frame * 400;
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
