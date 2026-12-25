// C equivalent of src/PREVIEWS/main/lzss.s (and src/SAMPLER/main/lzss.s with VERSION_SAMPLER).
// The original keeps its state globals in .text and suspends mid-loop with a coroutine jump (jr $v0).
#include <game.h>

#ifdef VERSION_SAMPLER
#define LZS_CHUNK_SIZE 0x4000
#else
#define LZS_CHUNK_SIZE 0x4800
#endif

enum {
    LZS_STAGE_START,
    LZS_STAGE_TEST_FLAG,
    LZS_STAGE_READ_LENGTH,
    LZS_STAGE_SHIFT_FLAGS
};

u8* g_LzsSrc;
u8* g_LzsDst;
u32 g_LzsRemaining;
u8* g_LzsDstStart;
s32 g_LzsFlags;
s32 g_LzsFlagBits;
u32 g_LzsOffset;
s32 g_LzsStage;

// Address of entry `index` of a pack: a table of byte offsets from its start.
void* SysCdromGetPackPointer(void* pack, s32 index) {
    u32* table = (u32*)pack;
    return (u8*)pack + table[index];
}

// Prepares incremental LZSS decompression of `src` into `dst`.
void SysCdromSetLzsExtract(void* src, void* dst) {
    g_LzsSrc = (u8*)src;
    g_LzsDst = (u8*)dst;
    g_LzsDstStart = (u8*)dst;
    g_LzsStage = LZS_STAGE_START;
}

// Extracts one chunk of LZS_CHUNK_SIZE compressed bytes.
// Returns 1 when more chunks remain, 0 when extraction finishes.
s32 SysCdromContinueLzsExtract(void) {
    u8* src = g_LzsSrc;
    u8* dst = g_LzsDst;
    u32 remaining = g_LzsRemaining;
    u8* dstStart = g_LzsDstStart;
    s32 flags = g_LzsFlags;
    s32 flagBits = g_LzsFlagBits;
    u32 offset = g_LzsOffset;
    s32 chunk = LZS_CHUNK_SIZE;
    s32 stage = g_LzsStage;

    if (stage == LZS_STAGE_START) {
        remaining = *(u32*)src;
        src += 4;
        chunk -= 4;
        flagBits = 0;
    }

    for (;;) {
        if (stage == LZS_STAGE_START) {
            if (flagBits == 0) {
                flagBits = 8;
                flags = *src++;
                remaining--;
                chunk--;
                if (remaining == 0) {
                    return 0;
                }
                if (chunk == 0) {
                    g_LzsStage = LZS_STAGE_TEST_FLAG;
                    break;
                }
            }
            stage = LZS_STAGE_TEST_FLAG;
        }

        if (stage == LZS_STAGE_TEST_FLAG) {
            if (flags & 1) {
                *dst++ = *src++;
                remaining--;
                chunk--;
                if (remaining == 0) {
                    return 0;
                }
                if (chunk == 0) {
                    g_LzsStage = LZS_STAGE_SHIFT_FLAGS;
                    break;
                }
                stage = LZS_STAGE_SHIFT_FLAGS;
            } else {
                offset = *src++;
                chunk--;
                if (chunk == 0) {
                    g_LzsStage = LZS_STAGE_READ_LENGTH;
                    break;
                }
                stage = LZS_STAGE_READ_LENGTH;
            }
        }

        if (stage == LZS_STAGE_READ_LENGTH) {
            u32 lenByte = *src++;
            u8* end;
            u32 back;
            u8* ref;

            offset |= (lenByte & 0xF0) << 4;
            end = dst + (lenByte & 0xF) + 3;
            back = ((u32)(dst - dstStart) - (offset - 0xFEE)) & 0xFFF;
            ref = dst - back;
            while (ref < dstStart) {
                *dst++ = 0;
                ref++;
            }
            while (dst < end) {
                *dst++ = *ref++;
            }
            remaining -= 2;
            chunk--;
            if (remaining == 0) {
                return 0;
            }
            if (chunk <= 0) {
                g_LzsStage = LZS_STAGE_SHIFT_FLAGS;
                break;
            }
            stage = LZS_STAGE_SHIFT_FLAGS;
        }

        if (stage == LZS_STAGE_SHIFT_FLAGS) {
            flags >>= 1;
            flagBits--;
            stage = LZS_STAGE_START;
        }
    }

    g_LzsSrc = src;
    g_LzsDst = dst;
    g_LzsRemaining = remaining;
    g_LzsDstStart = dstStart;
    g_LzsFlags = flags;
    g_LzsFlagBits = flagBits;
    g_LzsOffset = offset;
    return 1;
}
