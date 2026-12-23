//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

#define PILLAR_PERIOD 8000
#define GROW_FRAMES 30
#define FLOW_FRAMES 28
#define FADE_FRAMES 10 // the last of the flow

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[14];
} KnightPillarEffect;

typedef struct {
    SVECTOR rot;
    MATRIX mat;
    MATRIX turned;
} KnightPillarWork;

extern KnightPillarEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicPillar;
extern MATRIX g_MagicPillarScale;
extern KnightPillarWork* g_MagicPillarWork;

void* MagicAddScrolledModel(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim, s32 offset, s32 flip);

// A turning pillar grows out of the portal; then its texture runs upwards while it fades.
void MagicUpdatePillar(void) {
    KnightPillarEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 offset;
    s32 flip;
    s32 i;
    u_long* ot; // never set, and not used

    SetFarColor(0, 0, 0);
    frame = effect->frame;
    if (frame < GROW_FRAMES) {
        g_MagicPillarWork->rot.vx = g_MagicPillarWork->rot.vz = 0;
        g_MagicPillarWork->rot.vy = effect->frame * 32;
        RotMatrixYXZ(&g_MagicPillarWork->rot, &g_MagicPillarWork->turned);
        g_MagicPillarWork->turned.t[0] = g_MagicPillarWork->turned.t[1] = g_MagicPillarWork->turned.t[2] = 0;
        CompMatrix(&g_MagicView, &g_MagicPillarWork->turned, &g_MagicPillarWork->turned);
        g_MagicPillarScale.m[1][1] = ((frame << 12) / GROW_FRAMES * 0x2000) >> 12;
        CompMatrix(&g_MagicPillarWork->turned, &g_MagicPillarScale, &g_MagicPillarWork->mat);
        SetRotMatrix(&g_MagicPillarWork->mat);
        SetTransMatrix(&g_MagicPillarWork->mat);
        g_BattlePrim = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_BattlePrim);
    } else if ((frame -= GROW_FRAMES) < FLOW_FRAMES) {
        g_MagicPillarWork->rot.vx = g_MagicPillarWork->rot.vz = 0;
        g_MagicPillarWork->rot.vy = effect->frame * 32;
        RotMatrixYXZ(&g_MagicPillarWork->rot, &g_MagicPillarWork->turned);
        g_MagicPillarWork->turned.t[0] = g_MagicPillarWork->turned.t[1] = g_MagicPillarWork->turned.t[2] = 0;
        CompMatrix(&g_MagicView, &g_MagicPillarWork->turned, &g_MagicPillarWork->turned);
        if (frame >= FLOW_FRAMES - FADE_FRAMES) {
            frame -= FLOW_FRAMES - FADE_FRAMES;
            g_MagicPillar.color = (frame << 12) / FADE_FRAMES;
            SetFarColor(0, 0, 0);
        }
        offset = PILLAR_PERIOD * 2 - (effect->frame * 500) % (PILLAR_PERIOD * 2);
        if (offset >= PILLAR_PERIOD) {
            offset -= PILLAR_PERIOD;
            flip = 1;
        } else {
            flip = 0;
        }
        g_MagicPillarScale.m[1][1] = 0x1000;
        CompMatrix(&g_MagicPillarWork->turned, &g_MagicPillarScale, &g_MagicPillarWork->mat);
        SetRotMatrix(&g_MagicPillarWork->mat);
        SetTransMatrix(&g_MagicPillarWork->mat);
        for (i = 0; i < 3; i++) {
            g_BattlePrim = MagicAddScrolledModel(&g_MagicPillar, ot, 0, g_BattlePrim, offset, flip);
            offset -= PILLAR_PERIOD;
            flip ^= 1;
        }
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
