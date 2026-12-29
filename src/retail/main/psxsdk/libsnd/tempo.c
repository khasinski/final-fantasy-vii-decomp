//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// Brings the tempo closer to its target, every tempo_step ticks or by -tempo_step a tick.
void _SsSndTempo(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    score->tempo_time--;
    if (score->tempo_step > 0) {
        if (score->tempo_time % score->tempo_step != 0) {
            return;
        }
        if (score->current_tempo > score->tempo_target || score->current_tempo < score->tempo_target) {
            score->current_tempo =
                score->current_tempo > score->tempo_target ? score->current_tempo - 1 : score->current_tempo + 1;
        }
    } else {
        if (score->current_tempo > score->tempo_target) {
            score->current_tempo += score->tempo_step;
            if (score->current_tempo < score->tempo_target) {
                score->current_tempo = score->tempo_target;
            }
        } else if (score->current_tempo < score->tempo_target) {
            score->current_tempo -= score->tempo_step;
            if (score->current_tempo > score->tempo_target) {
                score->current_tempo = score->tempo_target;
            }
        }
    }
    score->tick_rate = score->resolution * score->current_tempo * 10 / (VBLANK_MINUS * 60);
    if (score->tick_rate <= 0) {
        score->tick_rate = 1;
    }
    if (score->tempo_time == 0 || score->current_tempo == score->tempo_target) {
        _ss_score[seq_access_num][seq_num].flags &= ~0x40;
        _ss_score[seq_access_num][seq_num].flags &= ~0x80;
    }
}
