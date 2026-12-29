//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// Plays the noise generator on a voice, with the volume of the sequence.
void vmNoiseOn(char voice) {
    struct SeqStruct* score = &_ss_score[_svm_cur.seq_sep_no & 0xFF][(_svm_cur.seq_sep_no >> 8) & 0xFF];
    unsigned vol_r;
    unsigned pan;
    unsigned left;
    unsigned right;
    u16 control;
    u16 voice_lo;
    u16 voice_hi;
    short i;
    int pad[2];

    left = score->voll * (0x3FFF / 127);
    left = left * _svm_cur.mvol / 127;
    left = left * _svm_cur.tone_vol / 127;
    vol_r = score->volr * (0x3FFF / 127);
    vol_r = vol_r * _svm_cur.mvol / 127;
    vol_r = vol_r * _svm_cur.tone_vol / 127;
    control = SPUR(spucnt);
    pan = _svm_cur.tone_pan;
    if (pan < 64) {
        right = vol_r * pan / 63;
    } else {
        left = left * (127 - pan) / 63;
        right = vol_r;
    }
    pan = _svm_cur.mpan;
    if (pan < 64) {
        right = right * pan / 63;
    } else {
        left = left * (127 - pan) / 63;
    }
    pan = _svm_cur.pan;
    if (pan < 64) {
        right = pan * right / 63;
    } else {
        left = left * (127 - pan) / 63;
    }
    if (_svm_stereo_mono == 1) {
        if (left < right) {
            left = right;
        } else {
            right = left;
        }
    }
    control = (control & 0xC0FF) | (((_svm_cur.note - _svm_cur.tone_center) & 0x3F) << 8);
    SPUW(spucnt, control);
    _svm_sreg_buf[voice].volume.left = left;
    _svm_sreg_buf[voice].volume.right = right;
    _svm_sreg_dirty[voice] |= 3;
    if (voice < 16) {
        voice_lo = 1 << voice;
        voice_hi = 0;
    } else {
        voice_lo = 0;
        voice_hi = 1 << (voice - 16);
    }
    _svm_voice[voice].unk04 = 10;
    for (i = 0; i < _SsVmMaxVoice; i++) {
        _svm_voice[i].unk1b &= 1;
    }
    _svm_voice[voice].unk1b = 2;
    _svm_okon1 |= voice_lo;
    _svm_okon2 |= voice_hi;
    _svm_okof1 &= ~_svm_okon1;
    _svm_okof2 &= ~_svm_okon2;
    if (_svm_cur.tone_mode & 4) {
        _svm_orev1 |= voice_lo;
        _svm_orev2 |= voice_hi;
    } else {
        _svm_orev1 &= ~voice_lo;
        _svm_orev2 &= ~voice_hi;
    }
    SPUW(noise_mode[0], voice_lo);
    SPUW(noise_mode[1], voice_hi);
}
