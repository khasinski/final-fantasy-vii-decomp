//! PSYQ=3.3 CC1=2.6.3
#include "angermax.h"
#include "weapon_model.h"
#include "effect_prims.h"

#define SPARK_FRAMES 5

extern ModelRenderDesc g_MagicHit;
extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim g_MagicFlashFrames;

// Scratchpad work area of a projection
typedef struct {
    s32 otz;
    s32 p;
    s32 flag;
} MagicProjectWork;

extern MagicProjectWork* g_MagicProjectWork;

// A single frame of light on the target.
void MagicDrawHit(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x800, effect->depthBias);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHit, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawFlash(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, effect->depthBias);
    g_MagicFlash.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicFlashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// One glowing pixel: it fades within five frames while it slows down and drops.
void MagicDrawSpark(void) {
    TILE* tile = g_MagicPrimBuffer;
    MagicSlashEffect* effect = CURRENT_EFFECT;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    g_MagicProjectWork->otz =
        RotTransPers(&effect->pos, (u_long*)&tile->x0, &g_MagicProjectWork->p, &g_MagicProjectWork->flag);
    if (!(g_MagicProjectWork->flag & GTE_CLIP_FLAGS)) {
        tile->tag = PRIM_LENGTH(3);
        SetFarColor(0, 0, 0);
        DpqColor(&effect->color, (effect->frame << 12) / SPARK_FRAMES, (CVECTOR*)&tile->r0);
        *(u32*)&tile->w = 0x20002; // two by two pixels
        AddPrim(&g_cDb->ot[g_MagicProjectWork->otz >> 2], tile);
        g_MagicPrimBuffer = tile + 1;
    }
    if (!g_BattlePaused) {
        if (++effect->frame >= SPARK_FRAMES) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = effect->velocity.vx * 7 >> 3;
        effect->velocity.vy = (effect->velocity.vy * 7 >> 3) + 10;
        effect->velocity.vz = effect->velocity.vz * 7 >> 3;
    }
}
