//! PSYQ=3.3
#include "condor.h"

typedef struct {
    s16 blend; // 4 adds a quarter
    s16 time;
    s16 image;
} CondorBlastFrame;

// The images stand in two rows of four, 64 by 32.
#define CONDOR_PUT_BLAST(poly, explosion, top)                                                     \
    (poly)->u0 = ((explosion)->image & 3) << 6;                                                    \
    (poly)->v0 = ((explosion)->image & 4) * 8 + (top);                                             \
    (poly)->u1 = (((explosion)->image & 3) << 6) + 63;                                             \
    (poly)->v1 = ((explosion)->image & 4) * 8 + (top);                                             \
    (poly)->u2 = ((explosion)->image & 3) << 6;                                                    \
    (poly)->v2 = ((explosion)->image & 4) * 8 + (top) + 31;                                        \
    (poly)->u3 = (((explosion)->image & 3) << 6) + 63;                                             \
    (poly)->v3 = ((explosion)->image & 4) * 8 + (top) + 31;                                        \
    (poly)->x0 = (explosion)->x + 0x80;                                                            \
    (poly)->y0 = (explosion)->y + 0x68;                                                            \
    (poly)->x1 = (explosion)->x + 0xC0;                                                            \
    (poly)->y1 = (explosion)->y + 0x68;                                                            \
    (poly)->x2 = (explosion)->x + 0x80;                                                            \
    (poly)->y2 = (explosion)->y + 0x88;                                                            \
    (poly)->x3 = (explosion)->x + 0xC0;                                                            \
    (poly)->y3 = (explosion)->y + 0x88

// Draws an explosion, which hurts the enemies around it at the end.
void CondorDrawExplosion(POLY_FT4* poly, CondorExplosion* explosion) {
    CondorUnit blast;
    CondorBlastFrame frames[] = {
        {4, 1, 0}, {1, 1, 0}, {0, 1, 0}, {0, 2, 1}, {0, 2, 2}, {0, 2, 3},
        {0, 4, 4}, {0, 6, 5}, {0, 6, 6}, {1, 6, 7}, {4, 6, 7}, {4, 1, 7},
    };
    s16 blend;
    u32 step;
    s16 timer;
    u16 z;

    step = explosion->step;
    if (step >= 0x40) {
        explosion->step = 0xFF;
        explosion->timer = 0;
    } else if (step < 11) {
        if (explosion->timer == 0) {
            explosion->step++;
            // The original reads the low bytes of the time and the image at offsets from the table.
            timer = ((u8*)frames)[explosion->step * 6 + 2];
            timer--;
            explosion->timer = timer;
            explosion->image = ((u8*)frames)[explosion->step * 6 + 4];
            poly->clut = GetClut(0x340, 0xF1);
        } else {
            timer = explosion->timer;
            timer--;
            explosion->timer = timer;
        }
        blend = frames[explosion->step].blend;
        if (blend == 0) {
            SetSemiTrans(poly, 0);
        }
        if (blend == 1) {
            SetSemiTrans(poly, 1);
            poly->tpage = GetTPage(0, 1, 0x340, 0);
        }
        if (blend == 4) {
            SetSemiTrans(poly, 1);
            poly->tpage = GetTPage(0, 3, 0x340, 0);
        }
        CONDOR_PUT_BLAST(poly, explosion, 0x0);
        AddPrim(&g_CondorDrawBuf->ot[0], poly);
    } else {
        explosion->step++;
    }
    if (explosion->step == 12) {
        blast.pos.vx = explosion->x + 0x100;
        blast.pos.vy = explosion->y + 0x210;
        z = explosion->z;
        blast.width = 64;
        blast.height = 32;
        blast.pos.vz = z;
        blast.attack = explosion->attack;
        blast.unitClass = explosion->unitClass;
        CondorHitEnemies(&blast);
    }
}

// The same for a smaller one.
void CondorDrawSmoke(POLY_FT4* poly, CondorExplosion* explosion) {
    CondorUnit blast;
    CondorBlastFrame frames[] = {
        {4, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 2, 1}, {4, 2, 2}, {4, 2, 3},
        {4, 4, 4}, {4, 6, 5}, {4, 6, 6}, {4, 3, 7}, {4, 2, 7}, {4, 1, 7},
    };
    s16 blend;
    u32 step;
    s16 timer;
    u16 z;

    step = explosion->step;
    if (step >= 0x40) {
        explosion->step = 0xFF;
        explosion->timer = 0;
    } else if (step < 11) {
        if (explosion->timer == 0) {
            explosion->step++;
            // The original reads the low bytes of the time and the image at offsets from the table.
            timer = ((u8*)frames)[explosion->step * 6 + 2];
            timer--;
            explosion->timer = timer;
            explosion->image = ((u8*)frames)[explosion->step * 6 + 4];
            poly->clut = GetClut(0x340, 0xF3);
        } else {
            timer = explosion->timer;
            timer--;
            explosion->timer = timer;
        }
        blend = frames[explosion->step].blend;
        if (blend == 0) {
            SetSemiTrans(poly, 0);
        }
        if (blend == 1) {
            SetSemiTrans(poly, 1);
            poly->tpage = GetTPage(0, 1, 0x340, 0);
        }
        if (blend == 4) {
            SetSemiTrans(poly, 1);
            poly->tpage = GetTPage(0, 3, 0x340, 0);
        }
        CONDOR_PUT_BLAST(poly, explosion, 0x40);
        AddPrim(&g_CondorDrawBuf->ot[0], poly);
    } else {
        explosion->step++;
    }
    if (explosion->step == 10) {
        blast.pos.vx = explosion->x + 0x100;
        blast.pos.vy = explosion->y + 0x210;
        z = explosion->z;
        blast.width = 32;
        blast.height = 32;
        blast.pos.vz = z;
        blast.attack = explosion->attack;
        blast.unitClass = explosion->unitClass;
        CondorHitEnemies(&blast);
    }
}

// Starts an explosion where a bomb is. The result is 0 when there is no place for one.
s32 CondorAddExplosion(CondorUnit* unit) {
    s16 i;
    u16 x;
    CondorExplosion* explosion;

    explosion = g_CondorExplosions;
    for (i = 0; i < CONDOR_EXPLOSIONS; i++, explosion++) {
        if (explosion->step == 0xFF) {
            x = unit->pos.vx;
            g_CondorSoundCmd = CONDOR_SOUND_CHANNEL2;
            g_CondorSoundParam1 = 0x40;
            g_CondorSoundParam2 = 0;
            AkaoExec();
            g_CondorSoundCmd = CONDOR_SOUND_CHANNEL2;
            g_CondorSoundParam2 = 0xF;
            g_CondorSoundParam1 = (x & 0x1FF) >> 2;
            AkaoExec();
            g_CondorExplosions[i].step = 0;
            g_CondorExplosions[i].x = unit->view.vx;
            g_CondorExplosions[i].y = unit->view.vy;
            g_CondorExplosions[i].z = unit->view.vz;
            g_CondorExplosions[i].attack = unit->attack;
            g_CondorExplosions[i].unitClass = unit->unitClass;
            return 1;
        }
    }
    return 0;
}
