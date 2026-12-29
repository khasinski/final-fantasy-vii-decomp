//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsSndCrescendo(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    unsigned short voll, volr;

    score->v_time_r--;
    if (score->vol_step > 0) {
        if ((score->v_time_r % score->vol_step) == 0) {
            score->vol_r--;
            if (score->vol_r >= 0) {
                _SsVmGetSeqVol(seq_access_num | (seq_num << 8), &voll, &volr);
                if (voll + 1 <= voll + score->vol_r) {
                    _SsVmSetSeqVol(
                        seq_access_num | (seq_num << 8), voll + 1, volr + 1, 1);
                }
            } else {
                _SsVmSetSeqVol(seq_access_num | (seq_num << 8), 127, 127, 1);
                _ss_score[seq_access_num][seq_num].flags &= ~0x10;
            }
            if (score->v_time_r == 0 || score->vol_r == 0) {
                _ss_score[seq_access_num][seq_num].flags &= ~0x10;
            }
        }
    } else if (score->vol_step < 0) {
        score->vol_r += score->vol_step;
        if (score->vol_r >= 0) {
            _SsVmGetSeqVol(seq_access_num | (seq_num << 8), &voll, &volr);
            if (voll - score->vol_step >= 127 && volr - score->vol_step >= 127) {
                _SsVmSetSeqVol(seq_access_num | (seq_num << 8), 127, 127, 1);
            }
            if ((score->v_time_l - score->v_time_r) * -score->vol_step <
                score->vol_l) {
                _SsVmSetSeqVol(seq_access_num | (seq_num << 8),
                               voll - score->vol_step, volr - score->vol_step, 1);
            }
        } else {
            _SsVmSetSeqVol(seq_access_num | (seq_num << 8), 127, 127, 1);
            _ss_score[seq_access_num][seq_num].flags &= ~0x10;
        }
        if (score->v_time_r == 0 || score->vol_r == 0) {
            _ss_score[seq_access_num][seq_num].flags &= ~0x10;
        }
    }
    _SsVmGetSeqVol(seq_access_num | (seq_num << 8), &score->saved_voll, &score->saved_volr);
}

