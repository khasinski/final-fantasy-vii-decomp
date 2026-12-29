//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// Bends the pitch of a voice if it belongs to the program. The wheel rests at 64.
short _SsVmPBVoice(short voice, short seq_sep_no, short vab_id, short prog, int bend) {
    u16 note;
    u16 tone;
    u16 fine;
    int firstTone; // of the program
    short offset = bend - 64;

    if (_svm_voice[voice].seq_sep_no == seq_sep_no && _svm_voice[voice].vabId == vab_id &&
        _svm_voice[voice].prog == prog) {
        firstTone = _svm_cur.fake_program;
        firstTone <<= 4;
        tone = _svm_voice[voice].tone;
        tone += firstTone;
        note = _svm_voice[voice].note;
        if (offset > 0) {
            int scaled = offset * _svm_tn[tone].pbmax;

            note += scaled / 63;
            fine = scaled % 63 * 2;
        } else if (offset < 0) {
            int scaled = offset * _svm_tn[tone].pbmin;

            note = note + scaled / 64 - 1;
            fine = scaled % 64 * 2 + 127;
        } else {
            fine = 0;
        }
        _svm_cur.tone = _svm_voice[voice].tone;
        _svm_cur.voice = voice;
        _svm_sreg_buf[voice].pitch = note2pitch2(note, fine);
        _svm_sreg_dirty[voice] |= 4;
        return 1;
    }
    return 0;
}

int _SsVmPitchBend(short seq_sep_no, short vab_id, short prog, u16 bend) {
    short i;
    int count = 0;

    _SsVmVSetUp(vab_id, prog);
    _svm_cur.seq_sep_no = seq_sep_no;
    for (i = 0; i < _SsVmMaxVoice; i++) {
        count += _SsVmPBVoice(i, seq_sep_no, vab_id, prog, bend);
    }
    return count;
}
