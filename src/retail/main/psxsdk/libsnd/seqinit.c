//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

short _SsInitSoundSeq(short seq_no, short vab_id, u8* addr) {
    struct SeqStruct* score = _ss_score[seq_no];
    int channel;
    u8 hi;
    u8 mid;

    score->vab_id = vab_id;
    score->resolution = 0;
    score->rpn1 = 0;
    score->rpn2 = 0;
    score->rpn_count = 0;
    score->nrpn1 = 0;
    score->nrpn2 = 0;
    score->nrpn_count = 0;
    score->channel_idx = 0;
    score->first_delta = 0;
    score->elapsed = 0;
    score->tempo = 0;
    score->first_tick_rate = 0;
    score->loops_done = 0;
    score->play_mode = 0;
    score->delta_value = 0;
    score->loop_pending = 0;
    score->loop_count = 0;
    score->loop_active = 0;
    score->running_status = 0;
    score->channel_mute = 0;
    for (channel = 0; channel < 16; channel++) {
        score->programs[channel] = channel;
        score->panpot[channel] = 0x40;
        score->vol[channel] = 0x7F;
    }
    score->tick_wait = 1;
    score->seq_ptr = addr;
    if (*score->seq_ptr == 'S' || *score->seq_ptr == 'p') {
        score->seq_ptr += 8;
        if (addr[7] != 1) {
            printf("This is not SEQ Data.\n");
            return -1;
        }
    } else {
        printf("This is an old SEQ Data Format.\n");
        return 0;
    }
    hi = *score->seq_ptr++;
    score->resolution = (hi << 8) | *score->seq_ptr++;
    hi = *score->seq_ptr++;
    mid = *score->seq_ptr++;
    score->tempo = (hi << 16) | (mid << 8) | *score->seq_ptr++;
    if (score->tempo / 2 < 60000000 % score->tempo) {
        score->tempo = 60000000 / score->tempo + 1;
    } else {
        score->tempo = 60000000 / score->tempo;
    }
    score->current_tempo = score->tempo;
    score->seq_ptr += 2; // Time signature
    score->delta_value = score->first_delta = _SsReadDeltaValue(seq_no, 0);
    score->read_pos = score->seq_ptr;
    score->loop_pos = score->seq_ptr;
    if (score->resolution * score->tempo * 10 < VBLANK_MINUS * 60) {
        score->tick_rate = score->tick_wait =
            VBLANK_MINUS * 600 / (score->resolution * score->tempo);
    } else {
        score->tick_wait = -1;
        score->tick_rate =
            score->resolution * score->tempo * 10 / (VBLANK_MINUS * 60);
        if (VBLANK_MINUS * 30 <
            score->resolution * score->tempo * 10 % (VBLANK_MINUS * 60)) {
            score->tick_rate++;
        }
    }
    score->first_tick_rate = score->tick_rate;
    return 0;
}
