//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsNoteOn(short seq_access_num, short seq_num, unsigned char note, unsigned char velocity) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    u8 channel = score->channel_idx;
    u8 pan = score->panpot[channel];
    u16 volume = velocity;

    if (score->voll != 0) {
        if (velocity != 0) {
            if (!((score->channel_mute >> channel) & 1)) {
                _SsVmKeyOn(seq_access_num | (seq_num << 8), score->vab_id, score->programs[channel], note, volume, pan);
            }
        } else {
            _SsVmKeyOff(seq_access_num | (seq_num << 8), score->vab_id, score->programs[channel], note);
        }
    }
}
