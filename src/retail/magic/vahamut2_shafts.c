//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

extern ModelRenderDesc g_MagicShaftDesc;
extern Vahamut2ScaleWork* g_MagicShaftWork;

// A shaft of light beside the falling dragon. Its velocity is its rotation.
void MagicDrawShaft(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;

    if (frame < 10) {
        t = (frame << 12) / 10;
        g_MagicShaftDesc.color = 0x1000 - t;
    } else {
        frame -= 10;
        if (frame < 5) {
            g_MagicShaftDesc.color = 0;
        } else {
            frame -= 5;
            if (frame < 10) {
                t = (frame << 12) / 10;
                g_MagicShaftDesc.color = t;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    RotMatrixYXZ(&effect->velocity, &g_MagicShaftWork->matrix);
    g_MagicShaftWork->matrix.t[0] = effect->pos.vx;
    g_MagicShaftWork->matrix.t[1] = effect->pos.vy;
    g_MagicShaftWork->matrix.t[2] = effect->pos.vz;
    g_MagicShaftWork->scale.vx = effect->scale;
    g_MagicShaftWork->scale.vy = g_MagicShaftWork->scale.vz = 0x2000;
    ScaleMatrix(&g_MagicShaftWork->matrix, &g_MagicShaftWork->scale);
    CompMatrix(&g_MagicView, &g_MagicShaftWork->matrix, &g_MagicShaftWork->matrix);
    SetRotMatrix(&g_MagicShaftWork->matrix);
    SetTransMatrix(&g_MagicShaftWork->matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShaftDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame + effect->startFrame >= 70) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicSpawnShafts(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    Vahamut2Effect* child;
    s32 rate;

    if (!g_BattlePaused) {
        rate = ((effect->frame * 96) & 0xFF) + 96;
        while (rate >= 0x100) {
            child = NEW_PART(MagicDrawShaft);
            child->startFrame = effect->frame;
            child->pos.vx = rand() % 1000 + 5000;
            child->pos.vy = -20000;
            child->pos.vz = rand() % 20000 - 10000;
            child->velocity.vx = rand() % 64 + 64;
            if (rand() & 0x1000) {
                child->pos.vx = -child->pos.vx;
                child->velocity.vx = -child->velocity.vx;
            }
            child->velocity.vy = 0x400;
            child->velocity.vz = 0;
            child->scale = rand() % 0x3000 + 0x5000;
            rate -= 0x100;
        }
        if (++effect->frame >= 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
