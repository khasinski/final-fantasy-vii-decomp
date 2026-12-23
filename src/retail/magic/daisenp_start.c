//! PSYQ=3.3 CC1=2.6.3
#include "daisenp.h"

extern u_long g_MagicTexture[];
extern s32 g_MagicWandering;
extern s32 g_MagicTargets;
extern s32 g_MagicNextDust;
extern SVECTOR g_MagicWindPos;
extern SVECTOR g_MagicPathPos;
extern VECTOR g_MagicPathDirection;
extern VECTOR g_MagicPathSide;
extern VECTOR g_MagicPathStep;
extern MagicWindEffect* g_MagicPageTask;

void MagicSelectPage(void);

void MagicStartWind(void) {
    MagicWindEffect* slots;
    MagicWindEffect* effect;
    SVECTOR from;
    SVECTOR to;
    s32 step;
    s32 range;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    slots = g_BattleEffectSlots;
    effect = &slots[BattleEffectRegister(MagicUpdateWind)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = 0;
    if (g_MagicWandering) {
        effect->angle = rand() % 4096;
        effect->spin = rand() % 96 + 72;
        effect->size = 0xD80;
        effect->radius = 0x1B00;
        effect->rise = 0x2507;
        range = 4032;
        from.vx = (rand() % range - 2016) * 3;
        from.vz = (rand() % range - 2016) * 3;
        to.vx = effect->pos.vx - from.vx;
        to.vy = 0;
        to.vz = effect->pos.vz - from.vz;
        from.vx = effect->pos.vx + from.vx;
        from.vy = 0;
        from.vz = effect->pos.vz + from.vz;
        g_MagicPathPos = from;
        effect->pos = g_MagicPathPos;
        g_MagicPathDirection.vx = to.vx - from.vx;
        g_MagicPathDirection.vy = 0;
        g_MagicPathDirection.vz = to.vz - from.vz;
        step = SquareRoot0(VectorNormal(&g_MagicPathDirection, &g_MagicPathDirection)) / 60;
        g_MagicPathSide.vx = -g_MagicPathDirection.vz;
        g_MagicPathSide.vy = 0;
        g_MagicPathSide.vz = g_MagicPathDirection.vx;
        g_MagicPathStep.vx = (step * g_MagicPathDirection.vx) >> 12;
        g_MagicPathStep.vy = 0;
        g_MagicPathStep.vz = (step * g_MagicPathDirection.vz) >> 12;
        effect->first = step;
    } else {
        effect->size = 0x900;
        effect->radius = 0x1200;
        effect->rise = 0x1EA0;
    }
    g_MagicWindPos = effect->pos;
}

void MagicStart(s32 targets) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartWind);
    g_MagicTargets = targets;
    g_MagicNextDust = 0;
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x16A);
}
