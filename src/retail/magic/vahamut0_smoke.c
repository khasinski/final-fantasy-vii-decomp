//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0SmokeSpawnEffect;

extern Vahamut0SmokeSpawnEffect g_BattleEffectSlots[];

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[8];
    s16 scale;
    s16 pad1E;
} Vahamut0Smoke;

void MagicUpdateSmoke(Vahamut0Smoke* smoke) {
    MagicSetBillboardAt(&smoke->pos, smoke->scale, 0);
    g_MagicSmokeSprite.frameIndex = smoke->frame;
    g_BattlePrim = MagicAddProjectedSprite(&g_MagicSmokeSprite, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        smoke->frame++;
        if (smoke->frame >= (u8)g_MagicSmokeAnim.frameCount) {
            smoke->state = -1;
        }
    }
}

// Smoke on the ground, on a circle that gets larger. The budget is in 1/256 puffs.
void MagicSpawnSmoke(void) {
    Vahamut0SmokeSpawnEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut0Smoke* smoke;
    s32 budget;
    s32 radius;
    s32 angle;
    s32 t;

    if (!g_BattlePaused) {
        t = (slot->frame << 12) / 30;
        budget = (-(t * 0x800) >> 12) + 0xA00;
        budget += (budget * slot->frame) & 0xFF;
        radius = (t * 10000) >> 12;
        while (budget >= 0x100) {
            budget -= 0x100;
            smoke = (Vahamut0Smoke*)MagicSubEffectAlloc((void (*)(void*))MagicUpdateSmoke);
            angle = rand() & 0xFFF;
            smoke->pos.vx = (radius * rsin(angle)) >> 12;
            smoke->pos.vy = 0;
            smoke->pos.vz = (radius * rcos(angle)) >> 12;
            smoke->scale = rand() % 1536 + 0x1000;
        }
        slot->frame++;
        if (slot->frame >= 30) {
            slot->state = -1;
        }
    }
}
