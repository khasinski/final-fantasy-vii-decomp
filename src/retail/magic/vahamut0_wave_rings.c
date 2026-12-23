//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

// One of the rings around the column: spreads and fades.
void MagicUpdateWaveRing(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame;

    if (g_MagicWaveRingModel.model == NULL) {
        g_MagicWaveRingModel.model = (s32*)FILE_PART(g_MagicFile, 2);
    }

    frame = effect->frame;
    if (frame < 10) {
        g_MagicWaveRingModel.color = 0;
    } else {
        frame -= 10;
        if (frame < 5) {
            g_MagicWaveRingModel.color = (frame << 12) / 5;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    RotMatrixYXZ(&effect->rot, &g_MagicWaveRingWork->mat);
    g_MagicWaveRingWork->mat.t[0] = effect->pos.vx;
    g_MagicWaveRingWork->mat.t[1] = effect->pos.vy;
    g_MagicWaveRingWork->mat.t[2] = effect->pos.vz;
    g_MagicWaveRingWork->scale.vx = g_MagicWaveRingWork->scale.vz =
        (effect->scale * MagicEaseCamera((effect->frame << 12) / 15, -0x280)) >> 12;
    g_MagicWaveRingWork->scale.vy = 0x1000;
    ScaleMatrix(&g_MagicWaveRingWork->mat, &g_MagicWaveRingWork->scale);
    CompMatrix(&g_MagicView, &g_MagicWaveRingWork->mat, &g_MagicWaveRingWork->mat);
    SetRotMatrix(&g_MagicWaveRingWork->mat);
    SetTransMatrix(&g_MagicWaveRingWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicWaveRingModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Five rings at once, each higher and smaller than the last.
void MagicSpawnWaveRings(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    Vahamut0Effect* child;
    s32 size;
    s32 i;

    if (!g_BattlePaused) {
        size = 0x6000;
        for (i = 0; i < 5; i++) {
            child = NEW_PART(MagicUpdateWaveRing);
            child->pos.vx = child->pos.vz = 0;
            child->pos.vy = i * -2000 - 5000;
            child->rot.vx = child->rot.vz = 0;
            child->rot.vy = rand() & 0xFFF;
            child->scale = size + 0x1000;
            size >>= 1;
        }
        effect->startFrame = EFFECT_DONE;
    }
}
