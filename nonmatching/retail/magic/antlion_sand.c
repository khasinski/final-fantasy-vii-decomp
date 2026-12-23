//! PSYQ=3.5
#include "antlion.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 velY;
    s16 pad10[8];
} AntlionSandEffect;

extern AntlionSandEffect g_BattleEffectSlots[];

void MagicDrawSandParticle(void) {
    AntlionSandEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    POLY_F4* poly = (POLY_F4*)g_BattlePrim;
    s32 frame = slot->frame;

    if (frame < 10) {
        *(CVECTOR*)&poly->r0 = g_MagicSandColor;
    } else {
        frame -= 10;
        if (frame < 5) {
            DpqColor(&g_MagicSandColor, (frame << 12) / 5, (CVECTOR*)&poly->r0);
            poly->code = 0x2A;
        } else {
            slot->state = -1;
            return;
        }
    }

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    g_MagicSandWork->otz = RotTransPers(&slot->pos, (u_long*)&poly->x0, &g_MagicSandWork->p, &g_MagicSandWork->flag);
    if (!(g_MagicSandWork->flag & 0x60000)) {
        setlen(poly, 5);
        poly->x2 = poly->x0;
        poly->x3 = poly->x1 = poly->x0 + 2;
        poly->y1 = poly->y0;
        poly->y3 = poly->y2 = poly->y0 + 2;
        AddPrim(&g_cDb->ot[g_MagicSandWork->otz >> 2], poly);
        g_BattlePrim = poly + 1;
    }

    if (!g_BattlePaused) {
        slot->frame++;
        g_MagicSandWork->rot.vx = 0;
        g_MagicSandWork->rot.vy = 0x80;
        g_MagicSandWork->rot.vz = 0;
        RotMatrix(&g_MagicSandWork->rot, &g_MagicSandWork->mat);
        g_MagicSandWork->rot.vx = slot->pos.vx;
        g_MagicSandWork->rot.vy = slot->pos.vy + slot->velY;
        g_MagicSandWork->rot.vz = slot->pos.vz;
        ApplyMatrixSV(&g_MagicSandWork->mat, &g_MagicSandWork->rot, &slot->pos);
        slot->velY = (slot->velY * 7) >> 3;
    }
}

void MagicSpawnSandParticles(void) {
    AntlionSandEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    AntlionSandEffect* child;
    s32 frame;
    s32 rate;
    s32 angle;
    s32 dist;

    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame < 30) {
            rate = (((frame << 12) / 30) * 0x300) >> 12;
        } else {
            frame -= 30;
            if (frame < 60) {
                rate = 0x300;
            } else {
                frame -= 60;
                if (frame < 30) {
                    rate = (((0x1000 - (frame << 12) / 30) * 0x300) >> 12);
                } else {
                    slot->state = -1;
                    return;
                }
            }
        }

        g_MagicSandAccum += rate;
        while (rate >= 0x100) {
            rate -= 0x100;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSandParticle)];
            angle = rand() & 0xFFF;
            dist = ((rand() & 0xFFF) * ((g_MagicPitScale << 12) >> 12)) >> 12;
            child->pos.vx = (rsin(angle) * dist) >> 12;
            child->pos.vz = (rcos(angle) * dist) >> 12;
            child->pos.vy = MagicGetPitHeight(&child->pos);
            child->velY = -(rand() % 100 + 200);
        }
        slot->frame++;
    }
}
