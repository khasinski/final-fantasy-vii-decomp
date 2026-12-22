//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/main_private.h"

// Archives of gzip blocks, each after a header of three u16: packed size, unpacked size
// and type. A packed size of 0 ends the archive
#define BIN_HDR_SIZE 6

static u8* s_Bin;

void SysGzipSetDataBlock(u8* bin) { s_Bin = bin; }

u16 SysGzipGetType(void) {
    u16 zippedSize;
    u16 type;

    zippedSize = s_Bin[0] | (s_Bin[1] << 8);
    type = 0xFFFF;
    if (zippedSize != 0) {
        type = s_Bin[4] | (s_Bin[5] << 8);
    }
    return type;
}

u16 SysGzipGetSize(void) {
    u16 zippedSize;
    u16 size;

    zippedSize = s_Bin[0] | (s_Bin[1] << 8);
    size = 0;
    if (zippedSize != 0) {
        size = s_Bin[2] | (s_Bin[3] << 8);
    }
    return size;
}

u32 SysGzipPackDecompressNextBlock(u8* dst) {
    u16 zippedSize;
    s32 size;

    size = -1;
    if (zippedSize = s_Bin[0] | (s_Bin[1] << 8)) {
        size = Unzip(s_Bin + BIN_HDR_SIZE, dst);
        if (size == (s_Bin[2] | (s_Bin[3] << 8))) {
            s_Bin += zippedSize + BIN_HDR_SIZE;
        }
    }
    return size;
}
