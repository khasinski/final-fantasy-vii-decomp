//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsSetPitchBend(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    u8 channel = score->channel_idx;
    u8 bend = *score->seq_ptr++;

    _SsVmPitchBend(seq_access_num | (seq_num << 8), score->vab_id, score->programs[channel], bend);
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}
