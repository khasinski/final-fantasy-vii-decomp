//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// Lists the tones of the current program whose range has the note, and their samples.
u8 _SsVmSelectToneList(u8* tones, u8* vags) {
    u8 count = 0;
    u8 i;

    for (i = 0; i < _svm_cur.prog_tones; i++) {
        if (_svm_tn[_svm_cur.fake_program * 16 + i].min <= _svm_cur.note &&
            _svm_tn[_svm_cur.fake_program * 16 + i].max >= _svm_cur.note) {
            vags[count] = _svm_tn[_svm_cur.fake_program * 16 + i].vag;
            tones[count++] = i;
        }
    }
    return count;
}
