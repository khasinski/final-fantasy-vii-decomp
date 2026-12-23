//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct Vahamut2RockSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 padC;
    s16 velY;
    s16 pad10[2];
    u8 rx;
    u8 ry;
    u8 rz;
    u8 pad17;
    s16 scale;
    s16 pad1A[3];
} Vahamut2RockSlot;

typedef struct Vahamut2RockWork {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
} Vahamut2RockWork;

extern Vahamut2RockSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern ModelRenderDesc g_MagicVahamut2FlareDesc;
extern SVECTOR g_MagicVahamut2FlarePos;
extern ModelRenderDesc g_MagicVahamut2RockDesc;
extern Vahamut2RockWork* g_MagicVahamut2RockWork;
extern MATRIX g_MagicVahamut2CameraMat;
extern void* g_MagicVahamut2RockModels[];

extern s32 MagicEase(s32 t, s32 mode);
extern void MagicVahamut2SetBillboard(SVECTOR* pos, s32 scale, s32 zOff);

void MagicVahamut2FlarePulse(void) {
    Vahamut2RockSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 scale;

    if (frame < 15) {
        g_MagicVahamut2FlareDesc.color = 0;
    } else {
        frame -= 15;
        if (frame < 15) {
            g_MagicVahamut2FlareDesc.color = (frame << 12) / 15;
        } else {
            slot->state = -1;
            return;
        }
    }

    scale = 0x500 + ((MagicEase((slot->frame << 12) / 30, -528) * 0x4B00) >> 12);
    MagicVahamut2SetBillboard(&g_MagicVahamut2FlarePos, (s16)scale, 0);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicVahamut2FlareDesc, &g_cDb->ot[4092], 0, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}

s32 MagicVahamut2RockOffsetX(s32 y) {
    return (y * -5000) / -20000;
}

void MagicVahamut2RockFall(void) {
    Vahamut2RockSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 xOff;

    g_MagicVahamut2RockWork->rot.vx = slot->rx << 4;
    g_MagicVahamut2RockWork->rot.vy = slot->ry << 4;
    g_MagicVahamut2RockWork->rot.vz = slot->rz << 4;
    RotMatrixYXZ(&g_MagicVahamut2RockWork->rot, &g_MagicVahamut2RockWork->mat);

    xOff = MagicVahamut2RockOffsetX(slot->pos.vy);
    g_MagicVahamut2RockWork->mat.t[0] = slot->pos.vx + xOff;
    g_MagicVahamut2RockWork->mat.t[1] = slot->pos.vy;
    g_MagicVahamut2RockWork->mat.t[2] = slot->pos.vz;

    g_MagicVahamut2RockWork->scale.vx = g_MagicVahamut2RockWork->scale.vy =
        g_MagicVahamut2RockWork->scale.vz = slot->scale;
    ScaleMatrix(&g_MagicVahamut2RockWork->mat, &g_MagicVahamut2RockWork->scale);

    CompMatrix(&g_MagicVahamut2CameraMat, &g_MagicVahamut2RockWork->mat, &g_MagicVahamut2RockWork->mat);
    SetRotMatrix(&g_MagicVahamut2RockWork->mat);
    SetTransMatrix(&g_MagicVahamut2RockWork->mat);

    g_MagicVahamut2RockDesc.model = g_MagicVahamut2RockModels[slot->state];
    g_BattlePrim = BattleModelAddPrims(&g_MagicVahamut2RockDesc, g_cDb->ot, 12, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->pos.vy += slot->velY;
        if (slot->pos.vy >= 0) {
            slot->state = -1;
            return;
        }
        slot->velY = ((slot->velY * 63) >> 6) + 60;
        slot->frame++;
        slot->rx += 1;
        slot->ry += 8;
        slot->rz += 16;
    }
}
