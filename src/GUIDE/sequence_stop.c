//! PSYQ=3.5 O=1
#include "audio.h"
#include <libetc.h>
#include <libsnd.h>

void SsSeqSetVol(s16 seq, s16 left, s16 right);

void GuideStopSequence(s16 sequence) {
    SsSeqSetVol(sequence, 0, 0);
    VSync(0);
    SsSeqStop(sequence);
}
