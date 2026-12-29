//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsContBankChange(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    score->vab_id = *score->seq_ptr++;
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}
