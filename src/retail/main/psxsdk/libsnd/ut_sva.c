//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

short SsUtSetVagAtr(short vabId, short progNum, short toneNum, VagAtr* vagAtr) {
    short tone;

    if (_svm_vab_used[vabId] == 1) {
    _SsVmVSetUp(vabId, progNum);
    tone = toneNum + _svm_cur.fake_program * 16;
    _svm_tn[tone].prior = vagAtr->prior;
    _svm_tn[tone].mode = vagAtr->mode;
    _svm_tn[tone].vol = vagAtr->vol;
    _svm_tn[tone].pan = vagAtr->pan;
    _svm_tn[tone].center = vagAtr->center;
    _svm_tn[tone].shift = vagAtr->shift;
    _svm_tn[tone].max = vagAtr->max;
    _svm_tn[tone].min = vagAtr->min;
    _svm_tn[tone].vibW = vagAtr->vibW;
    _svm_tn[tone].vibT = vagAtr->vibT;
    _svm_tn[tone].porW = vagAtr->porW;
    _svm_tn[tone].porT = vagAtr->porT;
    _svm_tn[tone].pbmin = vagAtr->pbmin;
    _svm_tn[tone].pbmax = vagAtr->pbmax;
    _svm_tn[tone].adsr1 = vagAtr->adsr1;
    _svm_tn[tone].adsr2 = vagAtr->adsr2;
    _svm_tn[tone].prog = vagAtr->prog;
    _svm_tn[tone].vag = vagAtr->vag;
    return 0;
    }
    return -1;
}
