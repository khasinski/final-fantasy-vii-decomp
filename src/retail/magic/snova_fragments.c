//! PSYQ=3.6 CC1=2.6.3
#include "snova.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14;
    s16 variant;
    s16 scale;
    s16 duration;
    s16 pad1C[2];
} SuperNovaFragment;

extern SuperNovaFragment g_BattleEffectSlots[];
extern SuperNovaFragment* g_SuperNovaFlight;
extern ModelRenderDesc g_SuperNovaFragmentFlash;
extern s32* g_SuperNovaFragmentFlashMesh;
extern VECTOR g_SuperNovaFragmentScale;
extern ModelRenderDesc g_SuperNovaFragment;
extern s32** g_SuperNovaFragmentMeshes[];

void MagicDrawSuperNovaFragmentFlash(void) {
    SuperNovaFragment* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, -500);
    g_SuperNovaFragmentFlash.model = g_SuperNovaFragmentFlashMesh;
    g_SuperNovaFragmentFlash.color = 0;
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_SuperNovaFragmentFlash, g_CurrentDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->scale += (4096 - effect->scale) / 4;
        if (g_SuperNovaFlight->startFrame == 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The dispatcher calls this task with no arguments, yet it reads the rotation from
// the incoming a0 register. The other fields come from the current effect slot.
void MagicDrawSuperNovaFragment(SuperNovaFragment* source) {
    SuperNovaFragment* effect = CURRENT_EFFECT;
    MATRIX view;

    RotMatrixYXZ(&source->rotation, &view);
    ScaleMatrix(&view, &g_SuperNovaFragmentScale);
    view.t[0] = effect->pos.vx;
    view.t[1] = effect->pos.vy;
    view.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &view, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_SuperNovaFragment.model = *g_SuperNovaFragmentMeshes[effect->variant];
    g_BattlePrim = BattleModelAddPrims(&g_SuperNovaFragment, g_CurrentDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused && ++effect->frame == effect->duration) {
        source = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSuperNovaFragmentFlash)];
        source->pos.vx = effect->pos.vx;
        source->pos.vy = effect->pos.vy;
        source->pos.vz = effect->pos.vz;
        source->scale = 0;
        source->duration = 0;
        effect->startFrame = EFFECT_DONE;
    }
}
