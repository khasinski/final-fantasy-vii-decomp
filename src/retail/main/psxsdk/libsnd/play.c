//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsSndPlay(short seq_access_num, short seq_num) {
    _SsSeqPlay(seq_access_num, seq_num);
}
