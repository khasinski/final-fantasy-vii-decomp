//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// Data entry (control change 6): the value for the parameter the NRPN or RPN messages have selected
void _SsContDataEntry(short seq_access_num, short seq_num, unsigned char value) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    ProgAtr prog_atr;
    VagAtr vag_atr;
    u8 channel;
    int tone;
    u16 fine;
    int coarse;
    int cents;
    int semitones;

    channel = score->channel_idx;
    SsUtGetProgAtr(score->vab_id, score->programs[channel], &prog_atr);
    if (score->loop_pending == 1 && score->loop_active == 0) {
        score->loop_count = value;
        score->loop_pending = 0;
        score->loop_active = 1;
        score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
    } else if (score->rpn_count == 2) {
        if (score->rpn2 == 0) {
            for (tone = 0; tone < prog_atr.tones; tone++) {
                SsUtGetVagAtr(score->vab_id, score->programs[channel], (short)tone, &vag_atr);
                // Workaround: every term added to shift and center below is a multiple of 256, and both are bytes, so
                // tuning by RPN changes nothing and the compiler drops the additions. Only the registers show that
                // the terms were there: the exact formulas are a guess that gives the original allocation.
                coarse = value * 100 * 64;
                switch (score->rpn1) {
                case 0: // pitch bend range
                    cents = value & 0x7F;
                    vag_atr.pbmin = vag_atr.pbmax = cents;
                    break;
                case 1: // fine tuning
                    if (value > 64 && value < 128) {
                        fine = value * 100 / 8192 * 8192;
                    } else {
                        fine = 0;
                    }
                    semitones = value;
                    semitones <<= 8;
                    semitones += value * 512;
                    cents = value * 100 * 64;
                    cents += semitones;
                    vag_atr.shift += cents + fine;
                    break;
                case 2: // coarse tuning
                    semitones = value * 256;
                    semitones += coarse;
                    vag_atr.center += semitones;
                    break;
                }
                SsUtSetVagAtr(score->vab_id, score->programs[channel], (short)tone, &vag_atr);
            }
        }
        score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
        score->rpn_count = 0;
    } else if (score->nrpn_count == 2) {
        if (score->nrpn2 == 16) { // all the tones of the program
            for (tone = 0; tone < prog_atr.tones; tone++) {
                SsFCALL.ccentry[score->nrpn1](
                    score->vab_id, score->programs[channel], tone, vag_atr, score->nrpn1, value);
            }
        } else {
            SsFCALL.ccentry[score->nrpn1](
                score->vab_id, score->programs[channel], score->nrpn2, vag_atr, score->nrpn1, value);
        }
        score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
        score->nrpn_count = 0;
    } else {
        score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
    }
}
