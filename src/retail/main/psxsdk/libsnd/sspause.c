//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsSndSetPauseMode(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    _SsVmGetSeqVol(seq_access_num | (seq_num << 8), &score->saved_voll, &score->saved_volr);
    _ss_score[seq_access_num][seq_num].flags &= ~1;
    _ss_score[seq_access_num][seq_num].flags &= ~8;
    _ss_score[seq_access_num][seq_num].flags |= 2;
}

void SsSeqPause(short seq_access_num) { _SsSndSetPauseMode(seq_access_num, 0); }

void SsSepPause(short seq_access_num, short seq_num) { _SsSndSetPauseMode(seq_access_num, seq_num); }
