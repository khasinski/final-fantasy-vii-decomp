//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

#define WAVE_RINGS 32
#define WAVE_SIDES 16

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0WaveEffect;

typedef struct {
    SVECTOR* corners[4];
    POLY_GT4 prims[2]; // one for each frame buffer
} Vahamut0WaveCell;

// The shock wave is a disc of rings. All vertices of a ring have the same height.
typedef struct {
    SVECTOR verts[WAVE_RINGS + 1][WAVE_SIDES];
    Vahamut0WaveCell cells[WAVE_RINGS][WAVE_SIDES];
    s32 heights[WAVE_RINGS + 1];
    s32 vels[WAVE_RINGS + 1];
    CVECTOR colors[WAVE_RINGS + 1];
} Vahamut0WaveGrid;

typedef struct {
    MATRIX mat;
    VECTOR scale;
    s32 depth;
    s32 depthCue;
    s32 flag;
} Vahamut0WaveWork;

extern Vahamut0WaveEffect g_BattleEffectSlots[];
extern Vahamut0WaveGrid* g_MagicVahamut0WaveGrid;
extern CVECTOR g_MagicVahamut0WaveBaseColor;
extern s32 g_MagicVahamut0WaveBuffer;
extern Vahamut0WaveWork* g_MagicVahamut0WaveWork;

// Lays the disc out flat, after the slots of the sub effects.
void MagicVahamut0WaveBuild(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 mirrored;
    s32 angle;
    s32 radius;
    s32 vEnd;
    u16 u0;
    u16 u1;
    Vahamut0WaveCell* cell;

    g_MagicVahamut0WaveGrid = (Vahamut0WaveGrid*)&g_MagicSubSlots[MAX_SUB_EFFECTS];
    for (i = 0; i < WAVE_RINGS; i++) {
        radius = i * 4;
        vEnd = radius + 4;
        if (vEnd >= 128) {
            vEnd = 127;
        }
        for (j = 0; j < WAVE_SIDES; j++) {
            cell = &g_MagicVahamut0WaveGrid->cells[i][j];
            cell->corners[0] = &g_MagicVahamut0WaveGrid->verts[i][j];
            cell->corners[1] = &g_MagicVahamut0WaveGrid->verts[i][(j + 1) % WAVE_SIDES];
            cell->corners[2] = &g_MagicVahamut0WaveGrid->verts[i + 1][j];
            cell->corners[3] = &g_MagicVahamut0WaveGrid->verts[i + 1][(j + 1) % WAVE_SIDES];
            if (j < 8) {
                u0 = j;
                u1 = j + 1;
            } else {
                mirrored = WAVE_SIDES - j;
                u0 = mirrored;
                u1 = mirrored - 1;
            }
            u0 = u0 * 255 / 8;
            u1 = u1 * 255 / 8;
            for (k = 0; k < 2; k++) {
                *(u32*)&cell->prims[k].tag = 0x0C000000;
                *(u32*)&cell->prims[k].r0 = 0x3C808080;
                *(u32*)&cell->prims[k].r1 = 0x3C808080;
                *(u32*)&cell->prims[k].r2 = 0x3C808080;
                *(u32*)&cell->prims[k].r3 = 0x3C808080;
                cell->prims[k].u0 = u0;
                cell->prims[k].v0 = i * 8;
                cell->prims[k].u1 = u1;
                cell->prims[k].v1 = i * 8;
                cell->prims[k].u2 = u0;
                cell->prims[k].v2 = vEnd * 2;
                cell->prims[k].u3 = u1;
                cell->prims[k].v3 = vEnd * 2;
                cell->prims[k].tpage = 0xAE;
                cell->prims[k].clut = 0x3FB0;
            }
        }
    }

    for (i = 0; i < WAVE_RINGS + 1; i++) {
        if (i < WAVE_RINGS) {
            radius = i << 8;
        } else {
            radius = 0x1FC0;
        }
        for (j = 0; j < WAVE_SIDES; j++) {
            angle = j << 8;
            g_MagicVahamut0WaveGrid->verts[i][j].vx = (radius * rsin(angle)) >> 12;
            g_MagicVahamut0WaveGrid->verts[i][j].vy = 0;
            g_MagicVahamut0WaveGrid->verts[i][j].vz = (-radius * rcos(angle)) >> 12;
        }
        g_MagicVahamut0WaveGrid->heights[i] = 0;
        g_MagicVahamut0WaveGrid->vels[i] = 0;
    }
}

void MagicVahamut0WaveStep(void) {
    s32 i;
    s32 j;

    for (i = 0; i < WAVE_RINGS + 1; i++) {
        s32 p;

        g_MagicVahamut0WaveGrid->heights[i] += g_MagicVahamut0WaveGrid->vels[i];
        if (g_MagicVahamut0WaveGrid->heights[i] > 0) {
            g_MagicVahamut0WaveGrid->heights[i] = 0;
        }

        for (j = 0; j < WAVE_SIDES; j++) {
            g_MagicVahamut0WaveGrid->verts[i][j].vy = g_MagicVahamut0WaveGrid->heights[i] >> 10;
        }

        g_MagicVahamut0WaveGrid->vels[i] += 1500;
        g_MagicVahamut0WaveGrid->vels[i] +=
            (MagicEaseZero(rsin(i * 32 + 1024), -960) * 5000) >> 12;

        if (-g_MagicVahamut0WaveGrid->verts[i][0].vy < 500) {
            p = 0x1000 + ((g_MagicVahamut0WaveGrid->verts[i][0].vy << 12) / 500);
        } else {
            p = 0;
        }
        DpqColor(&g_MagicVahamut0WaveBaseColor, p, &g_MagicVahamut0WaveGrid->colors[i]);
    }
}

void MagicVahamut0WaveImpulse(s32 impulse) {
    s32 i;

    for (i = 0; i < WAVE_RINGS + 1; i++) {
        g_MagicVahamut0WaveGrid->vels[i] -= (rsin(i * 32 + 1024) * impulse) >> 12;
    }
}

void MagicVahamut0WaveDraw(void) {
    Vahamut0WaveEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut0WaveCell* cell;
    POLY_GT4* prim;
    s32 i;
    s32 j;

    if (!g_BattlePaused) {
        if (slot->frame == 0) {
            MagicVahamut0WaveBuild();
        }
        if (slot->frame == 0) {
            MagicVahamut0WaveImpulse(160000);
        }
        MagicVahamut0WaveStep();
    }

    g_MagicVahamut0WaveWork->mat = g_MagicView;
    g_MagicVahamut0WaveWork->scale.vx = g_MagicVahamut0WaveWork->scale.vy = g_MagicVahamut0WaveWork->scale.vz =
        ((((slot->frame << 12) / 89) * 0x2000) >> 12) + 0x1000;
    ScaleMatrix(&g_MagicVahamut0WaveWork->mat, &g_MagicVahamut0WaveWork->scale);
    SetRotMatrix(&g_MagicVahamut0WaveWork->mat);
    SetTransMatrix(&g_MagicView);
    for (i = 0; i < WAVE_RINGS; i++) {
        for (j = 0; j < WAVE_SIDES; j++) {
            cell = &g_MagicVahamut0WaveGrid->cells[i][j];
            prim = &cell->prims[g_MagicVahamut0WaveBuffer];
            g_MagicVahamut0WaveWork->depth =
                RotAverage4(cell->corners[0], cell->corners[1], cell->corners[2], cell->corners[3], (long*)&prim->x0,
                            (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3, &g_MagicVahamut0WaveWork->depthCue,
                            &g_MagicVahamut0WaveWork->flag);
            if (!(g_MagicVahamut0WaveWork->flag & 0x60000)) {
                *(u32*)&cell->prims[g_MagicVahamut0WaveBuffer].r0 = *(u32*)&cell->prims[g_MagicVahamut0WaveBuffer].r1 =
                    *(u32*)&g_MagicVahamut0WaveGrid->colors[i];
                *(u32*)&cell->prims[g_MagicVahamut0WaveBuffer].r2 = *(u32*)&cell->prims[g_MagicVahamut0WaveBuffer].r3 =
                    *(u32*)&g_MagicVahamut0WaveGrid->colors[i + 1];
                AddPrim(&g_cDb->ot[g_MagicVahamut0WaveWork->depth >> 2], &cell->prims[g_MagicVahamut0WaveBuffer]);
            }
        }
    }
    g_MagicVahamut0WaveBuffer ^= 1;
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 89) {
            slot->state = -1;
        }
    }
}
