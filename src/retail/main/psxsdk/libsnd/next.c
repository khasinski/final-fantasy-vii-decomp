//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// Goes to the next part of a sequence and plays it from the start.
void _SsSndNextSep(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    score->l_count = 1;
    score->loops_done = 0;
    _ss_score[seq_access_num][seq_num].flags &= ~0x100;
    _ss_score[seq_access_num][seq_num].flags &= ~8;
    _ss_score[seq_access_num][seq_num].flags &= ~2;
    _ss_score[seq_access_num][seq_num].flags &= ~4;
    _ss_score[seq_access_num][seq_num].flags &= ~0x200;
    score->play_mode = 1;
    score->seq_ptr = score->read_pos;
    _ss_score[seq_access_num][seq_num].flags |= 1;
}
