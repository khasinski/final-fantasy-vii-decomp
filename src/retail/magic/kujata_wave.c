//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

extern KujataEffect g_BattleEffectSlots[];

// The texture is the picture of the ground that MagicDrawGroundWave took.
void MagicInitWaveGrid(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 radius;
    s32 outerRadius;
    s32 angle;
    s32 nextAngle;

    for (i = 0; i < KUJATA_WAVE_RINGS; i++) {
        radius = i * 4;
        outerRadius = radius + 4;
        if (outerRadius >= 128) {
            outerRadius = 127;
        }
        for (j = 0; j < KUJATA_WAVE_SECTORS; j++) {
            KujataWaveQuad* quad = &g_MagicWaveGrid->quads[i][j];

            quad->corners[0] = &g_MagicWaveGrid->verts[i][j];
            quad->corners[1] = &g_MagicWaveGrid->verts[i][(j + 1) % KUJATA_WAVE_SECTORS];
            quad->corners[2] = &g_MagicWaveGrid->verts[i + 1][j];
            quad->corners[3] = &g_MagicWaveGrid->verts[i + 1][(j + 1) % KUJATA_WAVE_SECTORS];
            angle = j << 8;
            nextAngle = (j + 1) << 8;
            for (k = 0; k < 2; k++) {
                *(u32*)&quad->prims[k].tag = 0x09000000;
                quad->prims[k].u0 = ((radius * rsin(angle)) >> 12) + 128;
                quad->prims[k].v0 = ((radius * rcos(angle)) >> 12) + 128;
                quad->prims[k].u1 = ((radius * rsin(nextAngle)) >> 12) + 128;
                quad->prims[k].v1 = ((radius * rcos(nextAngle)) >> 12) + 128;
                quad->prims[k].u2 = ((outerRadius * rsin(angle)) >> 12) + 128;
                quad->prims[k].v2 = ((outerRadius * rcos(angle)) >> 12) + 128;
                quad->prims[k].u3 = ((outerRadius * rsin(nextAngle)) >> 12) + 128;
                quad->prims[k].v3 = ((outerRadius * rcos(nextAngle)) >> 12) + 128;
                quad->prims[k].tpage = 0x12C;
            }
        }
    }
    for (i = 0; i < KUJATA_WAVE_RINGS + 1; i++) {
        if (i < KUJATA_WAVE_RINGS) {
            radius = i * KUJATA_WAVE_RING_WIDTH;
        } else {
            radius = 12192; // the edge lies a little further in
        }
        for (j = 0; j < KUJATA_WAVE_SECTORS; j++) {
            angle = j << 8;
            g_MagicWaveGrid->verts[i][j].vx = (radius * rsin(angle)) >> 12;
            g_MagicWaveGrid->verts[i][j].vy = 0;
            g_MagicWaveGrid->verts[i][j].vz = ((-radius * rcos(angle)) >> 12) - 5000;
        }
    }
}

// The heights move one ring outwards.
void MagicShiftWaveGrid(s32 height) {
    s32 row;
    s32 col;

    for (row = KUJATA_WAVE_RINGS; row > 0; row--) {
        for (col = 0; col < KUJATA_WAVE_SECTORS; col++) {
            g_MagicWaveGrid->verts[row][col].vy = g_MagicWaveGrid->verts[row - 1][col].vy;
        }
    }
    for (row = KUJATA_WAVE_SECTORS - 1; row >= 0; row--) {
        g_MagicWaveGrid->verts[0][row].vy = height;
    }
}

// A wave runs through the ground for 30 frames and leaves it in 32 more.
void MagicKujataWave(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 i;
    s32 j;
    s32 t;
    s32 amplitude;
    CVECTOR color;

    if (frame < 13) {
        if (frame == 0) {
            MagicDrawGroundWave();
            MagicInitWaveGrid();
        }
    } else {
        if (!g_BattlePaused) {
            frame -= 13;
            if (frame < 30) {
                for (i = 0; i < 1; i++) {
                    t = ((frame + i) << 12) / 30;
                    amplitude = 1000 + ((t * -1000) >> 12);
                    MagicShiftWaveGrid((-((rsin(t * 5) + 0x1000) / 2) * amplitude) >> 12);
                }
            } else {
                frame -= 30;
                if (frame < 32) {
                    for (i = 0; i < 1; i++) {
                        MagicShiftWaveGrid(0);
                    }
                } else {
                    slot->state = -1;
                    return;
                }
            }
        }
        SetFarColor(g_BattleStageFarColor.r, g_BattleStageFarColor.g, g_BattleStageFarColor.b);
        DpqColor(&g_MagicWaveColor, g_BattleStageFade, &color);
        *(u32*)&color = (*(u32*)&color & 0xFFFFFF) | 0x2C000000;
        SetRotMatrix(&g_MagicView);
        SetTransMatrix(&g_MagicView);
        for (i = 0; i < KUJATA_WAVE_RINGS; i++) {
            for (j = 0; j < KUJATA_WAVE_SECTORS; j++) {
                KujataWaveQuad* quad = &g_MagicWaveGrid->quads[i][j];
                POLY_FT4* prim = &quad->prims[g_MagicWaveQuadPage];

                g_MagicWaveWork->otz =
                    RotAverage4(quad->corners[0], quad->corners[1], quad->corners[2], quad->corners[3],
                                (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3,
                                &g_MagicWaveWork->p, &g_MagicWaveWork->flag);
                if (!(g_MagicWaveWork->flag & 0x60000)) {
                    *(u32*)&quad->prims[g_MagicWaveQuadPage].r0 = *(u32*)&color;
                    AddPrim(&g_cDb->ot[g_MagicWaveWork->otz >> 2], &quad->prims[g_MagicWaveQuadPage]);
                }
            }
        }
        g_MagicWaveQuadPage ^= 1;
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

// Lifts a unit with the ground below it. state holds the unit, pos.vy its height and pos.vx its flags.
void MagicFloatOnWave(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleModel* model = &g_BattleModels[slot->state];
    s32 distance;
    s32 ring;
    s32 t;

    if (!g_BattlePaused) {
        if (slot->frame == 0) {
            slot->pos.vy = model->rootTrans.vy;
            slot->pos.vx = model->specialFlags;
        }
        g_MagicFloatWork->center.vx = g_MagicFloatWork->center.vy = 0;
        g_MagicFloatWork->center.vz = -5000;
        ApplyMatrixSV(&g_MagicStartMat, &g_MagicFloatWork->center, &g_MagicFloatWork->center);
        g_MagicFloatWork->offset.vx = model->rootTrans.vx - (g_MagicFloatWork->center.vx + g_MagicStartMat.t[0]);
        g_MagicFloatWork->offset.vy = 0;
        g_MagicFloatWork->offset.vz = model->rootTrans.vz - (g_MagicFloatWork->center.vz + g_MagicStartMat.t[2]);
        distance = SquareRoot0(VectorNormal(&g_MagicFloatWork->offset, &g_MagicFloatWork->offset));
        ring = distance / KUJATA_WAVE_RING_WIDTH;
        t = ((distance % KUJATA_WAVE_RING_WIDTH) << 12) / KUJATA_WAVE_RING_WIDTH;
        model->rootTrans.vy =
            (g_MagicWaveGrid->verts[ring][0].vy * (0x1000 - t) + g_MagicWaveGrid->verts[ring + 1][0].vy * t) >> 12;
        if (model->rootTrans.vy != slot->pos.vy) {
            model->specialFlags |= BATTLE_MODEL_NO_SHADOW;
        }
        slot->frame++;
        if (slot->frame >= 75) {
            model->rootTrans.vy = slot->pos.vy;
            model->specialFlags =
                (model->specialFlags & ~BATTLE_MODEL_NO_SHADOW) | (slot->pos.vx & BATTLE_MODEL_NO_SHADOW);
            slot->state = -1;
        }
    }
}

void MagicStartFloatOnWave(s16 actor) {
    g_BattleEffectSlots[BattleEffectRegister(MagicFloatOnWave)].state = actor;
}
