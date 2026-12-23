//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

extern TuponEffect g_BattleEffectSlots[];

// A piece of the ground. uvOffset selects the part of the ground texture it shows.
void MagicDrawDebrisModel(MATRIX* mat, s32 index, u16 uvOffset) {
    g_MagicDebrisModel.model = g_MagicDebrisModels[index];
    g_MagicDebrisModel.uvOffset = uvOffset;
    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicDebrisModel, g_cDb->ot, 12, g_BattlePrim);
}

void MagicUpdateDebrisRock(void) {
    TuponEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 scale;

    g_MagicDebrisWork->rot.vx = slot->rotX << 4;
    g_MagicDebrisWork->rot.vy = slot->rotY << 4;
    g_MagicDebrisWork->rot.vz = slot->rotZ << 4;
    RotMatrixYXZ(&g_MagicDebrisWork->rot, &g_MagicDebrisWork->mat);
    g_MagicDebrisWork->mat.t[0] = slot->pos.vx;
    g_MagicDebrisWork->mat.t[1] = slot->pos.vy;
    g_MagicDebrisWork->mat.t[2] = slot->pos.vz;
    scale = slot->scale;
    g_MagicDebrisWork->scale.vx = g_MagicDebrisWork->scale.vy = g_MagicDebrisWork->scale.vz = scale;
    ScaleMatrix(&g_MagicDebrisWork->mat, &g_MagicDebrisWork->scale);
    CompMatrix(&g_MagicView, &g_MagicDebrisWork->mat, &g_MagicDebrisWork->mat);
    MagicDrawDebrisModel(&g_MagicDebrisWork->mat, slot->state, slot->uvOffset);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 15) {
            slot->state = EFFECT_DONE;
        } else {
            slot->pos.vy += slot->velocity.vy;
            slot->rotX += 1;
            slot->rotY += 16;
            slot->rotZ += 32;
        }
    }
}

// The whirlwind tears two pieces per frame out of the ground around it.
void MagicSpawnDebrisRocks(void) {
    TuponEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    TuponEffect* rock;
    s32 angle;
    s32 radius;
    s32 x;
    s32 z;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 2; i++) {
            rock = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDebrisRock)];
            rock->state = rand() % 3;
            angle = rand() & 0xFFF;
            radius = rand() % 4000 + 1000;
            x = (radius * rsin(angle)) >> 12;
            z = (radius * rcos(angle)) >> 12;
            rock->pos.vx = x;
            rock->pos.vy = 0;
            rock->pos.vz = z + SUMMON_DISTANCE;
            rock->velocity.vy = -(rand() % 200 + 400);
            *(s32*)&rock->rotX = rand() & 0xFFFFFF;
            rock->scale = rand() % 384 + 128;
            rock->uvOffset = (u8)((x + 5000) / 250 + 20) | ((u8)((z + 5000) / 250 + 20) << 8);
        }
        slot->frame++;
        if (slot->frame >= 50) {
            slot->state = EFFECT_DONE;
        }
    }
}

void MagicDrawSpinGlobe(void) {
    TuponEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    CompMatrix(&g_MagicView, &g_MagicGlobeMat, g_MagicGlobeWork);
    SetRotMatrix(g_MagicGlobeWork);
    SetTransMatrix(g_MagicGlobeWork);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGlobeModel, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 120) {
            slot->state = EFFECT_DONE;
        } else {
            RotMatrixY(0x10, &g_MagicGlobeMat);
        }
    }
}
