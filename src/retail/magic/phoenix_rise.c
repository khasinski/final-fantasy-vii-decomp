//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"
#include "phoenix_work.h"

typedef struct {
    VECTOR world;
    s32 flag;
} MagicLightWork;

extern MATRIX g_MagicLocal;
extern SVECTOR g_MagicEggPos;
extern MagicLightWork* g_MagicEggWork;

// The bird's model sinks into the ground.
void MagicSinkModel(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    s32 frame;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 45) {
            g_MagicEggPos.vy = -(frame * 1500) / 45 - 1000;
        } else {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
        SetRotMatrix(&g_MagicLocal);
        SetTransMatrix(&g_MagicLocal);
        RotTrans(&g_MagicEggPos, &g_MagicEggWork->world, (long*)&g_MagicEggWork->flag);
        g_BattleModels[3].rootTrans.vx = g_MagicEggWork->world.vx;
        g_BattleModels[3].rootTrans.vy = g_MagicEggWork->world.vy;
        g_BattleModels[3].rootTrans.vz = g_MagicEggWork->world.vz;
    }
}
