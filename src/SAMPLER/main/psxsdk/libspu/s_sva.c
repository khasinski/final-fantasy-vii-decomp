//! PSYQ=3.3
#include "../../../../retail/main/psxsdk/libspu/libspu_private.h"

u16 _spu_note2pitch(u16 center, u16 centerFine, u16 note, u16 fine);
int _SpuSetVoiceAttr(SpuVoiceAttr* attr, int first, int last, int noWait);

void SpuSetVoiceAttr(SpuVoiceAttr* attr) {
    _SpuSetVoiceAttr(attr, 0, NUM_VOICES - 1, 0);
}

int _SpuSetVoiceAttr(SpuVoiceAttr* attr, int first, int last, int noWait) {
    int i, reg;
    u32 mask = attr->mask;
    int all = !mask; // A zero mask also selects all envelope and volume modes.
    u16 value, mode;
    u32 bits;
    u16 left, right;
    u16 center, note;

    if (first < 0) {
        first = 0;
    }
    if (first >= NUM_VOICES) {
        return -3;
    }
    if (last >= NUM_VOICES) {
        last = NUM_VOICES - 1;
    }
    if (last < 0 || last < first) {
        return -3;
    }
    last++;
    for (i = first; i < last; i++) {
        if (attr->voice & (1 << i)) {
            reg = i * 8;
            if (all || (mask & SPU_VOICE_PITCH)) {
                SPUW_RAW(reg + 2, attr->pitch);
            }
            if (all || (mask & SPU_VOICE_SAMPLE_NOTE)) {
                _spu_voice_centerNote[i] = attr->sample_note;
            }
            if (all || (mask & SPU_VOICE_NOTE)) {
                center = _spu_voice_centerNote[i];
                note = attr->note;
                SPUW_RAW(reg + 2, _spu_note2pitch(center >> 8, center & 0xFF, note >> 8, note & 0xFF));
            }
            if (all || (mask & SPU_VOICE_WDSA)) {
                _spu_FsetRXXa(reg + 3, attr->addr);
            }
            if (all || (mask & SPU_VOICE_ADSR_AR)) {
                if (all || (mask & SPU_VOICE_ADSR_AMODE)) {
                    switch (attr->a_mode) {
                    case SPU_VOICE_LINEARIncN:
                        mode = 0;
                        break;
                    case SPU_VOICE_EXPIncN:
                        mode = 0x80;
                        break;
                    default:
                        mode = 0;
                        break;
                    }
                } else {
                    mode = 0;
                }
                if (attr->ar > 127) {
                    value = 127;
                } else {
                    value = attr->ar;
                }
                bits = SPUR_RAW(reg + 4) & 0x00FF;
                SPUW_RAW(reg + 4, bits | ((value | mode) << 8));
            }
            if (all || (mask & SPU_VOICE_ADSR_DR)) {
                if (attr->dr > 15) {
                    value = 15;
                } else {
                    value = attr->dr;
                }
                bits = SPUR_RAW(reg + 4) & 0xFF0F;
                SPUW_RAW(reg + 4, bits | (value << 4));
            }
            if (all || (mask & SPU_VOICE_ADSR_SL)) {
                if (attr->sl > 15) {
                    value = 15;
                } else {
                    value = attr->sl;
                }
                SPUW_RAW(reg + 4, value | (SPUR_RAW(reg + 4) & 0xFFF0));
            }
            if (all || (mask & SPU_VOICE_ADSR_SR)) {
                if (all || (mask & SPU_VOICE_ADSR_SMODE)) {
                    switch (attr->s_mode) {
                    case SPU_VOICE_LINEARIncN:
                        mode = 0;
                        break;
                    case SPU_VOICE_LINEARDecN:
                        mode = 0x100;
                        break;
                    case SPU_VOICE_EXPIncN:
                        mode = 0x200;
                        break;
                    case SPU_VOICE_EXPDec:
                        mode = 0x300;
                        break;
                    default:
                        mode = 0x100;
                        break;
                    }
                } else {
                    mode = 0;
                }
                if (attr->sr > 127) {
                    value = 127;
                } else {
                    value = attr->sr;
                }
                bits = SPUR_RAW(reg + 5) & 0x003F;
                SPUW_RAW(reg + 5, bits | ((value | mode) << 6));
            }
            if (all || (mask & SPU_VOICE_ADSR_RR)) {
                if (all || (mask & SPU_VOICE_ADSR_RMODE)) {
                    switch (attr->r_mode) {
                    case SPU_VOICE_LINEARDecN:
                        mode = 0;
                        break;
                    case SPU_VOICE_EXPDec:
                        mode = 0x20;
                        break;
                    default:
                        mode = 0;
                        break;
                    }
                } else {
                    mode = 0;
                }
                if (attr->rr > 31) {
                    value = 31;
                } else {
                    value = attr->rr;
                }
                bits = SPUR_RAW(reg + 5) & 0xFFC0;
                SPUW_RAW(reg + 5, bits | (value | mode));
            }
            if (all || (mask & SPU_VOICE_ADSR_ADSR1)) {
                SPUW_RAW(reg + 4, attr->adsr1);
            }
            if (all || (mask & SPU_VOICE_ADSR_ADSR2)) {
                SPUW_RAW(reg + 5, attr->adsr2);
            }
            if (all || (mask & SPU_VOICE_LSAX)) {
                _spu_FsetRXXa(reg + 7, attr->loop_addr);
            }
            if (all || (mask & SPU_VOICE_VOLL)) {
                if (all || (mask & SPU_VOICE_VOLMODEL)) {
                    switch (attr->volmode.left) {
                    case SPU_VOICE_LINEARIncN:
                        mode = SPU_VOL_MODE_LINEARIncN;
                        break;
                    case SPU_VOICE_LINEARIncR:
                        mode = SPU_VOL_MODE_LINEARIncR;
                        break;
                    case SPU_VOICE_LINEARDecN:
                        mode = SPU_VOL_MODE_LINEARDecN;
                        break;
                    case SPU_VOICE_LINEARDecR:
                        mode = SPU_VOL_MODE_LINEARDecR;
                        break;
                    case SPU_VOICE_EXPIncN:
                        mode = SPU_VOL_MODE_EXPIncN;
                        break;
                    case SPU_VOICE_EXPIncR:
                        mode = SPU_VOL_MODE_EXPIncR;
                        break;
                    case SPU_VOICE_EXPDec:
                        mode = SPU_VOL_MODE_EXPDec;
                        break;
                    case SPU_VOICE_DIRECT:
                    default:
                        left = attr->volume.left;
                        mode = SPU_VOL_MODE_DIRECT;
                        break;
                    }
                } else {
                    left = attr->volume.left;
                    mode = SPU_VOL_MODE_DIRECT;
                }
                if (mode) {
                    if (attr->volume.left > 127) {
                        left = 127;
                    } else if (attr->volume.left < 0) {
                        left = 0;
                    } else {
                        left = attr->volume.left;
                    }
                }
                value = left & 0x7FFF;
                SPUW_RAW(reg + 0, value | mode);
            }
            if (all || (mask & SPU_VOICE_VOLR)) {
                if (all || (mask & SPU_VOICE_VOLMODER)) {
                    switch (attr->volmode.right) {
                    case SPU_VOICE_LINEARIncN:
                        mode = SPU_VOL_MODE_LINEARIncN;
                        break;
                    case SPU_VOICE_LINEARIncR:
                        mode = SPU_VOL_MODE_LINEARIncR;
                        break;
                    case SPU_VOICE_LINEARDecN:
                        mode = SPU_VOL_MODE_LINEARDecN;
                        break;
                    case SPU_VOICE_LINEARDecR:
                        mode = SPU_VOL_MODE_LINEARDecR;
                        break;
                    case SPU_VOICE_EXPIncN:
                        mode = SPU_VOL_MODE_EXPIncN;
                        break;
                    case SPU_VOICE_EXPIncR:
                        mode = SPU_VOL_MODE_EXPIncR;
                        break;
                    case SPU_VOICE_EXPDec:
                        mode = SPU_VOL_MODE_EXPDec;
                        break;
                    case SPU_VOICE_DIRECT:
                    default:
                        right = attr->volume.right;
                        mode = SPU_VOL_MODE_DIRECT;
                        break;
                    }
                } else {
                    right = attr->volume.right;
                    mode = SPU_VOL_MODE_DIRECT;
                }
                if (mode) {
                    if (attr->volume.right > 127) {
                        right = 127;
                    } else if (attr->volume.right < 0) {
                        right = 0;
                    } else {
                        right = attr->volume.right;
                    }
                }
                value = right & 0x7FFF;
                SPUW_RAW(reg + 1, value | mode);
            }
        }
    }
    if (!noWait) {
        wait_for_register();
    }
    return 0;
}
