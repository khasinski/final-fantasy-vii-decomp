//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR turn; // of the attack: where the target is
    s16 pad14;
    s16 phase;
    s16 phaseStep; // of a star: its picture
    s16 radius;
    s16 target;
    s16 pad1E;
} MagicSickleEffect;

extern MagicSickleEffect g_BattleEffectSlots[];
extern u8 g_BattleHitActor;

void BattleSpawnFloatingIconAtPart(s32 actor, s32 icon, s32 scale);
void MagicDrawPuff(void);
void MagicDrawSickle(void);
void MagicDrawSequence(void);

// The sickle goes round the target from the caster and back.
void MagicUpdatePath(void) {
    MagicSickleEffect* effect = CURRENT_EFFECT;
    MagicSickleEffect* burst;
    SVECTOR unused[3];
    SVECTOR distance;
    SVECTOR unused2[4];
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        for (i = 0; i < 6; i++) {
            burst = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            burst->pos.vx = effect->pos.vx + rand() % 800 - 400;
            burst->pos.vy = effect->pos.vy + rand() % 800 - 400;
            burst->pos.vz = effect->pos.vz + rand() % 800 - 400;
            burst = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSickle)];
            burst->pos.vx = (effect->pos.vx + effect->turn.vx) / 2;
            burst->pos.vy = (effect->pos.vy + effect->turn.vy) / 2;
            burst->pos.vz = (effect->pos.vz + effect->turn.vz) / 2;
            burst->turn.vx = 0;
            burst->turn.vy = ratan2(effect->turn.vx - effect->pos.vx, effect->turn.vz - effect->pos.vz);
            burst->turn.vz = rand() % 1024;
            distance.vx = effect->turn.vx - effect->pos.vx;
            distance.vy = effect->turn.vy - effect->pos.vy;
            distance.vz = effect->turn.vz - effect->pos.vz;
            burst->radius =
                SquareRoot0(distance.vx * distance.vx + distance.vy * distance.vy + distance.vz * distance.vz) >> 1;
            burst->phase = 0;
            burst->phaseStep = i % 2 == 0 ? 1 : -1;
        }
    }
    if (effect->frame == 17) {
        BattleSpawnFloatingIconAtPart(g_BattleHitActor, 9, 0x1800);
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 14 && effect->frame < 17) {
        for (i = 0; i < 2; i++) {
            burst = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSequence)];
            BattleGetPartPosition(effect->target, g_BattleModels[g_BattleHitActor].boneIndices[0], &burst->pos);
            burst->pos.vx += rand() % 1000 - 500;
            burst->pos.vy += rand() % 1000 - 500;
            burst->pos.vz += rand() % 1000 - 500;
            burst->phaseStep = rand() % 5;
        }
    }
    if (++effect->frame == 40) {
        effect->startFrame = EFFECT_DONE;
    }
}
