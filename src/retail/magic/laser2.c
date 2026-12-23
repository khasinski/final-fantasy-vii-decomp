//! PSYQ=3.3 CC1=2.6.3
#include "laser2.h"

extern Laser2BeamEffect g_BattleEffectSlots[];
extern u8 g_BattleHitActor;

// Fires ten beams that spread to both sides and meet at the target, then shows the hits.
void MagicUpdateLaserMain(void) {
    SVECTOR offset;
    SVECTOR targetPos;
    MATRIX matrix;
    s32 flag;
    Laser2BeamEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    Laser2BeamEffect* child;
    s16 height;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMuzzle)];
        child->vel.vx = child->vel.vz = 0;
        child->vel.vy = ratan2(effect->vel.vx - effect->pos.vx, effect->vel.vz - effect->pos.vz);
        offset.vx = offset.vy = 0;
        offset.vz = 400;
        RotMatrixYXZ(&child->vel, &matrix);
        matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        RotTransSV(&offset, &offset, &flag);
        child->pos.vx = effect->pos.vx + offset.vx;
        child->pos.vy = effect->pos.vy + offset.vy;
        child->pos.vz = effect->pos.vz + offset.vz;
        child->vel.vy -= 0x400;
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[10], &targetPos);
        height = targetPos.vy - 200;
        for (i = 0; i < 10; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLaserBeam)];
            child->pos.vx = effect->pos.vx + offset.vx;
            child->pos.vy = effect->pos.vy + offset.vy;
            child->pos.vz = effect->pos.vz + offset.vz;
            child->vel.vx = (effect->vel.vx - child->pos.vx) / 10;
            child->vel.vy = ((s16)(height / 10) * i - child->pos.vy) / 10;
            child->vel.vz = (effect->vel.vz - child->pos.vz) / 10;
            if (!(i & 1)) {
                child->angle = rand() % 512 - 0x100;
                child->angleSpeed = g_MagicLaserDir * 0x180;
            } else {
                child->angle = rand() % 512 + 0x700;
                child->angleSpeed = -(g_MagicLaserDir * 0x180);
            }
            child->radius = 0;
            child->maxRadius = (rsin(i * 204) * 900 >> 12) + 300;
        }
    }
    if (effect->frame == 10) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 11 && effect->frame < 15) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
        BattleGetPartPosition(effect->target, g_BattleModels[g_BattleHitActor].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 1000 - 500;
        child->pos.vy += rand() % 1000 - 500;
        child->pos.vz += rand() % 1000 - 500;
    }
    if (++effect->frame == 30) {
        effect->state = EFFECT_DONE;
    }
}
