//! PSYQ=3.3 CC1=2.6.3
#include "heist.h"

extern MagicHeistEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

// Four thieves, a quarter turn apart.
void MagicBeginAnimation(void) {
    MagicHeistEffect* first;
    MagicHeistEffect* effect;
    MagicHeistEffect* slots;
    s32 target;
    s32 count;
    s32 i;

    for (count = i = 0; i < 10; i++) {
        if ((1 << i) & g_MagicTargets) {
            if (++count == 1) {
                target = i;
            }
        }
    }
    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    BattleEffectRegister(MagicUpdateShape);
    slots = g_BattleEffectSlots;
    first = &slots[BattleEffectRegister(MagicDrawThief)];
    if (count == 1) {
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &first->pos);
        first->radius = g_BattleModels[target].collisionRadius + 0xE0;
        if (first->radius > 1900) {
            first->radius = 1900;
        }
    } else {
        BattleEntityGetCenter(g_MagicTargets, &first->pos);
        first->pos.vy = -0x380;
        first->radius = 0x540;
    }
    first->tilt = first->angle = first->spin = first->roll = 0;
    first->start = 0;
    first->size = 0x400;
    first->growth = 0x100;
    first->route = 0;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawThief)];
    effect->pos = first->pos;
    effect->tilt = effect->angle = effect->spin = effect->roll = 0;
    effect->start = 0x400;
    effect->radius = first->radius;
    effect->size = first->size;
    effect->growth = first->growth;
    effect->route = 0;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawThief)];
    effect->pos = first->pos;
    effect->tilt = effect->angle = effect->spin = effect->roll = 0;
    effect->start = 0x800;
    effect->radius = first->radius;
    effect->size = first->size;
    effect->growth = first->growth;
    effect->route = 0;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawThief)];
    effect->pos = first->pos;
    effect->tilt = effect->angle = effect->spin = effect->roll = 0;
    effect->start = 0xC00;
    effect->radius = first->radius;
    effect->size = first->size;
    effect->growth = first->growth;
    effect->route = 0;
    MagicSetShape(g_MagicFlyShape);
}

void MagicStart(s32 targets) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicTargets = targets;
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x53);
}
