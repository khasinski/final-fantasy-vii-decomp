//! PSYQ=3.5
#include "ifleet.h"

typedef struct {
    VECTOR pos;
    long flag;
} IfleetFlightWork;

#define MOVE_BY(pos, x, y, z)                                                                                          \
    (pos).vx += x;                                                                                                     \
    (pos).vy += y;                                                                                                     \
    (pos).vz += z

extern IfleetEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicIfritPos;
extern IfleetFlightWork* g_MagicFlightWork;
extern ModelRenderDesc g_MagicFireball;
extern SVECTOR g_MagicFireballAngles;
extern VECTOR g_MagicFireballScale;
extern MATRIX g_MagicFireballMat;
extern MATRIX* g_MagicFireballView;

// Moves Ifrit: up, hover, back, and forward over the targets.
void MagicMoveIfrit(void) {
    IfleetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    frame = slot->frame;
    if (frame < 30) {
        g_MagicIfritPos.vy = -(frame * 2000) / 30;
    } else {
        frame -= 30;
        if (frame >= 100) {
            frame -= 100;
            if (frame < 15) {
                MOVE_BY(g_MagicIfritPos, 0, -10, -20);
            } else {
                frame -= 15;
                if (frame < 3) {
                    MOVE_BY(g_MagicIfritPos, 0, 1000, 2000);
                } else {
                    frame -= 3;
                    if (frame < 20) {
                        g_MagicIfritPos.vx = 0;
                        g_MagicIfritPos.vy = 500;
                        g_MagicIfritPos.vz = frame * 1500 - 5000;
                    } else {
                        slot->state = -1;
                        return;
                    }
                }
            }
        }
    }
    SetRotMatrix(&g_MagicPlace);
    SetTransMatrix(&g_MagicPlace);
    RotTrans(&g_MagicIfritPos, &g_MagicFlightWork->pos, &g_MagicFlightWork->flag);
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vx = g_MagicFlightWork->pos.vx;
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy = g_MagicFlightWork->pos.vy;
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vz = g_MagicFlightWork->pos.vz;
    slot->frame++;
}

// The fire around him while he draws back and dives. It flickers, and spins faster and faster.
void MagicDrawIfleetFireball(void) {
    IfleetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 fade = ((slot->frame & 1) == 0) << 11;
    s32 frame = slot->frame;

    if (frame < 15) {
        fade = (fade - 0x1000) * frame / 15 + 0x1000;
        if (!g_BattlePaused) {
            g_MagicFireballMat.t[0] += 0;
            g_MagicFireballMat.t[1] += -10;
            g_MagicFireballMat.t[2] += -20;
        }
    } else {
        frame -= 15;
        if (frame < 3) {
            fade = 0;
            if (!g_BattlePaused) {
                g_MagicFireballMat.t[0] += 0;
                g_MagicFireballMat.t[1] += 1000;
                g_MagicFireballMat.t[2] += 2000;
            }
        } else {
            slot->state = -1;
            return;
        }
    }
    RotMatrixYXZ(&g_MagicFireballAngles, &g_MagicFireballMat);
    ScaleMatrix(&g_MagicFireballMat, &g_MagicFireballScale);
    CompMatrix(&g_MagicView, &g_MagicFireballMat, g_MagicFireballView);
    SetRotMatrix(g_MagicFireballView);
    SetTransMatrix(g_MagicFireballView);
    SetFarColor(0, 0, 0);
    g_MagicFireball.color = fade;
    g_BattlePrim = BattleModelAddPrims(&g_MagicFireball, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        g_MagicFireballAngles.vz += slot->frame * 0x30 / 18 + 0x10;
        g_MagicFireballScale.vz = slot->frame * 0x700 / 15 + 0x100;
    }
}
