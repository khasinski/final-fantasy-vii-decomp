//! PSYQ=3.5 O=1
#include "audio.h"
#include <libsnd.h>

extern s16 g_SequenceVolume;

s16 GuideOpenSequence(u8* data, s16 vab) {
    s16 sequence;

    SsUtSetReverbDepth(0, 0);
    sequence = SsSeqOpen((u_long*)data, vab);
    SsSetMVol(127, 127);
    SsSeqSetVol(sequence, g_SequenceVolume, g_SequenceVolume);
    return sequence;
}
