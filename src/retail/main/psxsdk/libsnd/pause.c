//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsSndPause(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    _SsVmSeqKeyOff(seq_access_num | (seq_num << 8));
    score->play_mode = 0;
    _ss_score[seq_access_num][seq_num].flags &= ~2;
}
