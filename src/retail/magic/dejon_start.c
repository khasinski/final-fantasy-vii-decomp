//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 target;
    s16 pad18[4];
} MagicHeartEffect;

extern MagicHeartEffect g_BattleEffectSlots[];
extern s32 g_MagicTargetMask;
extern s16 g_BattleHitTargetMask;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];
extern u16 g_MagicPalettes[15][16];

void MagicDrawGround(void);
void MagicDrawSparkle(void);
void MagicDrawPillar(void);
void MagicUpdateDying(void);

void MagicUpdateAttack(void) {
    MagicHeartEffect* effect = CURRENT_EFFECT;
    MagicHeartEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGround)];
        child->pos = g_MagicCenter;
    }
    if (effect->frame >= 0 && effect->frame < 30) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
            child->pos.vx = g_MagicCenter.vx + rand() % 10000 - 5000;
            child->pos.vy = -rand() % 5000;
            child->pos.vz = g_MagicCenter.vz + rand() % 10000 - 5000;
            child->velocity.vx = (g_MagicCenter.vx - child->pos.vx) / 27;
            child->velocity.vy = -child->pos.vy / 27;
            child->velocity.vz = (g_MagicCenter.vz - child->pos.vz) / 27;
            child->scale = rand() % 0xD00 + 0x500;
        }
    }
    if (effect->frame == 2) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
        child->pos = g_MagicCenter;
        child->pos.vy = 0;
    }
    if (effect->frame == 20) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargetMask >> i) & 1) {
                if ((g_BattleHitTargetMask >> i) & 1) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDying)];
                    child->pos = g_BattleModels[i].rootTrans;
                    child->scale = g_BattleModels[i].scale;
                    child->target = i;
                    child->velocity.vx = (g_MagicCenter.vx - child->pos.vx) / 30;
                    child->velocity.vy = (g_MagicCenter.vy - child->pos.vy) / 30;
                    child->velocity.vz = (g_MagicCenter.vz - child->pos.vz) / 30;
                }
            }
        }
    }
    if (effect->frame == 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

