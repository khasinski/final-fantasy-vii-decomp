//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// Sets the volume of a program in the sequence, and of its voices.
int _SsVmSetVol(short seq_sep_no, short vab_id, short prog, u16 vol, u16 pan) {
    struct SeqStruct* score = &_ss_score[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    int reg;
    unsigned level; // of the pan: 0 left, 64 center, 127 right
    int count = 0;
    short i;
    unsigned left;
    unsigned right;
    unsigned volL;
    unsigned volR;
    int master;
    int voiceVol;
    int toneIdx;

    _SsVmVSetUp(vab_id, prog);
    _svm_cur.seq_sep_no = seq_sep_no;
    if (pan == 0) {
        pan = 1;
    }
    if (vol == 0) {
        vol = 1;
    }
    for (i = 0; i < _SsVmMaxVoice; i++) {
        if (_svm_voice[i].seq_sep_no == seq_sep_no && _svm_voice[i].prog == prog &&
            _svm_voice[i].vabId == vab_id) {
            if (score->vol[score->channel_idx] != vol) {
                if (score->vol[score->channel_idx] == 0) {
                    score->vol[score->channel_idx] = 1;
                }
            }
            voiceVol = _svm_voice[i].voll1 * vol / 127;
            master = _svm_vh->mvol * 16383;
            volL = voiceVol * master / 16129;
            toneIdx = _svm_voice[i].fake_program * 16 + _svm_voice[i].tone;
            volR = volL * _svm_pg[prog].mvol * _svm_tn[toneIdx].vol / 16129;
            volL = volR * score->voll / 127;
            volR = volR * score->volr / 127;
            if (_svm_tn[toneIdx].pan < 64) {
                right = volR * _svm_tn[toneIdx].pan / 63;
                left = volL;
            } else {
                left = volL * (127 - _svm_tn[toneIdx].pan) / 63;
                right = volR;
            }
            level = _svm_pg[_svm_voice[i].prog].mpan;
            if (level < 64) {
                right = right * level / 63;
            } else {
                left = left * (127 - level) / 63;
            }
            // Workaround: both arms are equal. The registers of the original need two uses of pan and one more of the
            // voice at this place, as after a test whose arms compile to the same code. The test itself is a guess.
            if (_svm_voice[i].vabId) {
                level = (u8)pan;
            } else {
                level = (u8)pan;
            }
            if (level < 64) {
                right = right * level / 63;
            } else {
                left = left * (127 - level) / 63;
            }
            if (_svm_stereo_mono == 1) {
                if (left < right) {
                    left = right;
                } else {
                    right = left;
                }
            }
            left = left * left / 16383;
            right = right * right / 16383;
            reg = i * 8;
            ((short*)_svm_sreg_buf)[reg + 0] = left;
            ((short*)_svm_sreg_buf)[reg + 1] = right;
            _svm_sreg_dirty[i] |= 3;
            count++;
        }
    }
    return count;
}
