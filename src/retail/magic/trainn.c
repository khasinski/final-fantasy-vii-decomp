//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SCRATCH_MODEL ((ModelRenderDesc*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angleX;
    s16 spinX;
    s16 angleY;
    s16 spinY;
    s16 angleZ;
    s16 spinZ;
    s16 scale;
    s16 growth;
    s16 pad1C[2];
} MagicShellEffect;

extern MagicShellEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s16 g_BattleStageFade;
extern s32 g_MagicShell[];
extern s32 g_MagicTargets;
extern MagicShellEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// The outer shell also darkens the stage.
void MagicDrawOuterShell(void) {
    MagicShellEffect* effect = CURRENT_EFFECT;
    ModelRenderDesc* model;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s32 i;
    s16 level;

    rotation.vx = effect->angleX;
    rotation.vy = effect->angleY;
    rotation.vz = effect->angleZ;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    model = SCRATCH_MODEL;
    model->model = g_MagicShell;
    SCRATCH_MODEL->flags = 8;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->tpage = 0x20;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= 44) {
        SCRATCH_MODEL->color -= (effect->frame - 44) * 10;
        if (SCRATCH_MODEL->color < 0) {
            SCRATCH_MODEL->color = 0;
        }
    }
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 48;
        g_BattleStageFarColor.b = 0;
        level = effect->frame * 384;
    } else if (effect->frame >= 52) {
        level = 0xC00 - (effect->frame - 52) * 384;
        if (level < 0) {
            level = 0;
        }
    } else {
        level = 0xC00;
    }
    if (effect->frame >= 60) {
        level = 0;
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageFade = level;
    if (!g_BattlePaused) {
        if (effect->frame == 49) {
            for (i = 0; i < 10; i++) {
                if ((1 << i) & g_MagicTargets) {
                    BattleQueueTargetImpact(i);
                }
            }
        }
        effect->angleX += effect->spinX;
        effect->angleY += effect->spinY;
        effect->angleZ += effect->spinZ;
        if (effect->frame < 18) {
            effect->scale += effect->growth;
        }
        effect->frame++;
    }
}

void MagicDrawInnerShell(void) {
    MagicShellEffect* effect = CURRENT_EFFECT;
    ModelRenderDesc* model;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = effect->angleX;
    rotation.vy = effect->angleY;
    rotation.vz = effect->angleZ;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    model = SCRATCH_MODEL;
    model->model = g_MagicShell;
    SCRATCH_MODEL->flags = 8;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->tpage = 0x20;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= 44) {
        SCRATCH_MODEL->color -= (effect->frame - 44) * 10;
        if (SCRATCH_MODEL->color < 0) {
            SCRATCH_MODEL->color = 0;
        }
    }
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 60) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angleX += effect->spinX;
        effect->angleY += effect->spinY;
        effect->angleZ += effect->spinZ;
        if (effect->frame < 18) {
            effect->scale += effect->growth;
        }
        effect->frame++;
    }
}

void MagicBeginShells(void) {
    MagicShellEffect* effect = CURRENT_EFFECT;
    MagicShellEffect* inner;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOuterShell)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -896;
    effect->angleX = 0;
    effect->spinX = -40;
    effect->angleY = 0;
    effect->spinY = 8;
    effect->angleZ = 0;
    effect->spinZ = -40;
    effect->scale = 0;
    effect->growth = 524;
    inner = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawInnerShell)];
    inner->pos = effect->pos;
    inner->angleX = 0;
    inner->spinX = 40;
    inner->angleY = 0;
    inner->spinY = -8;
    inner->angleZ = 0;
    inner->spinZ = 40;
    inner->scale = 0;
    inner->growth = 218;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginShells);
    g_MagicTargets = targets;
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0xA0);
}
