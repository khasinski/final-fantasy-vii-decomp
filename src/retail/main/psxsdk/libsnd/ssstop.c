//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsSndStop(short sep_access_num, short seq_num) {
    struct SeqStruct* score;
    int i;

    score = &_ss_score[sep_access_num][seq_num];
    _ss_score[sep_access_num][seq_num].flags &= ~SEQ_FLAG_1;
    _ss_score[sep_access_num][seq_num].flags &= ~SEQ_FLAG_2;
    _ss_score[sep_access_num][seq_num].flags &= ~SEQ_FLAG_8;
    _ss_score[sep_access_num][seq_num].flags |= SEQ_FLAG_4;
    _SsVmSeqKeyOff(sep_access_num | (seq_num << 8));
    score->play_mode = SSPLAY_PAUSE;
    score->elapsed = 0;
    score->loop_pending = 0;
    score->rpn1 = 0;
    score->rpn2 = 0;
    score->rpn_count = 0;
    score->nrpn1 = 0;
    score->nrpn2 = 0;
    score->nrpn_count = 0;
    score->channel_idx = 0;
    score->loops_done = 0;
    score->loop_pending = 0;
    score->loop_count = 0;
    score->loop_active = 0;
    score->running_status = 0;
    score->delta_value = score->first_delta;
    score->current_tempo = score->tempo;
    score->tick_rate = score->first_tick_rate;
    score->seq_ptr = score->read_pos;
    score->loop_pos = score->read_pos;
    for (i = 0; i < 16; i++) {
        score->programs[i] = i;
        score->panpot[i] = 64;
        score->vol[i] = 127;
    }
    score->saved_voll = 127;
    score->saved_volr = 127;
}

void SsSeqStop(short seq_access_num) { _SsSndStop(seq_access_num, 0); }

void SsSepStop(short sep_access_num, short seq_num) {
    _SsSndStop(sep_access_num, seq_num);
}
