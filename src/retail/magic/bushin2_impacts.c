//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14[2];
    s16 scale;
    s16 fade;
    s16 pad1C[2];
} Bushin2ImpactEffect;

extern Bushin2ImpactEffect g_BattleEffectSlots[];

void MagicDrawBushinHit(void) {
    Bushin2ImpactEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX unused[2];

    BattleSetBillboardMatrix(&slot->pos, slot->scale, 0);
    SetFarColor(0, 0, 0);
    g_MagicHitModel.color = slot->fade;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHitModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (slot->frame < 2) {
            slot->scale += 0x2000;
        }
        if (slot->frame >= 2) {
            slot->fade += 0x2A8;
        }
        if (++slot->frame == 8) {
            slot->state = -1;
        }
    }
}

void MagicDrawBushinSpark(void) {
    Bushin2ImpactEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&slot->pos, slot->scale, 0);
    g_MagicSparkDesc.frame = slot->frame;
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicSparkDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->pos.vx += slot->vel.vx;
        slot->pos.vy += slot->vel.vy;
        slot->pos.vz += slot->vel.vz;
        slot->vel.vx = (slot->vel.vx * 192) / 256;
        slot->vel.vy = (slot->vel.vy * 192) / 256;
        slot->vel.vz = (slot->vel.vz * 192) / 256;
        if (++slot->frame == g_MagicSparkMaxFrame) {
            slot->state = -1;
        }
    }
}

void MagicSpawnBushinSparks(SVECTOR* pos, s16 speed, s16 velY, s16 count) {
    Bushin2ImpactEffect* child;
    s16 i;
    s16 angle;

    for (i = 0; i < count; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBushinSpark)];
        child->pos.vx = pos->vx;
        child->pos.vy = pos->vy;
        child->pos.vz = pos->vz;
        angle = rand() % 0x1000;
        child->vel.vx = (rsin(angle) * speed) >> 12;
        child->vel.vz = (rcos(angle) * speed) >> 12;
        child->scale = rand() % 0x1800 + 0x1000;
        child->vel.vy = velY;
    }
}
