//! PSYQ=3.5 O=1
#include "audio.h"
#include <libetc.h>
#include <libsnd.h>

extern s16 g_SequenceVolume;

void SsSeqSetVol(s16 seq, s16 left, s16 right);

s16 GuideOpenSequence(u8* data, s16 vab) {
    s16 sequence;

    SsUtSetReverbDepth(0, 0);
    sequence = SsSeqOpen(data, vab);
    SsSetMVol(127, 127);
    SsSeqSetVol(sequence, g_SequenceVolume, g_SequenceVolume);
    return sequence;
}
