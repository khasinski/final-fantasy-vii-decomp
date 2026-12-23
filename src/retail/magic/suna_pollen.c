//! PSYQ=3.3 CC1=2.6.3
#include "suna.h"

MagicSpark* MagicNewSpark(void);

// The grains circle the axis of the cone while they move along it.
void MagicDrawPollen(MagicPollenEffect* effect) {
    SVECTOR rotation;
    SVECTOR pos;
    MATRIX matrix;
    s32 flag;
    s32 p;
    TILE_1* tile;
    s32 otz;
    s16 level;
    s16 i;

    rotation.vx = rotation.vz = 0;
    rotation.vy = effect->angle;
    RotMatrixYXZ(&rotation, &matrix);
    matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
    for (i = 0; i < SPARK_COUNT; i++) {
        if (g_MagicSparks[i].active != 0) {
            pos.vx = rcos(g_MagicSparks[i].angle) * g_MagicSparks[i].radius * g_MagicSparks[i].frame / 20 *
                (effect->speed + 0x100) >> 20;
            pos.vy = rsin(g_MagicSparks[i].angle) * g_MagicSparks[i].radius * g_MagicSparks[i].frame / 20 *
                (effect->speed + 0x100) >> 20;
            pos.vz = 0;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&pos, &pos, &flag);
            pos.vx += effect->pos.vx + effect->velocity.vx * g_MagicSparks[i].frame;
            pos.vy += effect->pos.vy + effect->velocity.vy * g_MagicSparks[i].frame;
            pos.vz += effect->pos.vz + effect->velocity.vz * g_MagicSparks[i].frame;
            SetRotMatrix(&g_BattleWorldView.m);
            SetTransMatrix(&g_BattleWorldView.m);
            tile = (TILE_1*)g_MagicPrimBuffer;
            SetTile1(tile);
            tile->code = 0x6A;
            otz = RotTransPers(&pos, (s32*)&tile->x0, &p, &flag);
            level = g_MagicSparks[i].frame >= 17 ? 25 - g_MagicSparks[i].frame : 8;
            setRGB0(tile, level * 16, level * 16, 0);
            AddPrim(&g_cDb->ot[otz >> 2], tile);
            g_MagicPrimBuffer = tile + 1;
        }
    }
}

// Eight new grains a frame; ends when the last one is gone.
void MagicUpdatePollen(void) {
    MagicPollenEffect* effect = CURRENT_EFFECT;
    MagicSpark* pollen;
    s16 count;
    s16 i;

    MagicDrawPollen(effect);
    if (g_BattlePaused) {
        return;
    }
    effect->speed += 8;
    if (effect->frame >= 1 && effect->frame < 40) {
        for (i = 0; i < 8; i++) {
            pollen = MagicNewSpark();
            if (pollen != NULL) {
                pollen->radius = rand() % 512;
                pollen->angle = rand() & 0xFFF;
            }
        }
    }
    i = 0;
    count = 0;
    for (; i < SPARK_COUNT; i++) {
        if (g_MagicSparks[i].active) {
            g_MagicSparks[i].angle -= 128;
            count++;
            if (++g_MagicSparks[i].frame == 25) {
                g_MagicSparks[i].active = 0;
            }
        }
    }
    if (++effect->frame >= 41 && count == 0) {
        effect->startFrame = EFFECT_DONE;
    }
}
