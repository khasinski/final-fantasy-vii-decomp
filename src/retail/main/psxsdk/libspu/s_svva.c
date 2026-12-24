//! PSYQ=3.5
#include "libspu_private.h"

void SpuSetVoiceVolumeAttr(int vNum, short volL, short volR, short volModeL, short volModeR) {
    u16 modeL;
    u16 modeR;
    short volumeR;

    volL &= 0x7FFF;
    vNum *= 8;
    modeL = SPU_VOL_MODE_DIRECT;
    switch (volModeL) {
    case SPU_VOICE_LINEARIncN:
        modeL = SPU_VOL_MODE_LINEARIncN;
        break;
    case SPU_VOICE_LINEARIncR:
        modeL = SPU_VOL_MODE_LINEARIncR;
        break;
    case SPU_VOICE_LINEARDecN:
        modeL = SPU_VOL_MODE_LINEARDecN;
        break;
    case SPU_VOICE_LINEARDecR:
        modeL = SPU_VOL_MODE_LINEARDecR;
        break;
    case SPU_VOICE_EXPIncN:
        modeL = SPU_VOL_MODE_EXPIncN;
        break;
    case SPU_VOICE_EXPIncR:
        modeL = SPU_VOL_MODE_EXPIncR;
        break;
    case SPU_VOICE_EXPDec:
        modeL = SPU_VOL_MODE_EXPDec;
        break;
    }
    SPUW_RAW(vNum + 0, volL | modeL);

    volumeR = volR & 0x7FFF;
    modeR = SPU_VOL_MODE_DIRECT;
    switch (volModeR) {
    case SPU_VOICE_LINEARIncN:
        modeR = SPU_VOL_MODE_LINEARIncN;
        break;
    case SPU_VOICE_LINEARIncR:
        modeR = SPU_VOL_MODE_LINEARIncR;
        break;
    case SPU_VOICE_LINEARDecN:
        modeR = SPU_VOL_MODE_LINEARDecN;
        break;
    case SPU_VOICE_LINEARDecR:
        modeR = SPU_VOL_MODE_LINEARDecR;
        break;
    case SPU_VOICE_EXPIncN:
        modeR = SPU_VOL_MODE_EXPIncN;
        break;
    case SPU_VOICE_EXPIncR:
        modeR = SPU_VOL_MODE_EXPIncR;
        break;
    case SPU_VOICE_EXPDec:
        modeR = SPU_VOL_MODE_EXPDec;
        break;
    }
    SPUW_RAW(vNum + 1, volumeR | modeR);
    wait_for_register();
}
