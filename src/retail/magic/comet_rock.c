//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

typedef struct {
    s16 bounces;
    s16 frame; // since the second bounce
    SVECTOR pos;
    SVECTOR velocity;
    CVECTOR rotation; // 256 to the turn
    CVECTOR spin;
    s16 scale;
    s16 shape;
} MagicRockEffect;

extern MagicRockEffect g_BattleEffectSlots[];
extern void* g_MagicPrimBuffer;
extern ModelRenderDesc g_MagicRock;
extern MATRIX g_MagicRockShadowMatrix;
extern ModelRenderDesc g_MagicRockShadow;
extern s32 g_MagicRockModel[];
extern s32 g_MagicRockModel2[];

// A tumbling chunk of rock that bounces twice and fades out.
void MagicDrawRock(void) {
    MagicRockEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX m;
    VECTOR scale;
    SVECTOR rotation;

    if (effect->shape == 0) {
        g_MagicRock.model = g_MagicRockModel;
    } else {
        g_MagicRock.model = g_MagicRockModel2;
    }
    if (effect->bounces < 2) {
        g_MagicRock.flags = MODEL_DEPTH_CUE;
        g_MagicRock.color = 0;
    } else {
        g_MagicRock.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        g_MagicRock.color = effect->frame * 512;
    }
    rotation.vx = effect->rotation.r << 4;
    rotation.vy = effect->rotation.g << 4;
    rotation.vz = effect->rotation.b << 4;
    RotMatrixYXZ(&rotation, &m);
    m.t[0] = effect->pos.vx;
    m.t[1] = effect->pos.vy;
    m.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&g_BattleWorldView.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRock, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicRockShadowMatrix.t[0] = effect->pos.vx;
    g_MagicRockShadowMatrix.t[1] = 0;
    g_MagicRockShadowMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicRockShadowMatrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRockShadow, g_cDb->otShadow, 1, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->bounces >= 2) {
            if (++effect->frame >= 8) {
                effect->bounces = EFFECT_DONE;
                return;
            }
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += 50;
        if (effect->pos.vy > 0) {
            effect->pos.vy = -effect->pos.vy;
            effect->velocity.vy = -effect->velocity.vy / 4;
            effect->velocity.vx >>= 1;
            effect->velocity.vz >>= 1;
            effect->bounces++;
            effect->spin.r >>= 1;
            effect->spin.g >>= 1;
            effect->spin.b >>= 1;
        }
        effect->rotation.r += effect->spin.r;
        effect->rotation.g += effect->spin.g;
        effect->rotation.b += effect->spin.b;
    }
}
