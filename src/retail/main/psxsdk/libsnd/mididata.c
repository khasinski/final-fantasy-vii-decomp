//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"

// Data entry handlers: each NRPN changes one attribute of a tone.

void _SsSetNrpnVabAttr0(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    atr.prior = value;
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr1(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    atr.mode = value;
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
    if (value == 0) {
        SsUtReverbOff();
    } else if (value == 4) {
        SsUtReverbOn();
    }
}

void _SsSetNrpnVabAttr2(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    atr.min = value;
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr3(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    atr.max = value;
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr4(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    _SsUtResolveADSR(atr.adsr1, atr.adsr2, &fields);
    fields.attack_exp = 0;
    fields.attack_rate = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsUtResolveADSR(u16 adsr1, u16 adsr2, struct AdsrFields* fields) {
    fields->attack_exp = adsr1 & 0x8000;
    fields->sustain_exp = adsr2 & 0x8000;
    fields->sustain_decrease = adsr2 & 0x4000;
    fields->release_exp = adsr2 & 0x20;
    fields->attack_rate = (adsr1 >> 8) & 0x7F;
    fields->decay_rate = (adsr1 >> 4) & 0xF;
    fields->sustain_level = adsr1 & 0xF;
    fields->sustain_rate = (adsr2 >> 6) & 0x7F;
    fields->release_rate = adsr2 & 0x1F;
}

void _SsUtBuildADSR(struct AdsrFields* fields, u16* adsr1, u16* adsr2) {
    u16 high = 0;
    u16 low = 0;

    if (fields->sustain_exp) {
        low = 0x8000;
    }
    if (fields->attack_exp) {
        high = 0x8000;
    }
    if (fields->sustain_decrease) {
        low |= 0x4000;
    }
    high |= (fields->attack_rate << 8) & 0x7F00;
    high |= (fields->decay_rate << 4) & 0xF0;
    high |= fields->sustain_level & 0xF;
    low |= (fields->sustain_rate << 6) & 0x1FC0;
    low |= fields->release_rate & 0x1F;
    *adsr1 = high;
    *adsr2 = low;
}

void _SsSetNrpnVabAttr5(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    _SsUtResolveADSR(atr.adsr1, atr.adsr2, &fields);
    fields.attack_exp = 1;
    fields.attack_rate = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr6(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    _SsUtResolveADSR(atr.adsr1, atr.adsr2, &fields);
    fields.decay_rate = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr7(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    _SsUtResolveADSR(atr.adsr1, atr.adsr2, &fields);
    fields.sustain_level = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr8(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    _SsUtResolveADSR(atr.adsr1, atr.adsr2, &fields);
    fields.sustain_exp = 0;
    fields.sustain_rate = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr9(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    _SsUtResolveADSR(atr.adsr1, atr.adsr2, &fields);
    fields.sustain_exp = 1;
    fields.sustain_rate = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr10(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    _SsUtResolveADSR(atr.adsr1, atr.adsr2, &fields);
    fields.release_exp = 0;
    fields.release_rate = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr11(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    fields.release_exp = 1;
    fields.release_rate = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr12(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    if (value > 0 && value < 64) {
        fields.sustain_decrease = 0;
    } else if (value >= 64 && value < 128) {
        fields.sustain_decrease = 1;
    }
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr13(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    atr.vibT = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr14(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    struct AdsrFields fields;

    SsUtGetVagAtr(vab_id, prog, tone, &atr);
    atr.porW = value;
    _SsUtBuildADSR(&fields, &atr.adsr1, &atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &atr);
}

void _SsSetNrpnVabAttr15(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    SsUtSetReverbType(value);
}

void _SsSetNrpnVabAttr16(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    SsUtSetReverbDepth(value, value);
}

void _SsSetNrpnVabAttr17(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    SsUtSetReverbFeedback(value);
}

void _SsSetNrpnVabAttr18(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    SsUtSetReverbDelay(value);
}

void _SsSetNrpnVabAttr19(short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value) {
    SsUtSetReverbDelay(value);
}
