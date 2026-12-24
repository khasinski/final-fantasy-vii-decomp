//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include "effect_data.h"
#include "effect_prims.h"

#define TARGET_COUNT 10
#define PICTURE_SIZE 166 // width and lines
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
    s16 size;
    s16 radius;
    s16 pad1C[2];
} MagicDeathEffect;

extern MagicDeathEffect g_BattleEffectSlots[];
extern BattleSpriteDesc g_MagicSpark;
extern s32 g_MagicSphere[];
extern s16 g_MagicSines[1025]; // the first quarter
extern s32 g_MagicTarget;
extern MagicDeathEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawSpark(void) {
    MagicDeathEffect* effect = CURRENT_EFFECT;

    g_MagicSpark.u = effect->frame * 32;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 4));
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawSphere(void) {
    MagicDeathEffect* effect = CURRENT_EFFECT;
    MagicDeathEffect* spark;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    ModelRenderDesc* model;
    s32 radius;
    s32 width;
    s32 size;
    s32 frame;
    s32 i;

    rotation.vx = effect->angleX;
    rotation.vy = effect->angleY;
    rotation.vz = effect->angleZ;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    model = SCRATCH_MODEL;
    model->model = g_MagicSphere;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    frame = effect->frame;
    if (frame < 8) {
        SCRATCH_MODEL->color = 0x1000 - (frame << 9);
    } else if (frame >= 16) {
        SCRATCH_MODEL->color = (frame - 16) << 9;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 20) {
            size = (effect->radius << 12) / 350;
            radius = effect->radius;
            width = radius * 2;
            for (i = 0; i < 4; i++) {
                spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
                spark->pos = effect->pos;
                spark->pos.vx += rand() % width - radius;
                spark->pos.vy += rand() % width - radius;
                spark->pos.vz += rand() % width - radius;
                spark->size = ((s16)(rand() % 4096 + 0x800) * size) >> 12;
            }
        }
        effect->angleX += effect->spinX;
        effect->angleY += effect->spinY;
        effect->angleZ += effect->spinZ;
        effect->frame++;
    }
}

s32 MagicSine(s32 angle) {
    angle &= 0xFFF;
    if (angle < 0x800) {
        if (angle < 0x400) {
            return g_MagicSines[angle];
        }
        return g_MagicSines[0x800 - angle];
    }
    if (angle >= 0xC00) {
        return -g_MagicSines[0x1000 - angle];
    }
    return -g_MagicSines[angle - 0x800];
}

// The picture, line after line, each moved along a wave.
void MagicDrawWave(s32 amplitude, s32 step, s32 angle, s32 grey) {
    SPRT* line;
    s32 offset;
    s32 color;
    s32 size;
    s32 x;
    s32 y;
    s32 uv;
    s32 i;

    line = g_MagicPrimBuffer;
    color = (grey << 16) + (grey << 8) + grey;
    x = 77;
    y = 0;
    uv = getClut(768, 255) << 16;
    size = (2 << 16) | PICTURE_SIZE;
    for (i = 0; i < PICTURE_SIZE; i++, line++) {
        if (amplitude != 0) {
            offset = (amplitude * MagicSine(angle)) >> 12;
            angle += step;
        } else {
            offset = 0;
        }
        line->y0 = y++;
        *(s32*)&line->u0 = uv;
        uv += 0x100;
        *(s32*)&line->r0 = color;
        line->x0 = x + offset;
        *(s32*)&line->w = size;
        setlen(line, 4);
        setcode(line, PRIM_SPRT | PRIM_TRANS);
        addPrim(&g_cDb->ot[4], line);
    }
    SetDrawMode((DR_MODE*)line, 0, 1, TPAGE(1, 1, 768, 0), 0);
    addPrim(&g_cDb->ot[4], line);
    g_MagicPrimBuffer = (DR_MODE*)line + 1;
}

void MagicUpdateDeath(void) {
    MagicDeathEffect* effect = CURRENT_EFFECT;
    MagicDeathEffect* sphere;
    s32 amplitude;
    s32 angle;
    s32 grey;
    s32 fade;

    angle = effect->frame << 7;
    if (effect->frame < 21) {
        amplitude = rcos(effect->frame * 51);
        amplitude = (amplitude << 7) >> 12;
    } else if (effect->frame >= 50) {
        amplitude = rsin((effect->frame - 50) * 51);
        amplitude = (amplitude << 8) >> 12;
    } else {
        amplitude = 0;
    }
    if (effect->frame < 16) {
        grey = effect->frame * 8;
    } else if (effect->frame < 58) {
        grey = 0x80;
    } else {
        grey = 0x80 - (effect->frame - 58) * 10;
    }
    if (effect->frame == 21) {
        sphere = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSphere)];
        sphere->pos = effect->pos;
        sphere->spinX = 0x84;
        sphere->spinY = 0x30;
        sphere->angleX = 0;
        sphere->angleY = 0;
        sphere->angleZ = 0;
        sphere->spinZ = -0x52;
        sphere->size = (effect->size << 12) / 800;
        sphere->radius = effect->size;
    }
    MagicDrawWave(amplitude, 0x20, angle, grey);
    if (effect->frame < 12) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        fade = effect->frame << 8;
    } else if (effect->frame >= 62) {
        fade = 0xC00 - (effect->frame - 62) * 0x180;
    } else {
        fade = 0xC00;
    }
    if (effect->frame >= 70) {
        fade = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageFade = fade;
    if (!g_BattlePaused) {
        if (effect->frame == 55) {
            BattleQueueTargetImpact(g_MagicTarget);
        }
        effect->frame++;
    }
}

void MagicSpawnDeath(void) {
    MagicDeathEffect* effect;
    s32 radius;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDeath)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicTarget].collisionRadius + 384;
    if (radius > 1900) {
        radius = 1900;
    }
    effect->size = radius;
}

// Only the first target is struck.
void MagicStart(s32 targets, s32 caster) {
    s32 count;
    s32 i;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < TARGET_COUNT; i++) {
        if ((targets >> i) & 1) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicSpawnDeath);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x169);
}
