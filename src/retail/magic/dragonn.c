//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// A disc spins at the target while four rings close in on it. Then four others open up from there, and it is hit.
#define TARGET_COUNT 10
#define RING_COUNT 8
#define CLOSING_RINGS 4 // the others open
#define RING_FRAMES 12
#define DISC_FRAMES 52
#define DISC_GROW_FRAMES 12
#define DISC_SHRINK_FRAME 40
#define HIT_FRAME 55
#define ATTACK_FRAMES 60

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 spin;
    s16 size;
    s16 growth;
    s16 scale; // of the task that opens the rings: the size of the rings that open up
    s16 fade;
    s16 ring;
    s16 pad1A[3];
} MagicDragonEffect;

extern MagicDragonEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;

extern SpriteRenderDesc g_MagicCircle;
extern s32 g_MagicDisc[];
extern s32* g_MagicClosingRings[CLOSING_RINGS];
extern s32* g_MagicOpeningRings[RING_COUNT - CLOSING_RINGS];
extern s16 g_MagicRingFrames[RING_COUNT];
extern MagicDragonEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void BattleSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* matrix);
void MagicSelectPage(void);

// Grows, spins and shrinks again. Nothing here starts it.
void MagicDrawCircle(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &matrix);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->pos, -(effect->scale >> 2), &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicCircle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= DISC_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        if (effect->frame < DISC_GROW_FRAMES) {
            effect->scale += effect->growth;
        } else if (effect->frame >= DISC_SHRINK_FRAME) {
            effect->scale -= effect->fade;
        } else {
            effect->scale = effect->size;
        }
        effect->frame++;
    }
}

// Moves like the circle.
void MagicDrawDisc(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &matrix);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->pos, -(effect->scale >> 2), &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicDisc;
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->tpage = 0x20;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= DISC_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        if (effect->frame < DISC_GROW_FRAMES) {
            effect->scale += effect->growth;
        } else if (effect->frame >= DISC_SHRINK_FRAME) {
            effect->scale -= effect->fade;
        } else {
            effect->scale = effect->size;
        }
        effect->frame++;
    }
}

void MagicDrawClosingRing(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s32 frame;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicClosingRings[effect->ring];
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    frame = effect->frame;
    if (frame < 8) {
        SCRATCH_MODEL->color = 0x1000 - (frame << 9);
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= RING_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        effect->size -= effect->growth;
        if (effect->size < 0) {
            effect->size = 0;
        }
        effect->frame++;
    }
}

void MagicDrawOpeningRing(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    ModelRenderDesc* model;
    s32 frame;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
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
    model->model = g_MagicOpeningRings[effect->ring];
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    frame = effect->frame;
    if (frame >= 4) {
        SCRATCH_MODEL->color = (frame - 4) << 9;
        if (SCRATCH_MODEL->color > 0x1000) {
            SCRATCH_MODEL->color = 0x1000;
        }
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= RING_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        effect->size += effect->growth;
        effect->frame++;
    }
}

void MagicUpdateRings(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    MagicDragonEffect* ring;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == g_MagicRingFrames[effect->ring] && effect->ring < RING_COUNT) {
        if (effect->ring < CLOSING_RINGS) {
            ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClosingRing)];
            ring->pos = effect->pos;
            ring->angle = 0;
            ring->spin = effect->spin;
            ring->size = effect->size;
            ring->growth = effect->growth;
            ring->ring = effect->ring;
        } else {
            ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOpeningRing)];
            ring->pos = effect->pos;
            ring->angle = 0x200;
            ring->spin = effect->spin;
            ring->size = effect->scale;
            ring->growth = effect->fade;
            ring->ring = effect->ring - CLOSING_RINGS;
        }
        effect->ring++;
    }
    if (effect->frame == HIT_FRAME) {
        BattleQueueTargetImpact(g_MagicTarget);
    }
    if (effect->frame >= ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Starts the rings and the disc.
void MagicSpawnRings(void) {
    MagicDragonEffect* rings;
    MagicDragonEffect* disc;

    rings = CURRENT_EFFECT;
    rings->startFrame = EFFECT_DONE;
    rings = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRings)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &rings->pos);
    rings->size = 0x1000;
    rings->angle = 0;
    rings->scale = 0;
    rings->ring = 0;
    rings->spin = -0x120;
    rings->growth = 0x155;
    rings->fade = rings->size / RING_FRAMES;
    disc = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDisc)];
    disc->pos = rings->pos;
    disc->size = 0x1333;
    disc->angle = 0;
    disc->scale = 0;
    disc->spin = 0x20;
    disc->growth = 0x199;
    disc->fade = disc->size / (DISC_FRAMES - DISC_SHRINK_FRAME);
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
    BattleEffectRegister(MagicSpawnRings);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x130);
}
