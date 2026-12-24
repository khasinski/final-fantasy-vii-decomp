//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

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
} MagicPyramidEffect;

extern MagicPyramidEffect g_BattleEffectSlots[];
extern s32 g_MagicPyramid[];
extern s32 g_MagicTargets;
extern MagicPyramidEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// Two pyramids with three sides grow around the targets, one in the other, turn against each other and fade.
#define GROW_FRAMES 18
#define FADE_START 44
#define HIT_FRAME 49
#define END_FRAME 60

#define STAGE_FADE 0xC00
#define STAGE_FADE_FRAMES 8

#define DRAW_PYRAMID()                                                                                                 \
    rotation.vx = effect->angleX;                                                                                      \
    rotation.vy = effect->angleY;                                                                                      \
    rotation.vz = effect->angleZ;                                                                                      \
    RotMatrix(&rotation, &matrix);                                                                                     \
    matrix.t[0] = effect->pos.vx;                                                                                      \
    matrix.t[1] = effect->pos.vy;                                                                                      \
    matrix.t[2] = effect->pos.vz;                                                                                      \
    scale.vx = scale.vy = scale.vz = effect->scale;                                                                    \
    ScaleMatrix(&matrix, &scale);                                                                                      \
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);                                                                \
    SetRotMatrix(&matrix);                                                                                             \
    SetTransMatrix(&matrix);                                                                                           \
    model = SCRATCH_MODEL;                                                                                             \
    model->model = g_MagicPyramid;                                                                                     \
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;                                                                           \
    SCRATCH_MODEL->uvOffset = 0;                                                                                       \
    SCRATCH_MODEL->color = 0x80;                                                                                       \
    SCRATCH_MODEL->tpage = BLEND_ADD;                                                                                  \
    SCRATCH_MODEL->clut = 0;                                                                                           \
    if (effect->frame >= FADE_START) {                                                                                 \
        SCRATCH_MODEL->color -= (effect->frame - FADE_START) * 10;                                                     \
        if (SCRATCH_MODEL->color < 0) {                                                                                \
            SCRATCH_MODEL->color = 0;                                                                                  \
        }                                                                                                              \
    }                                                                                                                  \
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer)

#define TURN_PYRAMID()                                                                                                 \
    effect->angleX += effect->spinX;                                                                                   \
    effect->angleY += effect->spinY;                                                                                   \
    effect->angleZ += effect->spinZ;                                                                                   \
    if (effect->frame < GROW_FRAMES) {                                                                                 \
        effect->scale += effect->growth;                                                                               \
    }                                                                                                                  \
    effect->frame++

// The outer one also colours the stage and hits the targets.
void MagicDrawOuterPyramid(void) {
    MagicPyramidEffect* effect = CURRENT_EFFECT;
    ModelRenderDesc* model;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s32 i;
    s16 level;

    DRAW_PYRAMID();
    if (effect->frame < STAGE_FADE_FRAMES) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 48;
        g_BattleStageFarColor.b = 0;
        level = effect->frame * (STAGE_FADE / STAGE_FADE_FRAMES);
    } else if (effect->frame >= END_FRAME - STAGE_FADE_FRAMES) {
        level = STAGE_FADE - (effect->frame - (END_FRAME - STAGE_FADE_FRAMES)) * (STAGE_FADE / STAGE_FADE_FRAMES);
        if (level < 0) {
            level = 0;
        }
    } else {
        level = STAGE_FADE;
    }
    if (effect->frame >= END_FRAME) {
        level = 0;
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageFade = level;
    if (!g_BattlePaused) {
        if (effect->frame == HIT_FRAME) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((1 << i) & g_MagicTargets) {
                    BattleQueueTargetImpact(i);
                }
            }
        }
        TURN_PYRAMID();
    }
}

void MagicDrawInnerPyramid(void) {
    MagicPyramidEffect* effect = CURRENT_EFFECT;
    ModelRenderDesc* model;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    DRAW_PYRAMID();
    if (effect->frame >= END_FRAME) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        TURN_PYRAMID();
    }
}

void MagicBeginPyramids(void) {
    MagicPyramidEffect* effect = CURRENT_EFFECT;
    MagicPyramidEffect* inner;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOuterPyramid)];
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
    inner = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawInnerPyramid)];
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
    BattleEffectRegister(MagicBeginPyramids);
    g_MagicTargets = targets;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0xA0);
}
