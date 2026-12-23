//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[5];
    s16 caster;
} MagicGlowEffect;

extern MagicGlowEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];

void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void MagicDrawDome(void);
void MagicDrawRing(void);
void MagicDrawRay(void);

// Fewer and fewer rays come in, under a dome of light.
void MagicUpdateGlow(void) {
    MagicGlowEffect* effect = CURRENT_EFFECT;
    MagicGlowEffect* child;
    SVECTOR unused[3];
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 20) {
        g_AkaoCmd.opcode = 0x21;
        g_AkaoCmd.params[0] = BattleEntityGetStereoPan(g_MagicTargets);
        g_AkaoCmd.params[1] = 0x130;
        g_AkaoCmd.params[2] = 0x145;
        AkaoExec();
    }
    if (effect->frame == 30) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 0x40;
        BattleFixedPointRampUpdateInit(0x1000, 10);
    }
    if (effect->frame >= 20 && effect->frame < 80) {
        for (i = 0; i < (80 - effect->frame) / 10; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
            child->pos.vx = g_MagicCenter.vx;
            child->pos.vy = g_MagicCenter.vy;
            child->pos.vz = g_MagicCenter.vz;
            child->rotation.vx = 0;
            child->rotation.vy = rand() % 4096;
            child->rotation.vz = 0;
        }
    }
    if (effect->frame == 40) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDome)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
    }
    if (effect->frame == 80) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 100) {
        effect->startFrame = EFFECT_DONE;
        BattleFixedPointRampUpdateInit(0, 10);
    }
}
