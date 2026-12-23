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
extern ModelRenderDesc g_MagicBlast;
extern u_long g_MagicBlastModel[];
extern u_long* g_MagicBlastGlowModels[8];
extern SpriteRenderDesc g_MagicBlastLight;

void MagicDrawBlast(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    VECTOR scale;
    MagicBlastEffect* effect = CURRENT_EFFECT;

    rotation.vx = rotation.vy = rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    scale.vx = scale.vy = scale.vz = (rsin(effect->frame * 51) * 0x3000) >> 12;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBlast.model = g_MagicBlastModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBlast.model = g_MagicBlastGlowModels[effect->frame % 8];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, 0x3000, 0);
    g_MagicBlastLight.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBlastLight, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 40) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
