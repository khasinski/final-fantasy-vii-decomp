//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include <common.h>
#include <libgte.h>
#include <inline_c.h>

typedef struct {
    /* 0x00 */ VECTOR pos;
    /* 0x10 */ s32 hp;
    /* 0x14 */ u8 pad14[8];
    /* 0x1C */ SVECTOR rot;
    /* 0x24 */ u8 pad24[0x10];
    /* 0x34 */ u32 flags;
    /* 0x38 */ u32 radarFlags;
    /* 0x3C */ u8 pad3C[0x18];
    /* 0x54 */ void* model;
    /* 0x58 */ u8 pad58[0x1C];
} SubmarEnemy;

extern SubmarEnemy g_SubmarEnemies[12];
extern s16 g_SubmarBufIdx;
extern u8 g_SubmarModelPrims[2][67200];
extern SVECTOR g_SubmarDrawPos;
extern SVECTOR g_SubmarDrawRot;
extern MATRIX g_SubmarViewMat;

void* SubmarDrawModel(void* pkt, void* model);

void SubmarDrawEnemies(void) {
    SubmarEnemy* enemy;
    void* pkt;

    pkt = g_SubmarModelPrims[g_SubmarBufIdx];
    enemy = g_SubmarEnemies;
    do {
        if ((enemy->flags & 0x20) ||
            ((enemy->flags & 3) && (enemy->flags & 0x10) && (enemy->radarFlags & 0xF00))) {
            g_SubmarDrawPos.vx = enemy->pos.vx >> 12;
            g_SubmarDrawPos.vy = enemy->pos.vy >> 12;
            g_SubmarDrawPos.vz = enemy->pos.vz >> 12;
            g_SubmarDrawRot.vx = enemy->rot.vx;
            g_SubmarDrawRot.vy = enemy->rot.vy;
            g_SubmarDrawRot.vz = enemy->rot.vz;
            pkt = SubmarDrawModel(pkt, enemy->model);
        }
        enemy++;
    } while (enemy < &g_SubmarEnemies[12]);

    gte_SetRotMatrix(&g_SubmarViewMat);
    gte_SetTransMatrix(&g_SubmarViewMat);
}
