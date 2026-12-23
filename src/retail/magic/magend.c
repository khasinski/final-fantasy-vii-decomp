//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define MAGEND_FRAMES 56

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[4];
    s16 target;
    s16 caster;
} MagicMagendEffect;

extern MagicMagendEffect g_BattleEffectSlots[];
extern s16 g_MagicDone;
extern SpriteRenderDesc g_MagicDrop;
extern SVECTOR g_MagicDropSpeed;

void RotTransSV(SVECTOR* in, SVECTOR* out, long* flag);

// Falls to the ground, and goes when the effect is over.
void MagicDrawDrop(void) {
    MagicMagendEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x200, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDrop, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->velocity.vy += 3;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (effect->pos.vy > 0 || g_MagicDone == 1) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// A drop flies up from the caster in every frame.
void MagicUpdateDrops(void) {
    MagicMagendEffect* effect = CURRENT_EFFECT;
    MagicMagendEffect* child;
    SVECTOR rotation;
    MATRIX matrix;
    long flag;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < MAGEND_FRAMES) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrop)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 200 - 100;
        child->pos.vy += rand() % 200 - 100;
        child->pos.vz += rand() % 200 - 100;
        rotation.vx = rand() % 500 + 350;
        rotation.vy = rand() % 500 - 250;
        rotation.vz = 0;
        RotMatrixYXZ(&rotation, &matrix);
        matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        RotTransSV(&g_MagicDropSpeed, &child->velocity, &flag);
    }
    if (++effect->frame == MAGEND_FRAMES) {
        BattleQueueTargetImpact(effect->target);
        g_MagicDone = 1;
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicMagendEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDrops)];

    effect->target = target;
    effect->caster = caster;
}
