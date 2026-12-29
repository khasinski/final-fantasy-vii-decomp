//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// MIDI control change handlers. Each one ends by reading the time to the next event.

void _SsContMainVol(short seq_access_num, short seq_num, unsigned char value) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    u8 channel = score->channel_idx;

    _SsVmSetVol(seq_access_num | (seq_num << 8), score->vab_id, score->programs[channel], value,
                score->panpot[channel]);
    score->vol[channel] = value;
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}

void _SsContPanpot(short seq_access_num, short seq_num, unsigned char value) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    u8 channel = score->channel_idx;

    _SsVmSetVol(seq_access_num | (seq_num << 8), score->vab_id, score->programs[channel], score->vol[channel], value);
    score->panpot[channel] = value;
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}

void _SsContDamper(short seq_access_num, short seq_num, unsigned char value) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    if (value < 64) {
        _SsVmDamperOff();
    } else {
        _SsVmDamperOn();
    }
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}

void _SsContExternal(short seq_access_num, short seq_num, unsigned char value) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    SsUtSetReverbDepth(value, value);
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}

void _SsContNrpn1(short seq_access_num, short seq_num, unsigned char value) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    if (score->loop_pending == 1 && score->loop_active == 0) {
        score->loop_count = value;
        score->loop_pending = 0;
        score->loop_active = 1;
    } else if (score->nrpn2 != 30 && score->nrpn2 != 20) {
        score->nrpn1 = value;
        score->loop_pending = 0;
        score->nrpn_count++;
    }
    if (score->nrpn2 == 40) {
        if (_SsMarkCallback[seq_access_num][seq_num] != NULL) {
            _SsMarkCallback[seq_access_num][seq_num](seq_access_num, seq_num, value);
        }
    }
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}

void _SsContNrpn2(short seq_access_num, short seq_num, unsigned char value) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    switch (value) {
    case 20: // Start of a loop
        score->nrpn2 = value;
        score->loop_pending = 1;
        score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
        score->loop_pos = score->seq_ptr;
        break;
    case 30: // End of a loop, 127 repeats it forever
        score->nrpn2 = value;
        if (score->loop_count == 0) {
            score->loop_active = 0;
            score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
        } else if (score->loop_count < 127) {
            score->loop_count--;
            score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
            if (score->loop_count != 0) {
                score->seq_ptr = score->loop_pos;
            } else {
                score->loop_active = 0;
            }
        } else {
            _SsReadDeltaValue(seq_access_num, seq_num);
            score->delta_value = 0;
            score->seq_ptr = score->loop_pos;
        }
        break;
    default:
        score->nrpn2 = value;
        score->nrpn_count++;
        score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
        break;
    }
}

void _SsContRpn1(short seq_access_num, short seq_num, unsigned char value) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    score->rpn1 = value;
    score->rpn_count++;
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}

void _SsContRpn2(short seq_access_num, short seq_num, unsigned char value) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    score->rpn2 = value;
    score->rpn_count++;
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}

void _SsContResetAll(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    SsUtReverbOff();
    _SsVmDamperOff();
    score->programs[score->channel_idx] = score->channel_idx;
    score->rpn1 = 0;
    score->rpn2 = 0;
    score->vol[score->channel_idx] = 127;
    score->panpot[score->channel_idx] = 64;
    score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
}
