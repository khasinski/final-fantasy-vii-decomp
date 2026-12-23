//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[4];
    s16 duration;
    s16 pad16;
    s16 scale;
    s16 pad1A;
    s16 target;
    s16 pad1E;
} Bushin2HitSpriteEffect;

extern Bushin2HitSpriteEffect g_BattleEffectSlots[];
extern void MagicDrawHitSprite(void);

void MagicSpawnHitSprites(void) {
    Bushin2HitSpriteEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Bushin2HitSpriteEffect* child;
    s16 radius;

    if (!g_BattlePaused) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitSprite)];
        BattleGetPartPosition(slot->target, g_BattleModels[slot->target].boneIndices[0], &child->pos);
        radius = g_BattleModels[slot->target].collisionRadius;
        child->pos.vx += (rand() % radius) * 2 - radius;
        child->pos.vy += (rand() % radius) * 2 - radius;
        child->pos.vz += (rand() % radius) * 2 - radius;
        child->scale = slot->scale;
        if (++slot->frame == slot->duration) {
            slot->state = -1;
        }
    }
}
