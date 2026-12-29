//! PSYQ=3.5 G=8 COMM=true O=1
#include "file.h"

s32 (*g_StreamBlocks)(s32 file, void* dst, u32 size);
s32 (*g_ReceiveBlocks)(void* start, u8* cursor);

void GuideSetFileReader(void) {
    g_StreamBlocks = GuideReadBlock;
    g_ReceiveBlocks = NULL;
}
