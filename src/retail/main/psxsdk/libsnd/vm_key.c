//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

u8 _SsVmSelectToneList(u8* tones, u8* vags);

// Starts a voice for every tone of the program that has the note, returns their bits.
int _SsVmKeyOn(short seq_sep_no, short vab_id, short prog, u16 note, u16 vol, u16 pan) {
    u8 vags[128];
    u8 tones[128];
    struct SeqStruct* score = &_ss_score[seq_sep_no & 0xFF][(seq_sep_no & 0xFF00) >> 8];
    int voices = 0;
    u8 count;
    u8 i;

    if (_SsVmVSetUp(vab_id, prog) != 0) {
        return -1;
    }
    _svm_cur.seq_sep_no = seq_sep_no;
    _svm_cur.note = note;
    _svm_cur.fine = 0;
    if (seq_sep_no == SE_SEQ) {
        _svm_cur.volume = vol;
    } else {
        _svm_cur.volume = vol * score->vol[score->channel_idx] / 127;
    }
    _svm_cur.pan = pan;
    _svm_cur.mvol = _svm_pg[prog].mvol;
    _svm_cur.mpan = _svm_pg[prog].mpan;
    _svm_cur.prog_tones = _svm_pg[prog].tones;
    if (_svm_cur.fake_program >= _svm_vh->ps) {
        return -1;
    }
    if (vol == 0) {
        voices = _SsVmKeyOff(seq_sep_no, vab_id, prog, note);
    } else {
        count = _SsVmSelectToneList(tones, vags);
        for (i = 0; i < count; i++) {
            _svm_cur.tone_vag_idx = vags[i];
            _svm_cur.tone = tones[i];
            _svm_cur.tone_prior = _svm_tn[_svm_cur.fake_program * 16 + _svm_cur.tone].prior;
            _svm_cur.tone_vol = _svm_tn[_svm_cur.fake_program * 16 + _svm_cur.tone].vol;
            _svm_cur.tone_pan = _svm_tn[_svm_cur.fake_program * 16 + _svm_cur.tone].pan;
            _svm_cur.tone_center = _svm_tn[_svm_cur.fake_program * 16 + _svm_cur.tone].center;
            _svm_cur.tone_shift = _svm_tn[_svm_cur.fake_program * 16 + _svm_cur.tone].shift;
            _svm_cur.tone_mode = _svm_tn[_svm_cur.fake_program * 16 + _svm_cur.tone].mode;
            _svm_cur.tone_min = _svm_tn[_svm_cur.fake_program * 16 + _svm_cur.tone].min;
            _svm_cur.tone_max = _svm_tn[_svm_cur.fake_program * 16 + _svm_cur.tone].max;
            _svm_cur.voice = _SsVmAlloc(0);
            if (_svm_cur.voice < _SsVmMaxVoice) {
                _svm_voice[_svm_cur.voice].unk1b = 1;
                _svm_voice[_svm_cur.voice].unk2 = 0;
                _svm_voice[_svm_cur.voice].seq_sep_no = seq_sep_no;
                _svm_voice[_svm_cur.voice].vabId = _svm_cur.vabId;
                _svm_voice[_svm_cur.voice].fake_program = _svm_cur.fake_program;
                _svm_voice[_svm_cur.voice].prog = prog;
                if (seq_sep_no != SE_SEQ) {
                    _svm_voice[_svm_cur.voice].voll1 = vol;
                }
                _svm_voice[_svm_cur.voice].pan = pan;
                _svm_voice[_svm_cur.voice].tone = _svm_cur.tone;
                _svm_voice[_svm_cur.voice].note = note;
                _svm_voice[_svm_cur.voice].priority = _svm_cur.tone_prior;
                _svm_voice[_svm_cur.voice].vag_idx = _svm_cur.tone_vag_idx;
                _SsVmDoAllocate();
                if (_svm_cur.tone_vag_idx == 0xFF) {
                    vmNoiseOn(_svm_cur.voice);
                } else {
                    _SsVmKeyOnNow(count, note2pitch());
                }
                voices |= 1 << _svm_cur.voice;
            } else {
                voices = -1;
            }
        }
    }
    return voices;
}

int _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, u16 note) {
    u8 i;
    int count = 0;

    for (i = 0; i < _SsVmMaxVoice; i++) {
        if (_svm_voice[i].note == note && _svm_voice[i].prog == prog && _svm_voice[i].seq_sep_no == seq_sep_no &&
            _svm_voice[i].vabId == vab_id) {
            if (_svm_voice[i].vag_idx == 0xFF) {
                vmNoiseOff(i);
            } else {
                _svm_cur.voice = i;
                _SsVmKeyOffNow(0);
            }
            count++;
        }
    }
    return count;
}

// Plays a sound effect, the two volumes are turned into a volume and a pan.
int _SsVmSeKeyOn(short vab_id, short prog, u16 note, u16 fine, u16 voll, u16 volr) {
    u16 vol;
    u16 pan;

    if (voll == volr) {
        pan = 64;
        vol = voll;
    } else if (volr < voll) {
        vol = voll;
        pan = volr * 64 / voll;
    } else {
        vol = volr;
        pan = 127 - voll * 64 / volr;
    }
    return _SsVmKeyOn(SE_SEQ, vab_id, prog, note, vol, pan);
}

int _SsVmSeKeyOff(short vab_id, short prog, u16 note) { return _SsVmKeyOff(SE_SEQ, vab_id, prog, note); }

void KeyOnCheck(void) {}
