//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"
#include "effect_data.h"

// The texture is the picture of the ground that MagicCopyGround took.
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
            MagicTileFT4* quad = &g_MagicWaveGrid->quads[i][j];

            quad->corners[0] = &g_MagicWaveGrid->verts[i][j];
            quad->corners[1] = &g_MagicWaveGrid->verts[i][(j + 1) % KUJATA_WAVE_SECTORS];
            quad->corners[2] = &g_MagicWaveGrid->verts[i + 1][j];
            quad->corners[3] = &g_MagicWaveGrid->verts[i + 1][(j + 1) % KUJATA_WAVE_SECTORS];
            angle = j << 8;
            nextAngle = (j + 1) << 8;
            for (k = 0; k < 2; k++) {
                quad->prims[k].tag = PRIM_LENGTH(9);
                quad->prims[k].u0 = ((radius * rsin(angle)) >> 12) + 128;
                quad->prims[k].v0 = ((radius * rcos(angle)) >> 12) + 128;
                quad->prims[k].u1 = ((radius * rsin(nextAngle)) >> 12) + 128;
                quad->prims[k].v1 = ((radius * rcos(nextAngle)) >> 12) + 128;
                quad->prims[k].u2 = ((outerRadius * rsin(angle)) >> 12) + 128;
                quad->prims[k].v2 = ((outerRadius * rcos(angle)) >> 12) + 128;
                quad->prims[k].u3 = ((outerRadius * rsin(nextAngle)) >> 12) + 128;
                quad->prims[k].v3 = ((outerRadius * rcos(nextAngle)) >> 12) + 128;
                quad->prims[k].tpage = TPAGE(2, 1, 768, 0);
            }
        }
    }
    for (i = 0; i < KUJATA_WAVE_RINGS + 1; i++) {
        if (i < KUJATA_WAVE_RINGS) {
            radius = i * KUJATA_WAVE_RING_WIDTH;
        } else {
            radius = 12192; // a ring is 4 texels wide, and the last texel is 127 instead of 128
        }
        for (j = 0; j < KUJATA_WAVE_SECTORS; j++) {
            angle = j << 8;
            g_MagicWaveGrid->verts[i][j].vx = (radius * rsin(angle)) >> 12;
            g_MagicWaveGrid->verts[i][j].vy = 0;
            g_MagicWaveGrid->verts[i][j].vz = ((-radius * rcos(angle)) >> 12) + KUJATA_SUMMON_Z;
        }
    }
}

// The heights move one ring outwards.
void MagicShiftWaveGrid(s32 height) {
    s32 i;
    s32 j;

    for (i = KUJATA_WAVE_RINGS; i > 0; i--) {
        for (j = 0; j < KUJATA_WAVE_SECTORS; j++) {
            g_MagicWaveGrid->verts[i][j].vy = g_MagicWaveGrid->verts[i - 1][j].vy;
        }
    }
    for (i = KUJATA_WAVE_SECTORS - 1; i >= 0; i--) {
        g_MagicWaveGrid->verts[0][i].vy = height;
    }
}

#define WAVE_DELAY 13
#define WAVE_FRAMES 30
#define FLOAT_FRAMES (WAVE_DELAY + WAVE_FRAMES + KUJATA_WAVE_RINGS)

// Five waves, each lower than the one before, run outwards through the ground and leave it ring by ring.
void MagicUpdateWave(void) {
    KujataEffect* slot = CURRENT_EFFECT;
    s32 frame = slot->frame;
    s32 i;
    s32 j;
    s32 t;
    s32 amplitude;
    CVECTOR color;

    if (frame < WAVE_DELAY) {
        if (frame == 0) {
            MagicCopyGround();
            MagicInitWaveGrid();
        }
    } else {
        if (!g_BattlePaused) {
            frame -= WAVE_DELAY;
            if (frame < WAVE_FRAMES) {
                for (i = 0; i < 1; i++) {
                    t = ((frame + i) << 12) / WAVE_FRAMES;
                    amplitude = 1000 + ((t * -1000) >> 12);
                    MagicShiftWaveGrid((-((rsin(t * 5) + 0x1000) / 2) * amplitude) >> 12);
                }
            } else {
                frame -= WAVE_FRAMES;
                if (frame < KUJATA_WAVE_RINGS) {
                    for (i = 0; i < 1; i++) {
                        MagicShiftWaveGrid(0);
                    }
                } else {
                    slot->state = EFFECT_DONE;
                    return;
                }
            }
        }
        SetFarColor(g_BattleStageTint.color.r, g_BattleStageTint.color.g, g_BattleStageTint.color.b);
        DpqColor(&g_MagicWaveColor, g_BattleStageTint.level, &color);
        PRIM_WORD(color) = (PRIM_WORD(color) & 0xFFFFFF) | PRIM_POLY_FT4 << 24;
        SetRotMatrix(&g_MagicView);
        SetTransMatrix(&g_MagicView);
        for (i = 0; i < KUJATA_WAVE_RINGS; i++) {
            for (j = 0; j < KUJATA_WAVE_SECTORS; j++) {
                MagicTileFT4* quad = &g_MagicWaveGrid->quads[i][j];
                POLY_FT4* prim = &quad->prims[g_MagicWaveQuadPage];

                g_MagicWaveWork->otz =
                    RotAverage4(quad->corners[0], quad->corners[1], quad->corners[2], quad->corners[3],
                                (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3,
                                &g_MagicWaveWork->p, &g_MagicWaveWork->flag);
                if (!(g_MagicWaveWork->flag & GTE_CLIP_FLAGS)) {
                    PRIM_WORD(quad->prims[g_MagicWaveQuadPage].r0) = PRIM_WORD(color);
                    AddPrim(&g_CurrentDb->ot[g_MagicWaveWork->otz >> 2], &quad->prims[g_MagicWaveQuadPage]);
                }
            }
        }
        g_MagicWaveQuadPage ^= 1;
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

// Lifts a unit with the ground below it. A bug of the original: the height of the ground replaces that of the unit, so
// one in the air comes down to it until the end. state holds the unit, pos.vy its height and pos.vx its flags.
void MagicFloatOnWave(void) {
    KujataEffect* slot = CURRENT_EFFECT;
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
        g_MagicFloatWork->center.vz = KUJATA_SUMMON_Z;
        ApplyMatrixSV(&g_MagicPlace, &g_MagicFloatWork->center, &g_MagicFloatWork->center);
        g_MagicFloatWork->offset.vx = model->rootTrans.vx - (g_MagicFloatWork->center.vx + g_MagicPlace.t[0]);
        g_MagicFloatWork->offset.vy = 0;
        g_MagicFloatWork->offset.vz = model->rootTrans.vz - (g_MagicFloatWork->center.vz + g_MagicPlace.t[2]);
        distance = SquareRoot0(VectorNormal(&g_MagicFloatWork->offset, &g_MagicFloatWork->offset));
        ring = distance / KUJATA_WAVE_RING_WIDTH;
        t = ((distance % KUJATA_WAVE_RING_WIDTH) << 12) / KUJATA_WAVE_RING_WIDTH;
        model->rootTrans.vy =
            (g_MagicWaveGrid->verts[ring][0].vy * (0x1000 - t) + g_MagicWaveGrid->verts[ring + 1][0].vy * t) >> 12;
        if (model->rootTrans.vy != slot->pos.vy) {
            model->specialFlags |= BATTLE_MODEL_NO_SHADOW;
        }
        slot->frame++;
        if (slot->frame >= FLOAT_FRAMES) {
            model->rootTrans.vy = slot->pos.vy;
            model->specialFlags =
                (model->specialFlags & ~BATTLE_MODEL_NO_SHADOW) | (slot->pos.vx & BATTLE_MODEL_NO_SHADOW);
            slot->state = EFFECT_DONE;
        }
    }
}

void MagicStartFloatOnWave(s16 actor) {
    g_BattleEffectSlots[BattleEffectRegister(MagicFloatOnWave)].state = actor;
}
