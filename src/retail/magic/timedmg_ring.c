//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} TimeDmgRingEffect;

extern TimeDmgRingEffect g_BattleEffectSlots[];
extern TimeDmgSpriteDesc g_MagicRingDesc;
extern MATRIX g_MagicRingMat;

// Sixteen sprites on a wavy ring that opens, turns about the target and flies apart.
void MagicDrawClockRing(void) {
    TimeDmgRingEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR* point = (SVECTOR*)0x1F800008;
    MATRIX* rotation = (MATRIX*)0x1F800010;
    DVECTOR* screen = (DVECTOR*)0x1F800030;
    MATRIX* view = (MATRIX*)0x1F800034;
    s32 frame = effect->frame;
    s32 radius;
    s32 ox;
    s32 oy;
    s32 p;
    s32 flag;
    s32 i;

    if (frame < 10) {
        g_MagicRingDesc.color.r = g_MagicRingDesc.color.g = g_MagicRingDesc.color.b = (frame << 7) / 10;
        radius = frame * 100;
    } else if ((frame -= 10) < 25) {
        g_MagicRingDesc.color.r = g_MagicRingDesc.color.g = g_MagicRingDesc.color.b = 0x80;
        radius = 1000;
    } else if ((frame -= 25) < 10) {
        g_MagicRingDesc.color.r = g_MagicRingDesc.color.g = g_MagicRingDesc.color.b = -(frame << 7) / 10 + 0x80;
        radius = frame * 400 + 1000;
    } else {
        effect->state = -1;
        return;
    }
    ReadGeomOffset(&ox, &oy);
    RotMatrixYXZ(&effect->rot, rotation);
    rotation->t[0] = 0;
    rotation->t[1] = 0;
    rotation->t[2] = ReadGeomScreen() * 5;
    for (i = 0; i < 16; i++) {
        SetRotMatrix(rotation);
        SetTransMatrix(rotation);
        point->vx = (rsin(i * 0x100) * radius) >> 12;
        point->vy = (rsin(i * 0x400) * radius) >> 15;
        point->vz = (rcos(i * 0x100) * radius) >> 12;
        RotTransPers(point, (u_long*)screen, &p, &flag);
        view->t[0] = (screen->vx - ox) + (g_MagicScreenPos.vx - ox) * 5;
        view->t[1] = (screen->vy - oy) + (g_MagicScreenPos.vy - oy) * 5;
        view->t[2] = rotation->t[2];
        SetRotMatrix(&g_MagicRingMat);
        SetTransMatrix(view);
        g_MagicPrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicRingDesc, &g_cDb->otFront[2], 0, g_MagicPrim);
    }
    if (!g_BattlePaused) {
        if (effect->frame < 35) {
            effect->rot.vx += 0x10;
            effect->rot.vy += 0xC0;
            effect->rot.vz += 0x40;
        }
        effect->frame++;
    }
}
