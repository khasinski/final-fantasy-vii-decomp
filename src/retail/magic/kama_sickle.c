//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SWING_FRAMES 35

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR turn;
    s16 pad14;
    s16 phase;
    s16 phaseStep;
    s16 radius;
    s16 target;
    s16 pad1E;
} MagicSickleEffect;

extern MagicSickleEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicSickle;
extern VECTOR g_MagicSickleScale;

// The sickle spins on a half circle between the caster and the target.
void MagicDrawSickle(void) {
    MATRIX local;
    MATRIX view;
    ModelRenderDesc model = g_MagicSickle;
    SVECTOR rotation;
    SVECTOR pos;
    s32 flag;
    MagicSickleEffect* effect = CURRENT_EFFECT;

    pos.vx = rsin((effect->phase << 12) / SWING_FRAMES + 0x800) * effect->radius >> 12;
    pos.vz = rcos((effect->phase << 12) / SWING_FRAMES + 0x800) * effect->radius >> 12;
    pos.vy = 0;
    RotMatrixYXZ(&effect->turn, &local);
    local.t[0] = effect->pos.vx;
    local.t[1] = effect->pos.vy;
    local.t[2] = effect->pos.vz;
    SetRotMatrix(&local);
    SetTransMatrix(&local);
    RotTransSV(&pos, &pos, &flag);
    rotation.vx = 0;
    rotation.vy = effect->frame << 10;
    rotation.vz = effect->turn.vz;
    RotMatrixZYX(&rotation, &local);
    RotMatrixY(effect->turn.vy, &local);
    ScaleMatrix(&local, &g_MagicSickleScale);
    local.t[0] = pos.vx;
    local.t[1] = pos.vy;
    local.t[2] = pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->phase += effect->phaseStep;
        if (++effect->frame == SWING_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
