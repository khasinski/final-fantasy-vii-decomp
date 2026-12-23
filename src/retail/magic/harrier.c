//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[3];
    s16 kind;
    s16 target;
    s16 pad1E;
} MagicShotEffect;

extern MagicShotEffect g_BattleEffectSlots[];
extern MATRIX g_MagicShotBasis; // towards the target
extern s32 g_MagicMuzzleFrameCount; // of its animation
extern SpriteRenderDesc g_MagicMuzzle;
extern SVECTOR g_MagicMuzzleRotation;
extern VECTOR g_MagicMuzzleScale;
extern SpriteRenderDesc g_MagicBurst;
extern SpriteAnim* g_MagicBurstFrames[3];
extern s16 g_MagicBurstScales[3];
extern VECTOR g_MagicShotScale;
extern ModelRenderDesc g_MagicShot;
extern SVECTOR g_MagicShotRotation;
extern s32 g_MagicShotCore[];
extern s32 g_MagicShotGlow[];

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

void MagicDrawMuzzle(void) {
    MATRIX matrix;
    MagicShotEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicMuzzleRotation, &matrix);
    MulMatrix0(&g_MagicShotBasis, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicMuzzleScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicMuzzle.frameIndex = effect->frame % g_MagicMuzzleFrameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMuzzle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Only the first kind moves.
void MagicDrawBurst(void) {
    MagicShotEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, g_MagicBurstScales[effect->kind], 0);
    g_MagicBurst.frames = g_MagicBurstFrames[effect->kind];
    g_MagicBurst.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->kind == 0) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
        }
        if (++effect->frame >= g_MagicBurstFrames[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawShot(void) {
    MATRIX matrix;
    MATRIX unused;
    MagicShotEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicShotRotation, &matrix);
    MulMatrix0(&g_MagicShotBasis, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicShotScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicShot.model = g_MagicShotCore;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicShot.model = g_MagicShotGlow;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
