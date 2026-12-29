//! PSYQ=3.5 G=8 COMM=true O=1 CC1=2.6.3
#include "chunks.h"
#include "file.h"

enum { BLOCK_SIZE = 1024, SECTOR_SIZE = 2048 };

GuideChunk* g_Block;
GuideChunk* g_NextBlock;
s32 g_SectorsLeft, g_SectorCount;
extern GuideChunk g_ArchiveSector[2];
s32 (*g_StreamBlocks)(s32 file, u8* dst, u32 size);
s32 (*g_ReceiveBlocks)(void* start, u8* cursor);

s32 GuideStreamArchive(s32 file, u8* dst, u32 size) {
    do {
        GuideReadBlock(file, (u8*)g_ArchiveSector, BLOCK_SIZE);
    } while (GuideUnpackChunk(g_ArchiveSector));
    return 0;
}

// A sector holds two chunks. Restart the countdown if the drive delivered an unexpected sector.
s32 GuideReceiveArchive(void* start, u8* cursor) {
    s32 more;
    if (!CdGetSector(g_ArchiveSector, SECTOR_SIZE / 4)) {
        printf("can't get sect");
    }
    *g_Block = g_ArchiveSector[0];
    if ((g_Block->header.remaining + 1) / 2 != g_SectorsLeft) {
        g_SectorsLeft = g_SectorCount;
        return -1;
    }
    g_SectorsLeft--;
    more = GuideUnpackChunk(g_Block);
    if (more) {
        *g_Block = g_ArchiveSector[1];
        more = GuideUnpackChunk(g_Block);
    }
    return more;
}

void GuideSetArchiveReader(void) {
    g_StreamBlocks = GuideStreamArchive;
    g_ReceiveBlocks = GuideReceiveArchive;
}

void GuideReadArchive(void* dst, s32 size) {
    GuideSetArchiveReader();
    GuideBeginStream(dst);
    g_SectorsLeft = (size + SECTOR_SIZE - 1) / SECTOR_SIZE;
    g_SectorCount = g_SectorsLeft;
    GuideStartRead(SECTOR_SIZE, dst);
}

void GuideReadArchiveSync(void* dst, s32 size) {
    GuideSetArchiveReader();
    GuideBeginStream(dst);
    g_SectorsLeft = (size + SECTOR_SIZE - 1) / SECTOR_SIZE;
    g_SectorCount = g_SectorsLeft;
    GuideStartRead(SECTOR_SIZE, dst);
    GuideWaitRead(0);
}

// Leave enough space for each chunk to expand in place, rounded up to a word.
s32 GuideStreamPacked(s32 file, u8* dst, u32 size) {
    s16 stride;
    s32 more;
    do {
        GuideReadBlock(file, (u8*)g_NextBlock, BLOCK_SIZE);
        stride = g_NextBlock->header.unpackedSize;
        if (stride < BLOCK_SIZE) {
            stride = BLOCK_SIZE;
        }
        more = g_NextBlock->header.remaining - 1;
        g_NextBlock = (GuideChunk*)((u32*)g_NextBlock + (stride + 3) / 4);
    } while (more);
    return 0;
}

void GuideEndPackedRead(u8* dest) {
    s16 stride;
    s32 more;
    GuideBeginStream(dest);
    do {
        *g_Block = *(GuideChunk*)dest;
        stride = g_Block->header.unpackedSize;
        if (stride < BLOCK_SIZE) {
            stride = BLOCK_SIZE;
        }
        more = g_Block->header.remaining - 1;
        GuideUnpackChunk(g_Block);
        dest += ((stride + 3) / 4) * 4;
    } while (more);
}

s32 GuideReceivePacked(void* start, u8* cursor) {
    s16 stride;
    s32 more;
    CdGetSector(g_NextBlock, BLOCK_SIZE / 4);
    stride = g_NextBlock->header.unpackedSize;
    if (stride < BLOCK_SIZE) {
        stride = BLOCK_SIZE;
    }
    more = g_NextBlock->header.remaining - 1;
    g_NextBlock = (GuideChunk*)((u32*)g_NextBlock + (stride + 3) / 4);
    if (more) {
        CdGetSector(g_NextBlock, BLOCK_SIZE / 4);
        stride = g_NextBlock->header.unpackedSize;
        if (stride < BLOCK_SIZE) {
            stride = BLOCK_SIZE;
        }
        more = g_NextBlock->header.remaining - 1;
        g_NextBlock = (GuideChunk*)((u32*)g_NextBlock + (stride + 3) / 4);
    }
    return more;
}

void GuideSetPackedReader(void) {
    g_StreamBlocks = GuideStreamPacked;
    g_ReceiveBlocks = GuideReceivePacked;
}

void GuideBeginPackedRead(u8* dest) {
    GuideBeginStream(dest);
    g_NextBlock = (GuideChunk*)dest;
    GuideSetPackedReader();
    GuideStartRead(SECTOR_SIZE, dest);
}

void GuideBeginPackedReadSync(u8* dest) {
    GuideBeginStream(dest);
    g_NextBlock = (GuideChunk*)dest;
    GuideSetPackedReader();
    GuideStartRead(SECTOR_SIZE, dest);
    GuideWaitRead(0);
}

void GuideSetBlockBuffer(GuideChunk* block) { g_Block = block; }
