//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// The only meta event kept in a SEQ is the tempo, in microseconds per beat.
void _SsGetMetaEvent(short seq_access_num, short seq_num, unsigned char type) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    int tempo;

    tempo = *score->seq_ptr++ << 16;
    tempo |= *score->seq_ptr++ << 8;
    tempo |= *score->seq_ptr++;
    score->current_tempo = 60000000 / tempo;
    if (score->resolution * score->current_tempo * 10 < VBLANK_MINUS * 60) {
        score->tick_rate = score->tick_wait = VBLANK_MINUS * 600 / (score->resolution * score->current_tempo);
    } else {
        score->tick_wait = -1;
        score->tick_rate = score->resolution * score->current_tempo * 10 / (VBLANK_MINUS * 60);
        if (VBLANK_MINUS * 30 < score->resolution * score->current_tempo * 10 % (VBLANK_MINUS * 60)) {
            score->tick_rate++;
        }
    }
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}
