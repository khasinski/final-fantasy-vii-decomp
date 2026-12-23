//! PSYQ=4.0 CC1=2.7.2

#if defined(RETAIL_USA) || defined(RETAIL_PAL)

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <game.h>
#include "retail_files.h"

// CHOCOBO.DAT is read by sector; these are the packed files in it.
#define CHOCOBO_FILE(sector) (LBA_MINI_CHOCOBO_DAT + (sector))
#define CHOCOBO_TRACK_ADDR ((u_long*)0x80110000)
#define CHOCOBO_MODEL_ADDR ((u_long*)0x80190000)

#define LOAD_FILE(sector, size, dst)                                                                                   \
    SysCdromStartLoadLzs(CHOCOBO_FILE(sector), size, dst, NULL);                                                       \
    do {                                                                                                               \
    } while (SystemCdromReadChain())

extern u8 g_ChocoboTexBuf[2][0x4000];

void ChocoboLoadTrackData(s32 course, s32 bg) {
    RECT trackRect = {384, 0, 256, 256};
    RECT skyRect = {320, 256, 384, 256};

    if (course) {
        SysCdromStartLoadLzs(CHOCOBO_FILE(302), 0x20000, CHOCOBO_TRACK_ADDR, NULL);
    } else {
        SysCdromStartLoadLzs(CHOCOBO_FILE(153), 0x20000, CHOCOBO_TRACK_ADDR, NULL);
    }
    do {
    } while (SystemCdromReadChain());
    LoadImage(&trackRect, CHOCOBO_TRACK_ADDR);
    DrawSync(0);
    if (course) {
        SysCdromStartLoadLzs(CHOCOBO_FILE(350), 0x1E000, CHOCOBO_MODEL_ADDR, NULL);
    } else {
        SysCdromStartLoadLzs(CHOCOBO_FILE(315), 0x1E800, CHOCOBO_MODEL_ADDR, NULL);
    }
    do {
    } while (SystemCdromReadChain());
    switch (bg) {
    case 0:
        SysCdromStartLoadLzs(CHOCOBO_FILE(454), 0x30000, CHOCOBO_TRACK_ADDR, NULL);
        break;
    case 1:
        SysCdromStartLoadLzs(CHOCOBO_FILE(416), 0x30000, CHOCOBO_TRACK_ADDR, NULL);
        break;
    case 2:
        SysCdromStartLoadLzs(CHOCOBO_FILE(388), 0x30000, CHOCOBO_TRACK_ADDR, NULL);
        break;
    case 3:
        SysCdromStartLoadLzs(CHOCOBO_FILE(521), 0x30000, CHOCOBO_TRACK_ADDR, NULL);
        break;
    }
    do {
    } while (SystemCdromReadChain());
    LoadImage(&skyRect, CHOCOBO_TRACK_ADDR);
    DrawSync(0);
    if (course) {
        SysCdromStartLoadLzs(CHOCOBO_FILE(171), 0x6A000, CHOCOBO_TRACK_ADDR, NULL);
    } else {
        SysCdromStartLoadLzs(CHOCOBO_FILE(0), 0x7D000, CHOCOBO_TRACK_ADDR, NULL);
    }
    do {
    } while (SystemCdromReadChain());
}

void ChocoboLoadTextures(void) {
    LOAD_FILE(566, 0x1000, (u_long*)&g_ChocoboTexBuf[0][0x2000]);
    LOAD_FILE(567, 0x1000, (u_long*)&g_ChocoboTexBuf[0][0x3000]);
    LOAD_FILE(565, 0x800, (u_long*)&g_ChocoboTexBuf[1][0]);
    LOAD_FILE(564, 0x800, (u_long*)&g_ChocoboTexBuf[1][0x800]);
}

#endif
