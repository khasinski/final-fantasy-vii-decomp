//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
//! SAMPLER: PSYQ=3.3
#include "libspu_private.h"

static inline void copyReverbEntry(char* dst, char* src, size_t size) {
    while (size--) {
        *dst++ = *src++;
    }
}

long SpuSetReverbModeParam(SpuReverbAttr* attr) {
    struct rev_param_entry entry;
    u32 mode;
    u16 cnt;
#ifdef VERSION_SAMPLER // the older library does not clear wasEnabled
    int wasEnabled;
    int clearWorkArea = 0;
    int setMode = 0;
    int setDelay = 0;
#else
    int wasEnabled = 0;
    int setMode = 0;
    int setDelay = 0;
    int clearWorkArea = 0;
#endif
    int setFeedback = 0;
    u32 mask = attr->mask;
    int setAll = attr->mask == 0;

    entry.flags = 0;
    if (setAll || mask & SPU_REV_MODE) {
        mode = attr->mode;
        if (attr->mode & SPU_REV_MODE_CLEAR_WA) {
            mode &= ~SPU_REV_MODE_CLEAR_WA;
            clearWorkArea = 1;
        }
        if (mode >= SPU_REV_MODE_MAX ||
            _SpuIsInAllocateArea_(_spu_rev_startaddr[mode])) {
            return -1;
        }
        setMode = 1;
        _spu_rev_attr.mode = mode;
        _spu_rev_offsetaddr = _spu_rev_startaddr[_spu_rev_attr.mode];
        copyReverbEntry(
            (char*)&entry, (char*)&_spu_rev_param[_spu_rev_attr.mode],
            sizeof(struct rev_param_entry));
        switch (_spu_rev_attr.mode) {
        case SPU_REV_MODE_ECHO:
            _spu_rev_attr.feedback = 0x7F;
            _spu_rev_attr.delay = 0x7F;
            break;
        case SPU_REV_MODE_DELAY:
            _spu_rev_attr.feedback = 0;
            _spu_rev_attr.delay = 0x7F;
            break;
        default:
            _spu_rev_attr.feedback = 0;
            _spu_rev_attr.delay = 0;
            break;
        }
    }
    if (setAll || mask & SPU_REV_DELAYTIME) {
        switch (_spu_rev_attr.mode) {
        case SPU_REV_MODE_ECHO:
        case SPU_REV_MODE_DELAY:
            setDelay = 1;
            if (!setMode) {
                copyReverbEntry(
                    (char*)&entry, (char*)&_spu_rev_param[_spu_rev_attr.mode],
                    sizeof(struct rev_param_entry));
                entry.flags = SPU_REV_ATTR_MLSAME | SPU_REV_ATTR_MRSAME |
                              SPU_REV_ATTR_MLCOMB1 | SPU_REV_ATTR_DLSAME |
                              SPU_REV_ATTR_MLAPF1 | SPU_REV_ATTR_MRAPF1;
            }
            _spu_rev_attr.delay = attr->delay;
            entry.mLSAME = ((_spu_rev_attr.delay << 13) / 0x7F) - entry.dAPF1;
            entry.mRSAME = ((_spu_rev_attr.delay << 12) / 0x7F) - entry.dAPF2;
            entry.mLCOMB1 =
                ((_spu_rev_attr.delay << 12) / 0x7F) + entry.mRCOMB1;
            entry.dLSAME = ((_spu_rev_attr.delay << 12) / 0x7F) + entry.dRSAME;
            entry.mLAPF1 = ((_spu_rev_attr.delay << 12) / 0x7F) + entry.mLAPF2;
            entry.mRAPF1 = ((_spu_rev_attr.delay << 12) / 0x7F) + entry.mRAPF2;
            break;
#ifndef RETAIL_GUIDE // the library of the Guide leaves the value
        default:
            _spu_rev_attr.delay = 0;
            break;
#endif
        }
    }
    if (setAll || mask & SPU_REV_FEEDBACK) {
        switch (_spu_rev_attr.mode) {
        case SPU_REV_MODE_ECHO:
        case SPU_REV_MODE_DELAY:
            setFeedback = 1;
            if (!setMode) {
                if (!setDelay) {
                    copyReverbEntry((char*)&entry,
                                    (char*)&_spu_rev_param[_spu_rev_attr.mode],
                                    sizeof(struct rev_param_entry));
                    entry.flags = SPU_REV_ATTR_VWALL;
                } else {
                    entry.flags |= SPU_REV_ATTR_VWALL;
                }
            }
            _spu_rev_attr.feedback = attr->feedback;
            entry.vWALL = (_spu_rev_attr.feedback * 0x8100) / 0x7F;
            break;
#ifndef RETAIL_GUIDE // the library of the Guide leaves the value
        default:
            _spu_rev_attr.feedback = 0;
            break;
#endif
        }
    }
    if (setMode) {
        wasEnabled = (SPUR(spucnt) >> 7) & 1;
        if (wasEnabled) {
            cnt = SPUR(spucnt);
            cnt &= ~0x80;
            SPUW(spucnt, cnt);
        }
    }
    if (!setMode) {
        if (setAll || mask & SPU_REV_DEPTHL) {
            SPUW(rev_vol.left, attr->depth.left);
            _spu_rev_attr.depth.left = attr->depth.left;
        }
        if (setAll || mask & SPU_REV_DEPTHR) {
            SPUW(rev_vol.right, attr->depth.right);
            _spu_rev_attr.depth.right = attr->depth.right;
        }
    } else {
        SPUW(rev_vol.left, 0);
        SPUW(rev_vol.right, 0);
        _spu_rev_attr.depth.left = 0;
        _spu_rev_attr.depth.right = 0;
    }
    if (setMode || setDelay || setFeedback) {
        _spu_setReverbAttr(&entry);
    }
    if (clearWorkArea) {
        SpuClearReverbWorkArea(_spu_rev_attr.mode);
    }
    if (setMode) {
        _spu_FsetRXX(SPU_RXX_REV_WA_START_ADDR, _spu_rev_offsetaddr, 0);
        if (wasEnabled) {
            cnt = SPUR(spucnt);
            cnt |= 0x80;
            SPUW(spucnt, cnt);
        }
    }
    return 0;
}

void _spu_setReverbAttr(struct rev_param_entry* attr) {
    u32 mask = attr->flags;
    int setAll = attr->flags == 0;

    if (setAll || mask & SPU_REV_ATTR_DAPF1)
        SPUW(dAPF1, attr->dAPF1);
    if (setAll || mask & SPU_REV_ATTR_DAPF2)
        SPUW(dAPF2, attr->dAPF2);
    if (setAll || mask & SPU_REV_ATTR_VIIR)
        SPUW(vIIR, attr->vIIR);
    if (setAll || mask & SPU_REV_ATTR_VCOMB1)
        SPUW(vCOMB1, attr->vCOMB1);
    if (setAll || mask & SPU_REV_ATTR_VCOMB2)
        SPUW(vCOMB2, attr->vCOMB2);
    if (setAll || mask & SPU_REV_ATTR_VCOMB3)
        SPUW(vCOMB3, attr->vCOMB3);
    if (setAll || mask & SPU_REV_ATTR_VCOMB4)
        SPUW(vCOMB4, attr->vCOMB4);
    if (setAll || mask & SPU_REV_ATTR_VWALL)
        SPUW(vWALL, attr->vWALL);
    if (setAll || mask & SPU_REV_ATTR_VAPF1)
        SPUW(vAPF1, attr->vAPF1);
    if (setAll || mask & SPU_REV_ATTR_VAPF2)
        SPUW(vAPF2, attr->vAPF2);
    if (setAll || mask & SPU_REV_ATTR_MLSAME)
        SPUW(mLSAME, attr->mLSAME);
    if (setAll || mask & SPU_REV_ATTR_MRSAME)
        SPUW(mRSAME, attr->mRSAME);
    if (setAll || mask & SPU_REV_ATTR_MLCOMB1)
        SPUW(mLCOMB1, attr->mLCOMB1);
    if (setAll || mask & SPU_REV_ATTR_MRCOMB1)
        SPUW(mRCOMB1, attr->mRCOMB1);
    if (setAll || mask & SPU_REV_ATTR_MLCOMB2)
        SPUW(mLCOMB2, attr->mLCOMB2);
    if (setAll || mask & SPU_REV_ATTR_MRCOMB2)
        SPUW(mRCOMB2, attr->mRCOMB2);
    if (setAll || mask & SPU_REV_ATTR_DLSAME)
        SPUW(dLSAME, attr->dLSAME);
    if (setAll || mask & SPU_REV_ATTR_DRSAME)
        SPUW(dRSAME, attr->dRSAME);
    if (setAll || mask & SPU_REV_ATTR_MLDIFF)
        SPUW(mLDIFF, attr->mLDIFF);
    if (setAll || mask & SPU_REV_ATTR_MRDIFF)
        SPUW(mRDIFF, attr->mRDIFF);
    if (setAll || mask & SPU_REV_ATTR_MLCOMB3)
        SPUW(mLCOMB3, attr->mLCOMB3);
    if (setAll || mask & SPU_REV_ATTR_MRCOMB3)
        SPUW(mRCOMB3, attr->mRCOMB3);
    if (setAll || mask & SPU_REV_ATTR_MLCOMB4)
        SPUW(mLCOMB4, attr->mLCOMB4);
    if (setAll || mask & SPU_REV_ATTR_MRCOMB4)
        SPUW(mRCOMB4, attr->mRCOMB4);
    if (setAll || mask & SPU_REV_ATTR_DLDIFF)
        SPUW(dLDIFF, attr->dLDIFF);
    if (setAll || mask & SPU_REV_ATTR_DRDIFF)
        SPUW(dRDIFF, attr->dRDIFF);
    if (setAll || mask & SPU_REV_ATTR_MLAPF1)
        SPUW(mLAPF1, attr->mLAPF1);
    if (setAll || mask & SPU_REV_ATTR_MRAPF1)
        SPUW(mRAPF1, attr->mRAPF1);
    if (setAll || mask & SPU_REV_ATTR_MLAPF2)
        SPUW(mLAPF2, attr->mLAPF2);
    if (setAll || mask & SPU_REV_ATTR_MRAPF2)
        SPUW(mRAPF2, attr->mRAPF2);
    if (setAll || mask & SPU_REV_ATTR_VLIN)
        SPUW(vLIN, attr->vLIN);
    if (setAll || mask & SPU_REV_ATTR_VRIN)
        SPUW(vRIN, attr->vRIN);
}
