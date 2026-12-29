//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsSndSetReplayMode(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    if (score->flags & 0x204) {
        return;
    }
    if (score->flags & 0x100) {
        return;
    }
    _ss_score[seq_access_num][seq_num].flags &= ~2;
    _ss_score[seq_access_num][seq_num].flags |= 8;
    _ss_score[seq_access_num][seq_num].flags |= 1;
}

void SsSeqReplay(short seq_access_num) { _SsSndSetReplayMode(seq_access_num, 0); }

void SsSepReplay(short seq_access_num, short seq_num) { _SsSndSetReplayMode(seq_access_num, seq_num); }
