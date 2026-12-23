//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "../../../src/retail/submar/submar.h"

#define SUB_ANGLE_STEP 16
#define SUB_COMPASS_WIDTH 125
#define SUB_HP_MAX 0x4000

// Sets the number of a digit in the row of digits of a scale.
#define SET_DIGIT(sprite, digit)                                                                   \
    digit = digit * 4 + 0xC8;                                                                      \
    (sprite).u0 = digit

#define SPRITE_CODE(sprite) (*(u32*)&(sprite).r0)

// Counts a frame counter up, from the end back to the first frame.
#define NEXT_FRAME(value, counter, first, end)                                                     \
    value = counter + 1;                                                                           \
    if (value >= end) {                                                                            \
        value = first;                                                                             \
    }                                                                                              \
    counter = value


// NONMATCHING: the registers of the two dials differ, and the order of two loads in the link of the
// compass (55 lines differ, same size).
// Brings the instruments up to date: depth, speed, compass, pitch, hull, dials, lamps, tubes and clock.
void SubUpdateHud(void) {
    s32 value;
    s32 left, right;
    s32 u;
    s32 n;

    {
        s32 depth;
        s32 tens;
        s32 hundreds;
        s32 thousands;
        s32 y;

        depth = g_SubPlayer.pos.vy >> 12;
        y = depth * 11 / 100;
        value = y - 115;
        g_SubDepthReadout.pointer.y0 = value;
        value = y - 112;
        g_SubDepthReadout.digits[0].y0 = value;
        g_SubDepthReadout.digits[1].y0 = value;
        g_SubDepthReadout.digits[2].y0 = value;
        g_SubDepthReadout.digits[3].y0 = value;
        value = depth / 10;
        tens = value;
        value = depth - tens * 10;
        SET_DIGIT(g_SubDepthReadout.digits[3], value);
        value = tens / 10;
        hundreds = value;
        value = tens - hundreds * 10;
        SET_DIGIT(g_SubDepthReadout.digits[2], value);
        value = hundreds / 10;
        thousands = value;
        value = hundreds - thousands * 10;
        SET_DIGIT(g_SubDepthReadout.digits[1], value);
        value = thousands / 10;
        value = thousands - value * 10;
        SET_DIGIT(g_SubDepthReadout.digits[0], value);
    }
    {
        s32 rest;

        value = g_SubPlayer.speed * 64 / (g_SubTopSpeed * 2);
        n = g_SubPlayer.speed * 200 / (g_SubTopSpeed * 2);
        value = -51 - value;
        g_SubSpeedReadout.pointer.y0 = value;
        value += 3;
        g_SubSpeedReadout.digits[0].y0 = value;
        g_SubSpeedReadout.digits[1].y0 = value;
        g_SubSpeedReadout.digits[2].y0 = value;
        g_SubSpeedReadout.digits[3].y0 = value;
        if (n > 0) {
            g_SubSpeedReadout.digits[0].u0 = 0xF0;
        } else if (n < 0) {
            g_SubSpeedReadout.digits[0].u0 = 0xF4;
            n = -n;
        } else {
            g_SubSpeedReadout.digits[0].u0 = 0xF8;
        }
        value = n / 10;
        rest = value;
        value = n - rest * 10;
        n = rest;
        SET_DIGIT(g_SubSpeedReadout.digits[3], value);
        value = n / 10;
        rest = value;
        value = n - rest * 10;
        n = rest;
        SET_DIGIT(g_SubSpeedReadout.digits[2], value);
        value = n / 10;
        value = n - value * 10;
        SET_DIGIT(g_SubSpeedReadout.digits[1], value);
    }
    {
        u = (g_SubPlayer.rot.vy + 0xC00) & 0xFFF;
        u = (s32)u / SUB_ANGLE_STEP;
        u = (u + 0xCB) & 0xFF;
        value = 256 - u;
        if (value >= SUB_COMPASS_WIDTH) {
            g_SubCompass[0].w = SUB_COMPASS_WIDTH;
            g_SubCompass[0].u0 = u;
            setaddr(&g_SubCompass[0], &g_SubCompass[2]);
        } else {
            g_SubCompass[1].x0 = value - 62;
            g_SubCompass[1].w = SUB_COMPASS_WIDTH - value;
            g_SubCompass[0].u0 = u;
            g_SubCompass[0].w = value;
            g_SubCompass[1].u0 = 0;
            setaddr(&g_SubCompass[0], &g_SubCompass[1]);
        }
    }
    {
        s32 angle;

        angle = g_SubPlayer.rot.vx;
        u = 0x66808080;
        if (angle == 0) {
            u = 0x66C0C0A0;
        }
        n = 0x66808080;
        if (angle == 0) {
            n = 0x64606060;
        }
        angle /= SUB_ANGLE_STEP;
        SPRITE_CODE(g_SubPitchGauge[0]) = n;
        SPRITE_CODE(g_SubPitchGauge[3]) = u;
        g_SubPitchGauge[3].y0 = -48 - angle;
    }
    {
        s32 n;
        s32 x;

        n = g_SubPlayer.hp;
        if (n < 0) {
            n = 0;
        }
        value = n * 127 / SUB_HP_MAX;
        if (value == 0 && n > 0) {
            value = 1;
        }
        g_SubHullBar.bar.x3 = g_SubHullBar.bar.x1 = value - 63;
        value = n * 255 / SUB_HP_MAX;
        value = (value << 8) | (255 - value);
        *(u32*)&g_SubHullBar.bar.r1 = value;
        *(u32*)&g_SubHullBar.bar.r3 = value;
    }
    {
        u16 uv;
        u8 v;
        u8 v2;

        value = g_SubRadarFrame + 1;
        uv = g_SubRadarRow;
        if (value >= 40) {
            value = 0;
            uv++;
            if (uv >= 6) {
                uv = 0;
            }
        }
        left = value + 82;
        right = value + 90;
        g_SubRadarRow = uv;
        g_SubRadarFrame = value;
        g_SubRightDial.beam.x0 = left;
        g_SubRightDial.beam.x2 = left;
        g_SubRightDial.beam.x1 = right;
        g_SubRightDial.beam.x3 = right;
        uv = g_SubRadarTexture[uv];
        left = uv;
        n = left + value;
        left = left + (value + 8);
        v = uv >> 8;
        v2 = v + 26;
        g_SubRightDial.beam.u0 = n;
        g_SubRightDial.beam.u2 = n;
        g_SubRightDial.beam.u1 = left;
        g_SubRightDial.beam.u3 = left;
        g_SubRightDial.beam.v0 = v;
        g_SubRightDial.beam.v1 = v;
        g_SubRightDial.beam.v2 = v2;
        g_SubRightDial.beam.v3 = v2;
    }
    {
        s16 x;

        NEXT_FRAME(right, g_SubWaveFrame, 86, 124);
        value = right;
        if (value >= 41) {
            value -= 41;
            if (value >= 41) {
                value -= 41;
                if (value >= 41) {
                    value -= 41;
                }
            }
        }
        x = value - 126;
        left = value - 122;
        n = right + 112;
        right = right + 116;
        g_SubLeftDial.beam.x0 = x;
        g_SubLeftDial.beam.x2 = x;
        g_SubLeftDial.beam.x1 = left;
        g_SubLeftDial.beam.x3 = left;
        g_SubLeftDial.beam.u0 = n;
        g_SubLeftDial.beam.u2 = n;
        g_SubLeftDial.beam.u1 = right;
        g_SubLeftDial.beam.u3 = right;
    }
    NEXT_FRAME(value, g_SubLampFrame, 0, 32);
    value /= 8;
    value = value * 16 + 0x50;
    g_SubLeftLamp[1].u0 = value;
    NEXT_FRAME(value, g_SubRightSignalFrame, 0, 32);
    value /= 8;
    value = value * 24;
    g_SubRightSignal[1].v0 = value;
    NEXT_FRAME(value, g_SubLeftSignalFrame, 0, 16);
    value /= 4;
    value = value * 24 + 0x81;
    g_SubLeftSignal[1].v0 = value;
    {
        s32 i;
        s32 tube;
        u32 color;

        for (i = 0; i < SUB_TUBES; i++) {
            n = 0x20;
            tube = g_SubPlayer.tubes[i];
            value = tube & 0xFFFF;
            color = 0x66000000;
            if (tube & SUB_TUBE_LOADING) {
                value = value * 255 / g_SubTubeTime;
                n = 0x18;
                value = (255 - value) & 0xFF;
                color = value | (value << 8) | (value << 16) | color;
            } else if (tube & SUB_TUBE_READY) {
                color = 0x66FFFFFF;
                n = 0x10;
            }
            SPRITE_CODE(g_SubTubeLamps[i + 4]) = color;
            g_SubTubeLamps[i + 4].v0 = n;
        }
    }
    {
        s32 x;

        u = g_SubTimer.left;
        if (u < 0) {
            u = 0;
        }
        u /= 60;
        value = u / 600;
        x = value * 8 + 0x78;
        u -= value * 600;
        g_SubClock[0].u0 = x;
        value = u / 60;
        x = value * 8 + 0x78;
        u -= value * 60;
        g_SubClock[1].u0 = x;
        value = u / 10;
        x = value * 8 + 0x78;
        u -= value * 10;
        g_SubClock[2].u0 = x;
        x = u * 8 + 0x78;
        g_SubClock[3].u0 = x;
    }
}
