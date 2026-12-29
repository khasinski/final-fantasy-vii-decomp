//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

short SsVabTransCompleted(short immediateFlag) {
    return SpuIsTransferCompleted(immediateFlag);
}
