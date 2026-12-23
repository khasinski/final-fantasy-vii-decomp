//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"
#include <psxsdk/inline_o.h>

#define gte_stdp(r1)                                                                                                   \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("swc2  $8,0($12)" : : : "$12", "$13", "$14", "$15", "memory");                                \
    }

#define CLIP_FLAGS 0x60000

extern s32 g_MagicRayAngle;
extern SVECTOR g_MagicRayPoints[3];

// A thin triangle that opens, turns and closes again.
void MagicDrawRay(void) {
    MATRIX* matrix = (MATRIX*)0x1F800000;
    s32* depth = (s32*)0x1F800020;
    s32* interpolation = (s32*)0x1F800024;
    s32* flag = (s32*)0x1F800028;
    DVECTOR* screen = (DVECTOR*)0x1F80002C;
    s32* offsetX = (s32*)0x1F800030;
    s32* offsetY = (s32*)0x1F800034;
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    POLY_G3* poly;
    s32 frame;
    s32 width;

    frame = effect->frame;
    if (frame < 5) {
        width = effect->scale * frame / 5;
    } else if ((frame -= 5) < 1) {
        width = effect->scale;
    } else if ((frame -= 1) < 5) {
        width = effect->scale + -effect->scale * frame / 5;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicRayPoints[0].vx = -width;
    g_MagicRayPoints[1].vx = width;
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    *depth = RotTransPers(&effect->pos, (long*)screen, (long*)interpolation, (long*)flag);
    ReadGeomOffset((long*)offsetX, (long*)offsetY);
    RotMatrixYXZ(&effect->velocity, matrix);
    matrix->t[0] = (screen->vx - *offsetX) * 8;
    matrix->t[1] = (screen->vy - *offsetY) * 8;
    matrix->t[2] = ReadGeomScreen() * 8;
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    poly = g_MagicPrimBuffer;
    gte_ldv3(&g_MagicRayPoints[0], &g_MagicRayPoints[1], &g_MagicRayPoints[2]);
    gte_rtpt();
    gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
    gte_stdp(interpolation);
    gte_stflg(flag);
    gte_avsz3();
    gte_stotz(interpolation);
    if (!(*flag & CLIP_FLAGS)) {
        poly->tag = 6 << 24;
        *(u32*)&poly->r0 = *(u32*)&poly->r1 = 0x32001010;
        *(u32*)&poly->r2 = 0x32FFFFFF;
        AddPrim(&g_cDb->ot[*depth >> 2], poly);
        g_MagicPrimBuffer = poly + 1;
    }
    if (!g_BattlePaused) {
        effect->frame++;
        effect->velocity.vz += effect->spin;
    }
}

// One ray a frame, at least a quarter of the circle from the last.
void MagicAddRays(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* ray;
    s32 count;
    s32 turn;

    if (!g_BattlePaused) {
        for (count = ((effect->frame * 256) & 0xFF) + 256; count >= 256; count -= 256) {
            ray = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
            ray->pos = effect->pos;
            ray->velocity.vx = 0;
            ray->velocity.vy = 0;
            turn = (rand() & 0x7FF) + 1024;
            ray->velocity.vz = g_MagicRayAngle = (turn + g_MagicRayAngle) & 0xFFF;
            ray->scale = rand() % 200 + 100;
            ray->spin = rand() % 48 + 16;
            if (rand() & 1) {
                ray->spin = -ray->spin;
            }
        }
        effect->frame++;
        if (effect->frame >= 54) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
