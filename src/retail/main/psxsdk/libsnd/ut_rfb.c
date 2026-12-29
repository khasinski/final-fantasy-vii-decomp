//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void SsUtSetReverbFeedback(short feedback) {
    _svm_rattr.mask = SPU_REV_FEEDBACK;
    _svm_rattr.feedback = feedback;
    SpuSetReverbModeParam(&_svm_rattr);
}
