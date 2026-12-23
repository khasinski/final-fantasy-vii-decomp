//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[4];
    s16 scale;
    s16 spin;
} Vahamut0SparkEffect;

extern Vahamut0SparkEffect g_BattleEffectSlots[];

// A turning ray around the mouth: a triangle drawn flat on the screen.
void MagicUpdateSpark(void) {
    Vahamut0SparkEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    POLY_G3* prim;
    s32 depth;
    s32 t;

    if (frame < 3) {
        t = (frame << 12) / 3;
        g_MagicSparkWork->scale.vx = (slot->scale * t) >> 12;
    } else {
        frame -= 3;
        if (frame < 6) {
            g_MagicSparkWork->scale.vx = slot->scale;
        } else {
            frame -= 6;
            if (frame < 3) {
        t = (frame << 12) / 3;
                g_MagicSparkWork->scale.vx = (slot->scale * (0x1000 - t)) >> 12;
            } else {
                slot->state = -1;
                return;
            }
        }
    }

    SetRotMatrix(&VAHAMUT0_MOUTH_MATRIX);
    SetTransMatrix(&VAHAMUT0_MOUTH_MATRIX);
    g_MagicSparkWork->depth = RotTransPers(&slot->pos, (long*)&g_MagicSparkWork->screen, &g_MagicSparkWork->depthCue,
                                           &g_MagicSparkWork->flag);
    RotMatrixYXZ(&slot->rot, &g_MagicSparkWork->mat);
    ReadGeomOffset(&g_MagicSparkWork->centerX, &g_MagicSparkWork->centerY);
    g_MagicSparkWork->mat.t[0] = g_MagicSparkWork->screen.vx - g_MagicSparkWork->centerX;
    g_MagicSparkWork->mat.t[1] = g_MagicSparkWork->screen.vy - g_MagicSparkWork->centerY;
    g_MagicSparkWork->mat.t[2] = ReadGeomScreen();
    g_MagicSparkWork->scale.vy = g_MagicSparkWork->scale.vz = 0x1000;
    ScaleMatrix(&g_MagicSparkWork->mat, &g_MagicSparkWork->scale);
    SetRotMatrix(&g_MagicSparkWork->mat);
    SetTransMatrix(&g_MagicSparkWork->mat);
    prim = MagicProjectTriG3();
    *(u32*)&prim->r0 = 0x32808080;
    *(u32*)&prim->r1 = 0x802020;
    *(u32*)&prim->r2 = 0x802020;
    depth = g_MagicSparkWork->depth >> 2;
    if (depth > 0) {
        AddPrim(&g_cDb->ot[depth], prim);
    }
    if (!g_BattlePaused) {
        slot->frame++;
        slot->rot.vz += slot->spin;
    }
}

// Starts one ray per frame, each turned away from the last. The budget is in 1/256 rays.
void MagicSpawnVahamutSparks(void) {
    Vahamut0SparkEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut0SparkEffect* child;
    s32 budget;
    s32 angle;
    s32 startFrame;

    if (!g_BattlePaused) {
        budget = 0x100;
        // The mask changes nothing here, but the original register of the start frame depends on it.
        startFrame = slot->frame & 0x7FFF;
        budget += (budget * startFrame) & 0xFF;
        while (budget >= 0x100) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSpark)];
            startFrame = (u16)slot->frame;
            child->state = startFrame;
            child->pos.vy = 150;
            child->pos.vx = 0;
            child->pos.vz = -750;
            child->rot.vy = 0;
            child->rot.vx = 0;
            angle = (rand() & 0x7FF) + 0x400;
            angle += g_MagicSparkAngle;
            child->rot.vz = g_MagicSparkAngle = angle;
            child->spin = rand() % 32 + 32;
            if (rand() & 0x800) {
                child->spin = -child->spin;
            }
            budget -= 0x100;
            child->scale = rand() % 2560 + 0x600;
        }
        slot->frame++;
        if (slot->frame >= 63) {
            slot->state = -1;
        }
    }
}
