//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

void _SsSetControlChange(short seq_access_num, short seq_num, unsigned char number) {
    struct SeqStruct* score = &_ss_score[seq_access_num][seq_num];
    u8 value = *score->seq_ptr++;

    switch (number) {
    case 0:
        score->vab_id = value;
        score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
        break;
    case 6:
        SsFCALL.control[CC_DATAENTRY](seq_access_num, seq_num, value);
        break;
    case 7:
        SsFCALL.control[CC_MAINVOL](seq_access_num, seq_num, value);
        break;
    case 10:
        SsFCALL.control[CC_PANPOT](seq_access_num, seq_num, value);
        break;
    case 11:
        SsFCALL.control[CC_DAMPER](seq_access_num, seq_num, value);
        break;
    case 64:
        SsFCALL.control[CC_DAMPER](seq_access_num, seq_num, value);
        break;
    case 91:
        SsFCALL.control[CC_EXTERNAL](seq_access_num, seq_num, value);
        break;
    case 98:
        SsFCALL.control[CC_NRPN1](seq_access_num, seq_num, value);
        break;
    case 99:
        SsFCALL.control[CC_NRPN2](seq_access_num, seq_num, value);
        break;
    case 100:
        SsFCALL.control[CC_RPN1](seq_access_num, seq_num, value);
        break;
    case 101:
        SsFCALL.control[CC_RPN2](seq_access_num, seq_num, value);
        break;
    case 121:
        SsFCALL.control[CC_RESETALL](seq_access_num, seq_num);
        break;
    default:
        score->delta_value = _SsReadDeltaValue(seq_access_num, seq_num);
        break;
    }
}
