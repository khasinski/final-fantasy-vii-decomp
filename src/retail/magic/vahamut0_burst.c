//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR rot;
    s16 pad1C[2];
} Vahamut0Beam;

// A streak that flies into the middle of the burst and gets shorter.
void MagicUpdateBeam(void) {
    Vahamut0Beam* effect = (Vahamut0Beam*)CURRENT_EFFECT;
    s32 t = (effect->frame << 12) / 10;
    s32 way = 0x12FF - MagicEaseCamera(t, 0);

    RotMatrixYXZ(&effect->rot, &g_MagicBeamWork->mat);
    g_MagicBeamWork->mat.t[0] = effect->pos.vx + ((effect->vel.vx * way) >> 12);
    g_MagicBeamWork->mat.t[1] = effect->pos.vy + ((effect->vel.vy * way) >> 12);
    g_MagicBeamWork->mat.t[2] = effect->pos.vz + ((effect->vel.vz * way) >> 12);
    g_MagicBeamWork->scale.vx = g_MagicBeamWork->scale.vz = 0x400;
    g_MagicBeamWork->scale.vy = ((0x1000 - t) * 0x5000) >> 12;
    ScaleMatrix(&g_MagicBeamWork->mat, &g_MagicBeamWork->scale);
    CompMatrix(&g_MagicView, &g_MagicBeamWork->mat, &g_MagicBeamWork->mat);
    SetRotMatrix(&g_MagicBeamWork->mat);
    SetTransMatrix(&g_MagicBeamWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicBeamModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Starts eight streaks per frame, all across the line of sight. The rate is in 1/256 streaks.
void MagicSpawnBeams(void) {
    Vahamut0Beam* effect = (Vahamut0Beam*)CURRENT_EFFECT;
    Vahamut0Beam* child;
    s32 rate;
    s32 angle;
    s32 speed;

    if (!g_BattlePaused) {
        rate = 8 * ONE_PIECE;
        ADD_FRACTION(rate, effect->frame);
        while (rate >= ONE_PIECE) {
            rate -= ONE_PIECE;
            child = (Vahamut0Beam*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBeam)];
            child->rot.vx = 0;
            child->rot.vy = 0;
            angle = rand() & 0xFFF;
            child->rot.vz = angle;
            speed = rand() % 600 + 1400;
            child->vel.vx = (speed * rsin(angle)) >> 12;
            child->vel.vy = (-speed * rcos(angle)) >> 12;
            child->vel.vz = 0;
            child->pos.vx = 0;
            child->pos.vy = -10000;
            child->pos.vz = -10000;
        }
        effect->frame++;
        if (effect->frame >= 35) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The flash in the middle of the streaks: grows and fades.
void MagicDrawFlareCore(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 scale;

    if (frame < 10) {
        g_MagicFlareModel.color = 0;
    } else {
        frame -= 10;
        if (frame < 35) {
            g_MagicFlareModel.color = (frame << 12) / 35;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    scale = (MagicEaseCamera((effect->frame << 12) / 45, 0) * 5) >> 3;
    MagicSetSpriteMatrix(&g_MagicFlarePos, (s16)scale, 0);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicFlareModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
