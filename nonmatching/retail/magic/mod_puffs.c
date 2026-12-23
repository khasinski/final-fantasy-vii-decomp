//! PSYQ=3.3 CC1=2.6.3
// mod 0xb4c and 0x126c: 3 and 6 instructions differ
#include "mod.h"

void MagicUpdatePuffs(void) {
    MagicSerpentEffect* effect = CURRENT_EFFECT;
    MagicSerpentEffect* puff;
    s16 angle;
    s16 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 2; i++) {
            angle = rand() % 0x1000;
            puff = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            puff->pos.vx = effect->pos.vx + ((rsin(angle) * 400) >> 12);
            puff->pos.vy = effect->pos.vy + effect->frame * 30 + rand() % 600 - 800;
            puff->pos.vz = effect->pos.vz + ((rcos(angle) * 400) >> 12);
            puff->type = effect->type;
        }
        effect->frame++;
        if (effect->frame == PUFF_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    SVECTOR* pos;
    MagicSerpentEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdate)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    pos = &g_BattleModels[target].rootTrans;
    effect->velocity.vx = pos->vx;
    effect->velocity.vy = pos->vy;
    effect->velocity.vz = pos->vz;
    effect->caster = caster;
    effect->target = target;
    effect->step = 300;
}
