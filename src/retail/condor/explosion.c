//! PSYQ=3.3
#include "condor.h"

// The tables of the frames have three numbers for each one: how it is drawn (0 solid, 1 adds to the
// background, 4 adds a quarter), its time and its image.
#define CONDOR_FRAME_NUMBERS 3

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

// Goes on with the frames of an explosion and draws it. An inline function gives other code.
#define CONDOR_STEP_BLAST(poly, explosion, clutY, top)                                             \
    step = explosion->step;                                                                        \
    if (step >= 0x40) {                                                                            \
        explosion->step = CONDOR_NO_EXPLOSION;                                                     \
        explosion->timer = 0;                                                                      \
    } else if (step < 11) {                                                                        \
        if (explosion->timer == 0) {                                                               \
            explosion->step++;                                                                     \
            explosion->timer = frames[explosion->step * CONDOR_FRAME_NUMBERS + 1] - 1;             \
            explosion->image = frames[explosion->step * CONDOR_FRAME_NUMBERS + 2];                 \
            poly->clut = GetClut(0x340, clutY);                                                    \
        } else {                                                                                   \
            explosion->timer--;                                                                    \
        }                                                                                          \
        blend = frames[explosion->step * CONDOR_FRAME_NUMBERS];                                    \
        if (blend == 0) {                                                                          \
            SetSemiTrans(poly, 0);                                                                 \
        }                                                                                          \
        if (blend == 1) {                                                                          \
            SetSemiTrans(poly, 1);                                                                 \
            poly->tpage = GetTPage(0, 1, 0x340, 0);                                                \
        }                                                                                          \
        if (blend == 4) {                                                                          \
            SetSemiTrans(poly, 1);                                                                 \
            poly->tpage = GetTPage(0, 3, 0x340, 0);                                                \
        }                                                                                          \
        CONDOR_PUT_BLAST(poly, explosion, top);                                                    \
        AddPrim(&g_CondorDrawBuf->ot[0], poly);                                                    \
    } else {                                                                                       \
        explosion->step++;                                                                         \
    }

// Hurts the enemies in a box around an explosion, with a unit that is there only for this and a u16 of the name z.
// An inline function gives other code.
#define CONDOR_HURT_AROUND(blast, explosion, boxWidth)                                             \
    (blast).pos.vx = (explosion)->x + CONDOR_MIDDLE_X;                                             \
    (blast).pos.vy = (explosion)->y + CONDOR_MIDDLE_Y + 16;                                        \
    z = (explosion)->z;                                                                            \
    (blast).width = boxWidth;                                                                      \
    (blast).height = 32;                                                                           \
    (blast).pos.vz = z;                                                                            \
    (blast).attack = (explosion)->attack;                                                          \
    (blast).unitClass = (explosion)->unitClass;                                                    \
    CondorHitEnemies(&(blast))

// Draws an explosion, which hurts the enemies around it at the end.
void CondorDrawExplosion(POLY_FT4* poly, CondorExplosion* explosion) {
    CondorUnit blast;
    s16 frames[] = {
        4, 1, 0, 1, 1, 0, 0, 1, 0, 0, 2, 1, 0, 2, 2, 0, 2, 3,
        0, 4, 4, 0, 6, 5, 0, 6, 6, 1, 6, 7, 4, 6, 7, 4, 1, 7,
    };
    s16 blend;
    u32 step;
    u16 z;

    CONDOR_STEP_BLAST(poly, explosion, 0xF1, 0);
    if (explosion->step == 12) {
        CONDOR_HURT_AROUND(blast, explosion, 64);
    }
}

// The same for the smaller one of a plain catapult, with other colors and half the width.
void CondorDrawSmallExplosion(POLY_FT4* poly, CondorExplosion* explosion) {
    CondorUnit blast;
    s16 frames[] = {
        4, 1, 0, 0, 1, 0, 0, 1, 0, 0, 2, 1, 4, 2, 2, 4, 2, 3,
        4, 4, 4, 4, 6, 5, 4, 6, 6, 4, 3, 7, 4, 2, 7, 4, 1, 7,
    };
    s16 blend;
    u32 step;
    u16 z;

    CONDOR_STEP_BLAST(poly, explosion, 0xF3, 0x40);
    if (explosion->step == 10) {
        CONDOR_HURT_AROUND(blast, explosion, 32);
    }
}

// Starts an explosion where a bomb or a shell is. The result is 0 when there is no place for one.
s32 CondorAddExplosion(CondorUnit* unit) {
    s16 i;
    u16 x;
    CondorExplosion* explosion;

    explosion = g_CondorExplosions;
    for (i = 0; i < CONDOR_EXPLOSIONS; i++, explosion++) {
        if (explosion->step == CONDOR_NO_EXPLOSION) {
            x = unit->pos.vx;
            g_CondorSoundCmd = CONDOR_SOUND_CHANNEL2;
            g_CondorSoundParam1 = CONDOR_PAN_MIDDLE;
            g_CondorSoundParam2 = 0;
            AkaoExec();
            g_CondorSoundCmd = CONDOR_SOUND_CHANNEL2;
            g_CondorSoundParam2 = CONDOR_SOUND_EXPLOSION;
            g_CondorSoundParam1 = CONDOR_PAN(x);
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
