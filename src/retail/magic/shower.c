//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 radius;
    s16 scale;
    s16 picture;
    s16 target;
    s16 caster;
} MagicShowerEffect;

extern MagicShowerEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicDrop;
extern ModelRenderDesc g_MagicRing;
extern SVECTOR g_MagicRingRotation;
extern s32 g_MagicOrbFrameCount; // of its animation
extern SpriteRenderDesc g_MagicOrb;
extern SpriteRenderDesc g_MagicMoon;

void MagicDrawDrop(void) {
    MagicShowerEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicDrop.color.r = g_MagicDrop.color.g = g_MagicDrop.color.b =
        effect->frame >= 22 ? (30 - effect->frame) << 4 : 128;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDrop, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += 10;
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Widens on the ground while drops leap out of it.
void MagicDrawRing(void) {
    MATRIX matrix;
    MATRIX turn;
    s32 flag;
    s16 i;
    MagicShowerEffect* effect = CURRENT_EFFECT;
    MagicShowerEffect* child;
    s16 angle;

    for (i = 0; i < 3; i++) {
        matrix.m[2][i] = 0;
        matrix.m[1][i] = 0;
        matrix.m[0][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)matrix.t, &flag);
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = effect->frame * 200 + 0x800;
    RotMatrixYXZ(&g_MagicRingRotation, &turn);
    MulMatrix(&matrix, &turn);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicRing.color = effect->frame * 64;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 35) {
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrop)];
                child->pos.vx = effect->pos.vx;
                child->pos.vy = 0;
                child->pos.vz = effect->pos.vz;
                angle = rand() % 4096;
                child->velocity.vx = (rsin(angle) * 60) >> 12;
                child->velocity.vz = (rcos(angle) * 60) >> 12;
                child->velocity.vy = -150 - rand() % 50;
                child->scale = rand() % 3 * 256 + 0x600;
            }
        }
        if (++effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// An orb with a smaller one around it.
void MagicDrawOrb(void) {
    SVECTOR pos;
    MagicShowerEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicOrb.frameIndex = effect->picture;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicOrb, g_cDb->ot, 12, g_MagicPrimBuffer);
    pos.vx = effect->pos.vx + ((rcos(effect->angle) * effect->radius) >> 12);
    pos.vy = effect->pos.vy + ((rsin(effect->angle) * effect->radius) >> 12);
    pos.vz = effect->pos.vz;
    BattleSetBillboardMatrix(&pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMoon, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->angle += 0x100;
        if (++effect->frame >> 1 == g_MagicOrbFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
