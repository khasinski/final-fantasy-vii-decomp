//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_private.h"

// Reads one root offset: a flag bit and 7 bits, or 16 bits when the flag is set.
s32 BattleModelAnimReadDynamicFrameOffsBits(u8* data, s32* pos) {
    s32 start;
    s32 bit;
    s32 window;
    s32 flag;

    start = *pos;
    data += start / 8;
    bit = start & 7;
    window = (data[0] << 8) | data[1];
    flag = 1 << (15 - bit);
    if ((window & flag) == 0) {
        *pos = start + 8;
        return (s32)(window << (bit + 1) << 16) >> 25;
    }
    window = (window << 8) | data[2];
    *pos = start + 17;
    return (s32)(window << (bit + 1) << 8) >> 16;
}

static s32 BattleModelAnimReadBitStream(u8* data, s32* pos, s32 numBits) {
    s32 bits;
    s32 i;

    bits = 0;
    for (i = 0; i < numBits; i++) {
        bits <<= 1;
        if ((data[*pos / 8] >> (7 - (*pos & 7))) & 1) {
            bits++;
        }
        *pos = *pos + 1;
    }
    bits <<= 32 - numBits;
    bits >>= 32 - numBits;
    return bits;
}

// Reads one rotation delta: a flag bit (0 for no change), a 3-bit size, then a signed value of that
// many bits. Size 0 stands for -1 and 7 for a full angle.
s16 BattleModelAnimReadEncryptedRotBits(u8* data, s32* pos, s32 shift) {
    s32 size;
    s32 value;

    if (!BattleModelAnimReadBitStream(data, pos, 1)) {
        return 0;
    }
    size = BattleModelAnimReadBitStream(data, pos, 3) & 7;
    switch (size) {
    case 0:
        return -1 << shift;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        value = BattleModelAnimReadBitStream(data, pos, size);
        if (value >= 0) {
            value += 1 << (size - 1);
        } else {
            value -= 1 << (size - 1);
        }
        return value << shift;
    case 7:
        return BattleModelAnimReadBitStream(data, pos, 12 - shift) << shift;
    }
}

// Decodes one frame of a packed animation into the bones. `pos` is the bit offset into the stream:
// at 0 the first frame is read in full, the later ones hold changes. Returns the new offset, or 0
// at the end of the stream.
s32 BattleModelReadAnimStream(BattleModelSub* bones, s32 pos, s16 numBones, u8* anim) {
    u16 size = ((BattleAnimStream*)anim)->size;
    s32 shift = ((BattleAnimStream*)anim)->shift;
    s32 i;

    anim = ((BattleAnimStream*)anim)->data;
    if (pos == 0) {
        bones->trans.vx = BattleModelAnimReadBitStream(anim, &pos, 16);
        bones->trans.vy = BattleModelAnimReadBitStream(anim, &pos, 16);
        bones->trans.vz = BattleModelAnimReadBitStream(anim, &pos, 16);
        for (i = 0; i < numBones; i++) {
            bones[i].rot.vx = BattleModelAnimReadBitStream(anim, &pos, 12 - shift) << shift;
            bones[i].rot.vy = BattleModelAnimReadBitStream(anim, &pos, 12 - shift) << shift;
            bones[i].rot.vz = BattleModelAnimReadBitStream(anim, &pos, 12 - shift) << shift;
        }
    } else {
        bones->trans.vx += BattleModelAnimReadDynamicFrameOffsBits(anim, &pos);
        bones->trans.vy += BattleModelAnimReadDynamicFrameOffsBits(anim, &pos);
        bones->trans.vz += BattleModelAnimReadDynamicFrameOffsBits(anim, &pos);
        for (i = 0; i < numBones; i++) {
            bones[i].rot.vx += BattleModelAnimReadEncryptedRotBits(anim, &pos, shift);
            bones[i].rot.vy += BattleModelAnimReadEncryptedRotBits(anim, &pos, shift);
            bones[i].rot.vz += BattleModelAnimReadEncryptedRotBits(anim, &pos, shift);
        }
    }
    return -((u16)((pos + 7) / 8) < size) & pos;
}
