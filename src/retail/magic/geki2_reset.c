//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"


typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicQuakeEffect;

extern MagicQuakeEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern u_long g_MagicTexture[];
extern CVECTOR g_BattleStageFarColor;

void MagicUpdateQuake(void);

void MagicStart(s32 targets, s32 caster) {
    MagicQuakeEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateQuake)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    BattleEntityGetCenter(targets, &effect->velocity);
    g_AkaoCmd.opcode = 0x21;
    g_AkaoCmd.params[0] = 0x40;
    g_AkaoCmd.params[1] = 0x173;
    g_AkaoCmd.params[2] = 0x7C;
    AkaoExec();
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0x1000, 16);
}
