//! PSYQ=3.5
#include "ifleet.h"

#define CHARGE_VERTICES 137
#define PLACE_MATRIX ((MATRIX*)0x1F800000)
#define VIEW_MATRIX ((MATRIX*)0x1F800020)

extern IfleetEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicCharge;
extern MATRIX g_MagicChargeMat;
extern SVECTOR g_MagicChargeVertices[CHARGE_VERTICES]; // of the model

void MagicDrawIfleetSpark(void);
void MagicDrawIfleetShockwave(void);

// The wall of fire that Ifrit pushes over the targets. Sparks and shock waves come off it.
void MagicDrawIfleetCharge(void) {
    IfleetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* placeMatrix = PLACE_MATRIX;
    SVECTOR* direction = (SVECTOR*)0x1F800040;
    VECTOR* place = (VECTOR*)0x1F800048;
    s32 frame = slot->frame;
    IfleetEffect* child;
    SVECTOR* vertex;
    long flag;
    s32 i;

    if (frame < 20) {
        g_MagicChargeMat.m[2][2] = -(frame * 0x1500 / 20 + 0x300);
        g_MagicChargeMat.t[2] = frame * 1500 - 5000;
    } else {
        slot->state = -1;
        return;
    }
    CompMatrix(&g_MagicPlace, &g_MagicChargeMat, PLACE_MATRIX);
    CompMatrix(&g_BattleWorldView.m, PLACE_MATRIX, VIEW_MATRIX);
    SetRotMatrix(VIEW_MATRIX);
    SetTransMatrix(VIEW_MATRIX);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCharge, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (slot->frame % 2 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIfleetShockwave)];
            child->pos.vx = g_MagicChargeMat.t[0];
            child->pos.vy = g_MagicChargeMat.t[1];
            child->pos.vz = g_MagicChargeMat.t[2] - 1000;
            child->velocity.vx = rand() % 256 + 0x300;
            child->velocity.vy = rand() % 512 + 0x400;
        }
        SetRotMatrix(placeMatrix);
        SetTransMatrix(placeMatrix);
        for (i = 0; i < 15; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIfleetSpark)];
            vertex = g_MagicChargeVertices;
            vertex += rand() % CHARGE_VERTICES;
            RotTrans(vertex, place, &flag);
            child->pos.vx = place->vx;
            child->pos.vy = place->vy;
            child->pos.vz = place->vz;
            direction->vx = vertex->vx / 2;
            direction->vy = vertex->vy / 2;
            direction->vz = rand() % 50;
            ApplyRotMatrix(direction, place);
            child->velocity.vx = place->vx;
            child->velocity.vy = place->vy;
            child->velocity.vz = place->vz;
            child->frame = 15;
        }
        slot->frame++;
    }
}
