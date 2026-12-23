//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 sprite;
    u8 pad[8];
} MagicShardEffect;

extern MagicShardEffect g_BattleEffectSlots[];
extern VECTOR g_MagicShardScale;
extern ModelRenderDesc g_MagicShardModel;
extern s32* g_MagicShardModels[];
extern void* g_MagicPrimBuffer;

// One of four pieces of rubble, spinning as it is carried up and darkens.
void MagicDrawShard(void) {
    MATRIX transform;
    MATRIX view;
    SVECTOR rotation;
    MagicShardEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    rotation.vx = rotation.vy = 0;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &transform);
    ScaleMatrix(&transform, &g_MagicShardScale);
    transform.t[0] = effect->pos.vx;
    transform.t[1] = effect->pos.vy;
    transform.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &transform, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicShardModel.color = 128 - effect->frame * 6;
    g_MagicShardModel.model = g_MagicShardModels[effect->sprite];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShardModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 200;
        effect->angle += 256;
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
