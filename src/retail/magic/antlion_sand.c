//! PSYQ=3.5
// antlion
#include "antlion.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR speed;
    s16 pad14[6];
} AntlionSandEffect;

extern AntlionSandEffect g_BattleEffectSlots[];

// A grain of sand that jumps up and is carried around the middle of the pit.
void MagicDrawSandParticle(void) {
    AntlionSandEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    POLY_F4* poly = (POLY_F4*)g_BattlePrim;
    s32 frame = effect->frame;
    u16 x;
    u16 y;

    if (frame < 10) {
        *(s32*)&poly->r0 = *(s32*)&g_MagicSandColor;
    } else {
        frame -= 10;
        if (frame < 5) {
            DpqColor(&g_MagicSandColor, (frame << 12) / 5, (CVECTOR*)&poly->r0);
            poly->code = 0x2A;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    g_MagicSandWork->otz = RotTransPers(&effect->pos, (s32*)&poly->x0, &g_MagicSandWork->p, &g_MagicSandWork->flag);
    if (!(g_MagicSandWork->flag & 0x60000)) {
        poly->tag = 0x05000000;
        x = poly->x0;
        y = poly->y0;
        poly->x2 = x;
        poly->x1 = poly->x3 = x + 2;
        poly->y1 = y;
        poly->y2 = poly->y3 = y + 2;
        AddPrim(&g_cDb->ot[g_MagicSandWork->otz >> 2], poly);
        g_BattlePrim = poly + 1;
    }
    if (!g_BattlePaused) {
        effect->frame++;
        g_MagicSandWork->rot.vx = 0;
        g_MagicSandWork->rot.vy = 128;
        g_MagicSandWork->rot.vz = 0;
        RotMatrix(&g_MagicSandWork->rot, &g_MagicSandWork->mat);
        g_MagicSandWork->rot.vx = effect->pos.vx;
        g_MagicSandWork->rot.vy = effect->pos.vy + effect->speed.vy;
        g_MagicSandWork->rot.vz = effect->pos.vz;
        ApplyMatrixSV(&g_MagicSandWork->mat, &g_MagicSandWork->rot, &effect->pos);
        effect->speed.vy = (effect->speed.vy * 7) >> 3;
    }
}

// Throws up to three grains in a frame, wherever the pit is already open.
void MagicSpawnSandParticles(void) {
    AntlionSandEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    AntlionSandEffect* sand;
    s32 frame;
    s32 time;
    s32 rate;
    s32 angle;
    s32 distance;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < 30) {
        time = (frame << 12) / 30;
        rate = (time * 0x300) >> 12;
    } else {
        frame -= 30;
        if (frame < 60) {
            rate = 0x300;
        } else {
            frame -= 60;
            if (frame < 30) {
                time = (frame << 12) / 30;
                rate = ((0x1000 - time) * 0x300) >> 12;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    g_MagicSandAccum += rate;
    while (rate >= 0x100) {
        rate -= 0x100;
        sand = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSandParticle)];
        angle = rand() & 0xFFF;
        distance = (((g_MagicPitScale * 0x1000) >> 12) * (rand() & 0xFFF)) >> 12;
        sand->pos.vx = (rsin(angle) * distance) >> 12;
        sand->pos.vz = (rcos(angle) * distance) >> 12;
        sand->pos.vy = MagicGetPitHeight(&sand->pos);
        sand->speed.vy = -(rand() % 100 + 200);
    }
    effect->frame++;
}
