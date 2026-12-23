//! PSYQ=3.3 CC1=2.6.3
#include "knights_tunnel.h"

#define TUNNEL_VERTS 288
#define TUNNEL_LENGTH 2462 // of one segment

typedef struct {
    CVECTOR color;
    u8 pad04[8];
    MATRIX mat;
    s32 offsetX;
    s32 offsetY;
} KnightTunnelWork;

extern MATRIX g_MagicTunnelPlace;
extern MovedModelRenderDesc g_MagicTunnelA;
extern MovedModelRenderDesc g_MagicTunnelB;
extern MovedModelRenderDesc g_MagicTunnelC;
extern SVECTOR g_MagicTunnelOffsets[TUNNEL_VERTS];
extern void* g_MagicTunnelPrim; // the first two segments of a frame have their own buffer
extern s32 g_MagicTunnelDrawn;
extern KnightTunnelWork* g_MagicTunnelWork;
extern ModelRenderDesc g_MagicOutRay;
extern KnightSpinWork* g_MagicOutRayWork;
extern s32 g_MagicOutRayAccum;
extern ModelRenderDesc g_MagicInRay;
extern KnightSpinWork* g_MagicInRayWork;
extern s32 g_MagicInRayAccum;

void* MagicAddMovedPrims(MovedModelRenderDesc* desc, u_long** ot, s32 otLen, void* prim);

// Draws the segments one behind the other; every second one is mirrored.
void MagicDrawTunnelSegments(MATRIX* view, s32 scroll, s32 startZ, s32 segments, s32 style) {
    MATRIX m;
    MovedModelRenderDesc* desc;
    s32 i;
    s32 j;
    s32 z;
    s32 frontZ;
    s32 screen;

    switch (style) {
    case 0:
        desc = &g_MagicTunnelA;
        break;
    case 1:
        desc = &g_MagicTunnelB;
        break;
    default:
        desc = &g_MagicTunnelC;
        break;
    }
    frontZ = scroll % (TUNNEL_LENGTH * 2);
    if (frontZ < TUNNEL_LENGTH) {
        desc->base.flags &= ~0x200;
        desc->base.uvOffset &= 0xFF;
    } else {
        frontZ -= TUNNEL_LENGTH;
        desc->base.flags |= 0x200;
        desc->base.uvOffset = (desc->base.uvOffset & 0xFF) | 0x200;
    }
    g_MagicTunnelPlace.t[0] = g_MagicTunnelPlace.t[1] = 0;
    g_MagicTunnelPlace.t[2] = frontZ + startZ;
    z = 0;
    screen = ReadGeomScreen();
    SetGeomScreen(0x100);
    CompMatrix(view, &g_MagicTunnelPlace, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (j = 0; j < TUNNEL_VERTS; j++) {
        g_MagicTunnelOffsets[j].vx = g_MagicTunnelOffsets[j].vy = g_MagicTunnelOffsets[j].vz = 0;
    }
    for (i = 0; i < segments; i++) {
        if (style < 2) {
            if (g_MagicTunnelDrawn >= 2) {
                g_BattlePrim = BattleModelAddPrims2(desc, &g_cDb->ot[0xFFE], 0, g_BattlePrim);
            } else {
                g_MagicTunnelPrim = BattleModelAddPrims2(desc, &g_cDb->ot[0xFFE], 0, g_MagicTunnelPrim);
            }
        } else {
            if (g_MagicTunnelDrawn >= 2) {
                g_BattlePrim = MagicAddMovedPrims(desc, &g_cDb->ot[0xFFE], 0, g_BattlePrim);
            } else {
                g_MagicTunnelPrim = MagicAddMovedPrims(desc, &g_cDb->ot[0xFFE], 0, g_MagicTunnelPrim);
            }
        }
        z += TUNNEL_LENGTH;
        desc->base.flags ^= 0x200;
        desc->base.uvOffset ^= 0x200;
        for (j = TUNNEL_VERTS - 1; j >= 0; j--) {
            g_MagicTunnelOffsets[j].vz = z;
        }
        g_MagicTunnelDrawn++;
    }
    SetGeomScreen(screen);
}

void MagicDrawKnightTunnel(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    KnightTunnel* tunnel = effect->u.tunnel;
    s32 frame;
    s32 t;

    RotMatrixYXZ(&tunnel->rot, &g_MagicTunnelWork->mat);
    ScaleMatrix(&g_MagicTunnelWork->mat, &tunnel->scale);
    frame = effect->frame;
    if (frame < tunnel->fadeIn) {
        t = (frame << 12) / tunnel->fadeIn;
        SetFarColor(0, 0, 0);
        DpqColor(&tunnel->color, 0x1000 - t, &g_MagicTunnelWork->color);
    } else if ((frame -= tunnel->fadeIn) < tunnel->hold) {
        g_MagicTunnelWork->color = tunnel->color;
    } else if ((frame -= tunnel->hold) < tunnel->fadeOut) {
        t = (frame << 12) / tunnel->fadeOut;
        SetFarColor(0, 0, 0);
        DpqColor(&tunnel->color, t, &g_MagicTunnelWork->color);
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicTunnelWork->mat.t[0] = 0;
    g_MagicTunnelWork->mat.t[1] = 0;
    g_MagicTunnelWork->mat.t[2] = 0x100;
    SetFarColor(g_MagicTunnelWork->color.r, g_MagicTunnelWork->color.g, g_MagicTunnelWork->color.b);
    ReadGeomOffset(&g_MagicTunnelWork->offsetX, &g_MagicTunnelWork->offsetY);
    SetGeomOffset(160, 83);
    MagicDrawTunnelSegments(&g_MagicTunnelWork->mat, effect->frame * tunnel->speed + tunnel->startScroll,
                            tunnel->startZ, tunnel->segments, tunnel->style);
    SetGeomOffset(g_MagicTunnelWork->offsetX, g_MagicTunnelWork->offsetY);
    if (!g_BattlePaused) {
        tunnel->rot.vx += tunnel->spin.vx;
        tunnel->rot.vy += tunnel->spin.vy;
        tunnel->rot.vz += tunnel->spin.vz;
        effect->frame++;
    }
}

void MagicSpawnTunnel(KnightTunnel* tunnel) {
    g_BattleEffectSlots[BattleEffectRegister(MagicDrawKnightTunnel)].u.tunnel = tunnel;
}

// A ray that flies out from the middle of the screen and gets shorter.
void MagicDrawOutRay(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    s32 t;
    s32 distance;

    g_MagicOutRayWork->rot.vx = 0;
    g_MagicOutRayWork->rot.vy = 0;
    g_MagicOutRayWork->rot.vz = effect->angle;
    RotMatrixYXZ(&g_MagicOutRayWork->rot, &g_MagicOutRayWork->mat);
    t = 0x1000 - MagicEaseZero((effect->frame << 12) / 10, 0x4E0);
    distance = (effect->distance * t) >> 12;
    g_MagicOutRayWork->mat.t[0] = -((distance * rsin(effect->angle)) >> 12);
    g_MagicOutRayWork->mat.t[1] = ((distance * rcos(effect->angle)) >> 12) - 37;
    g_MagicOutRayWork->mat.t[2] = 0x200;
    g_MagicOutRayWork->scale.vx = 0x20;
    g_MagicOutRayWork->scale.vy = (t << 8) >> 12;
    g_MagicOutRayWork->scale.vz = 0;
    ScaleMatrix(&g_MagicOutRayWork->mat, &g_MagicOutRayWork->scale);
    SetRotMatrix(&g_MagicOutRayWork->mat);
    SetTransMatrix(&g_MagicOutRayWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicOutRay, &g_cDb->ot[0xFFD], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame >= 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicEmitTunnelRays(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    KnightTunnelEffect* ray;
    s32 frame;
    s32 rate;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 30) {
            rate = (((frame << 12) / 30) * 0x400) >> 12;
        } else if ((frame -= 30) < 56) {
            rate = 0x400;
        } else if ((frame -= 56) < 37) {
            rate = 0x400 + ((-0x400 * ((frame << 12) / 37)) >> 12);
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicOutRayAccum += rate;
        while (g_MagicOutRayAccum >= 0x100) {
            ray = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOutRay)];
            ray->distance = rand() % 200 + 300;
            ray->drift = -ray->distance / 10;
            ray->angle = rand() & 0xFFF;
            g_MagicOutRayAccum -= 0x100;
        }
        effect->frame++;
    }
}

// The same ray in the other direction.
void MagicDrawInRay(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    s32 t;
    s32 distance;

    g_MagicInRayWork->rot.vx = 0;
    g_MagicInRayWork->rot.vy = 0;
    g_MagicInRayWork->rot.vz = effect->angle;
    RotMatrixYXZ(&g_MagicInRayWork->rot, &g_MagicInRayWork->mat);
    t = (effect->frame << 12) / 10;
    t = MagicEaseZero(t, -0x4E0);
    distance = (effect->distance * t) >> 12;
    g_MagicInRayWork->mat.t[0] = -((distance * rsin(effect->angle)) >> 12);
    g_MagicInRayWork->mat.t[1] = ((distance * rcos(effect->angle)) >> 12) - 37;
    g_MagicInRayWork->mat.t[2] = 0x200;
    g_MagicInRayWork->scale.vx = 0x20;
    g_MagicInRayWork->scale.vy = (t << 8) >> 12;
    g_MagicInRayWork->scale.vz = 0;
    ScaleMatrix(&g_MagicInRayWork->mat, &g_MagicInRayWork->scale);
    SetRotMatrix(&g_MagicInRayWork->mat);
    SetTransMatrix(&g_MagicInRayWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicInRay, &g_cDb->ot[0xFFD], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame >= 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicGatherTunnelRays(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    KnightTunnelEffect* ray;
    s32 frame;
    s32 rate;
    s32 t;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 57) {
            t = (frame << 12) / 57;
            rate = (t * 0x300) >> 12;
        } else if ((frame -= 57) < 132) {
            rate = 0x300;
        } else if ((frame -= 132) < 15) {
            t = (frame << 12) / 15;
            rate = 0x300 + ((-0x300 * t) >> 12);
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicInRayAccum += rate;
        while (g_MagicInRayAccum >= 0x100) {
            ray = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawInRay)];
            ray->distance = rand() % 200 + 300;
            ray->angle = rand() & 0xFFF;
            g_MagicInRayAccum -= 0x100;
        }
        effect->frame++;
    }
}
