//! PSYQ=3.3 CC1=2.6.3
#include "mizufuki.h"

#ifndef RETAIL_JP
extern void* g_BattlePrim;
#endif
extern SpriteRenderDesc g_MagicStream;
extern s32 g_MagicStreamFrames;
extern SpriteRenderDesc g_MagicFoam;
extern SpriteAnim* g_MagicFoamAnims[2];

#ifndef RETAIL_JP
void MagicDrawSpray(void) {
    s32 p;
    s32 flag;
    s32 otz;
    TILE_1* prim;
    MagicWaterEffect* effect = CURRENT_DETACHED;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_BattlePrim;
    SetTile1(prim);
    otz = RotTransPers(&effect->pos, (s32*)&prim->x0, &p, &flag);
    if (otz > 0) {
        prim->r0 = prim->g0 = prim->b0 = 0x80;
        AddPrim(&g_cDb->ot[otz >> 2], prim);
        g_BattlePrim = prim + 1;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx -= effect->velocity.vx / 4;
        effect->velocity.vy -= effect->velocity.vy / 4;
        effect->velocity.vz -= effect->velocity.vz / 4;
        effect->frame++;
        if (effect->frame == SPRAY_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
#endif

void MagicDrawStream(void) {
    MagicWaterEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicStream.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStream, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
        if (effect->frame == g_MagicStreamFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Foam spirals up around the fountain.
void MagicDrawFoam(void) {
    SVECTOR pos;
    MagicWaterEffect* effect = CURRENT_EFFECT;

    pos.vx = effect->pos.vx + ((rsin(effect->angle) * effect->radius) >> 12);
    pos.vz = effect->pos.vz + ((rcos(effect->angle) * effect->radius) >> 12);
    pos.vy = effect->pos.vy;
    BattleSetBillboardMatrix(&pos, 0x1000, 0);
    g_MagicFoam.frames = g_MagicFoamAnims[effect->type];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFoam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 200;
        effect->angle += 0x100;
        effect->radius += 100;
        effect->frame++;
        if (effect->frame == FOAM_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
