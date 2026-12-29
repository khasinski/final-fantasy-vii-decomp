//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsGetSeqData(short seq_access_num, short seq_num);

// Plays the events of one tick. A rate of zero or less than a tick is counted in tick_wait.
void _SsSeqPlay(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    int delta = score->delta_value - score->tick_rate;
    int time;

    if (delta > 0) {
        if (score->tick_wait > 0) {
            score->tick_wait--;
        } else if (score->tick_wait == 0) {
            score->tick_wait = score->tick_rate;
            score->delta_value--;
        } else {
            score->delta_value = delta;
        }
    } else if (score->tick_rate >= score->delta_value) {
        time = score->delta_value;
        do {
            do {
                _SsGetSeqData(seq_access_num, seq_num);
            } while (score->delta_value == 0);
            time += score->delta_value;
        } while (time < score->tick_rate);
        score->delta_value = time - score->tick_rate;
    }
}

// The end of the track: repeats it or goes to the next sequence.
void _SsSeqGetEof(short seq_access_num, short seq_num, unsigned char event) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];

    score->loops_done++;
    if (score->l_count == 0) {
        score->elapsed = 0;
        score->loop_pending = 0;
        score->delta_value = 0;
        score->seq_ptr = score->read_pos;
    } else if (score->loops_done < score->l_count) {
        score->elapsed = 0;
        score->loop_pending = 0;
        score->delta_value = 0;
        score->seq_ptr = score->read_pos;
        score->loop_pos = score->read_pos;
    } else {
        _ss_score[seq_access_num][seq_num].flags &= ~1;
        _ss_score[seq_access_num][seq_num].flags &= ~8;
        _ss_score[seq_access_num][seq_num].flags &= ~2;
        _ss_score[seq_access_num][seq_num].flags |= 0x200;
        _ss_score[seq_access_num][seq_num].flags |= 4;
        score->play_mode = 0;
        score->loop_pos = score->read_pos;
        if (score->next_sep != 0xFF) {
            score->play_mode = 0;
            _SsSndNextSep(score->next_sep, score->next_seq);
            _SsVmSeqKeyOff(seq_access_num | (seq_num << 8));
        }
        _SsVmSeqKeyOff(seq_access_num | (seq_num << 8));
        score->delta_value = score->tick_rate;
    }
}

// Handles one MIDI event. One without a status byte repeats the kind of the last.
void _SsGetSeqData(short seq_access_num, short seq_num) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    u8 data = *score->seq_ptr++;
    u8 value;
    u8 note;

    if (data & 0x80) {
        score->channel_idx = data & 0xF;
        switch (data & 0xF0) {
        case 0x90:
            score->running_status = 0x90;
            note = *score->seq_ptr++;
            value = *score->seq_ptr++;
            score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
            SsFCALL.noteon(seq_access_num, seq_num, note, value);
            break;
        case 0xB0:
            score->running_status = 0xB0;
            SsFCALL.control[CC_NUMBER](seq_access_num, seq_num, *score->seq_ptr++);
            break;
        case 0xC0:
            score->running_status = 0xC0;
            SsFCALL.programchange(seq_access_num, seq_num, *score->seq_ptr++);
            break;
        case 0xE0:
            score->running_status = 0xE0;
            score->seq_ptr++;
            SsFCALL.pitchbend(seq_access_num, seq_num);
            break;
        case 0xF0:
            score->running_status = 0xFF;
            score->channel_idx = data & 0xF;
            data = *score->seq_ptr++;
            if (data == 0x2F) {
                _SsSeqGetEof(seq_access_num, seq_num, data);
            } else {
                SsFCALL.metaevent(seq_access_num, seq_num, data);
            }
            break;
        }
    } else {
        switch (score->running_status) {
        case 0x90:
            value = *score->seq_ptr++;
            score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
            SsFCALL.noteon(seq_access_num, seq_num, data, value);
            break;
        case 0xB0:
            SsFCALL.control[CC_NUMBER](seq_access_num, seq_num, data);
            break;
        case 0xC0:
            SsFCALL.programchange(seq_access_num, seq_num, data);
            break;
        case 0xE0:
            SsFCALL.pitchbend(seq_access_num, seq_num);
            break;
        case 0xFF:
            if (data == 0x2F) {
                _SsSeqGetEof(seq_access_num, seq_num, data);
            } else {
                SsFCALL.metaevent(seq_access_num, seq_num, data);
            }
            break;
        }
    }
}
