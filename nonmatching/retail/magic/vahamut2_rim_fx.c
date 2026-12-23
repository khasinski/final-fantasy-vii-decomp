//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[6];
    s16 scale;
    s16 pad1A[3];
} Vahamut2RimEffect;

extern Vahamut2RimEffect g_BattleEffectSlots[];

void MagicDrawFlareSmoke(void) {
    Vahamut2RimEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* mat = MagicSetBillboardAt(&slot->pos, slot->scale, -1000);

    if (mat->t[2] > 0) {
        BattleAddDrawModePrim((u_long*)g_cDb->ot[mat->t[2] >> 4], 0x20);
        g_MagicSmokeDesc.frame = slot->frame;
        g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicSmokeDesc, g_cDb->ot, 12, g_BattlePrim);
    }
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= g_MagicSmokeMaxFrame || slot->frame + slot->startFrame >= 45) {
            slot->startFrame = -1;
        }
    }
}

void MagicRandRimPoint(SVECTOR* out) {
    s32 i = rand() % 24;
    SVECTOR* p0 = &g_MagicRimModel.verts[i];
    SVECTOR* p1 = &g_MagicRimModel.verts[(i + 1) % 24];
    s32 t = rand() & 0xFFF;
    s32 inv = 0x1000 - t;

    out->vx = (p0->vx * t + p1->vx * inv) >> 12;
    out->vy = (p0->vy * t + p1->vy * inv) >> 12;
    out->vz = (p0->vz * t + p1->vz * inv) >> 12;
}

void MagicSpawnFlareSmoke(void) {
    Vahamut2RimEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut2RimEffect* child;
    s32 frame;
    s32 rate;

    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame < 20) {
            rate = ((((frame << 12) / 20) * 0x80) >> 12) + 0x80;
        } else {
            frame -= 20;
            if (frame < 25) {
                rate = 0x100;
            } else {
                slot->startFrame = -1;
                return;
            }
        }
        rate += (rate * slot->frame) & 0xFF;
        while (rate >= 0x100) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareSmoke)];
            child->startFrame = slot->frame;
            MagicRandRimPoint(&child->pos);
            child->scale = rand() % 0x1000 + 0x3000;
            rate -= 0x100;
        }
        slot->frame++;
    }
}

void MagicDrawRimSpark(void) {
    Vahamut2RimEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    MagicSetBillboardAt(&slot->pos, slot->scale, 0);
    g_MagicSparkDesc.frame = slot->frame | 0x8000;
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicSparkDesc, g_cDb->ot, 12, g_BattlePrim);
    slot->frame++;
    if (slot->frame >= g_MagicSparkMaxFrame) {
        slot->startFrame = -1;
    }
}

void MagicSpawnRimSparks(void) {
    Vahamut2RimEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut2RimEffect* child;
    s32 rem;

    if (!g_BattlePaused) {
        rem = 0x400;
        while (rem >= 0x100) {
            rem -= 0x100;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRimSpark)];
            MagicRandRimPoint(&child->pos);
            child->scale = rand() % 0x3000 + 0x5000;
        }
        slot->frame++;
        if (slot->frame >= 4) {
            slot->startFrame = -1;
        }
    }
}
