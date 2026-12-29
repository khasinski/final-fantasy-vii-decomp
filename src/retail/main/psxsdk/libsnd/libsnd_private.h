// SPDX-License-Identifier: MIT
// Adapted from psyz (docs/licenses/psyz-decomp.txt) to the older libsnd of the Perfect Guide.
#ifndef LIBSND_PRIVATE_H
#define LIBSND_PRIVATE_H

#include "common.h"
#include "psxsdk/types.h"
#include <libsnd.h>
#include "../libspu/libspu_private.h"

#define NUM_VOICES 24
#define SEQ_FLAG_1 1
#define SEQ_FLAG_2 2
#define SEQ_FLAG_4 4
#define SEQ_FLAG_8 8
#define SEQ_FLAG_10 0x10
#define SEQ_FLAG_20 0x20
#define SEQ_FLAG_100 0x100
#define SEQ_FLAG_200 0x200
#define SEQ_FLAG_400 0x400

#define NUM_VAB 16

typedef void (*SndSsMarkCallbackProc)(short seq_no, short sep_no, short data);
typedef void (*sCb)();

// Indices of the control change handlers in _SsFCALL
#define CC_NUMBER 0     // Control change
#define CC_BANKCHANGE 1 // Bank change (CC#1)
#define CC_DATAENTRY 2  // Data entry (CC#6)
#define CC_MAINVOL 3    // Main volume (CC#7)
#define CC_PANPOT 4     // Pan pot (CC#10)
#define CC_DAMPER 5     // Damper pedal (CC#64), also called for expression (CC#11)
#define CC_NRPN1 6      // NRPN (CC#98)
#define CC_NRPN2 7      // NRPN (CC#99)
#define CC_RPN1 8       // RPN (CC#100)
#define CC_RPN2 9       // RPN (CC#101)
#define CC_EXTERNAL 10  // External effect depth (CC#91)
#define CC_RESETALL 11  // Reset all (CC#121)

// Data entry index constants
#define DE_PRIORITY 0     // Priority
#define DE_MODE 1         // Mode
#define DE_LIMITL 2       // Limit low
#define DE_LIMITH 3       // Limit high
#define DE_ADSR_AR_L 4    // ADSR AR-L
#define DE_ADSR_AR_E 5    // ADSR AR-E
#define DE_ADSR_DR 6      // ADSR DR
#define DE_ADSR_SL 7      // ADSR SL
#define DE_ADSR_SR_L 8    // ADSR SR-L
#define DE_ADSR_SR_E 9    // ADSR SR-E
#define DE_ADSR_RR_L 10   // ADSR RR-L
#define DE_ADSR_RR_E 11   // ADSR RR-E
#define DE_ADSR_SR 12     // ADSR SR
#define DE_VIB_TIME 13    // Vibrato time (not supported)
#define DE_PORTA_DEPTH 14 // Portamento depth (not supported)
#define DE_REV_TYPE 15    // Reverb type
#define DE_REV_DEPTH 16   // Reverb depth
#define DE_ECHO_FB 17     // Echo feedback
#define DE_ECHO_DELAY 18  // Echo delay
#define DE_DELAY 19       // Delay time

typedef struct ProgAtr {
    u_char tones; // Number of VAG attribute sets contained in the program
    u_char mvol;  // Master volume for the program
    u_char prior; // Program priority (0-15)
    u_char mode;  // Sound source mode
    u_char mpan;  // Program pan
    char reserved0;         // Reserved by the system
    short attr;             // Program attribute
    unsigned int reserved1; // Reserved by the system
    unsigned int reserved2; // Reserved by the system
} ProgAtr;

typedef struct VabHdr {
    int form;           // Format name (always 'VABp')
    int ver;            // Format version number
    int id;             // Bank (VAB) number
    unsigned int fsize; // Bank file size
    u_short reserved0;  // Reserved by the system
    u_short ps;         // Total number of programs contained in the bank
    u_short ts;         // Total number of tones contained in the bank
    u_short vs;         // Number of VAGs contained in the bank
    u_char mvol;        // Master volume
    u_char pan;         // Master pan level
    u_char attr1;       // Bank attribute 1 (user definable)
    u_char attr2;       // Bank attribute 2 (user definable)
    unsigned int reserved1; // Reserved by the system
} VabHdr;

typedef struct VagAtr {
    u_char prior;      // Priority (0-15)
    u_char mode;       // Sound source mode (0=normal, 4=reverb)
    u_char vol;        // Volume (0-127, 0=min, 127=max)
    u_char pan;        // Pan pot (0=left, 63=center, 127=right)
    u_char center;     // Center note (0-127)
    u_char shift;      // Pitch correction in cents (0-127)
    u_char min;        // Minimum note limit
    u_char max;        // Maximum note limit
    u_char vibW;       // Vibrato width (0-127) (not implemented)
    u_char vibT;       // Vibrato cycle period in ticks (not implemented)
    u_char porW;       // Portamento width (not implemented)
    u_char porT;       // Portamento duration in ticks (not implemented)
    u_char pbmin;      // Minimum pitch bend limit
    u_char pbmax;      // Maximum pitch bend limit
    u_char reserved1;  // Reserved by the system
    u_char reserved2;  // Reserved by the system
    u_short adsr1;     // ADSR value 1
    u_short adsr2;     // ADSR value 2
    short prog;        // Master program containing the VAG attribute
    short vag;         // VAG's ID number utilized by the VAG attribute
    short reserved[4]; // Reserved by the system
} VagAtr;

typedef struct _SsFCALL {
    sCb noteon;        // Note on function
    sCb programchange; // Program change function
    sCb pitchbend;     // Pitch bend function
    sCb metaevent;     // Meta event function
    sCb control[13];   // Control change functions
    sCb ccentry[20];   // CC entry functions
} _SsFCALL;

// The two ADSR registers of a tone taken apart
struct AdsrFields {
    u16 attack_rate;
    u16 decay_rate;
    u16 sustain_level;
    u16 sustain_rate;
    u16 release_rate;
    s16 attack_exp;
    s16 sustain_exp;
    u16 release_exp;
    s16 sustain_decrease;
};

struct SeqStruct {
    /* 0x00 */ u8 next_seq;
    /* 0x04 */ u8* seq_ptr;
    /* 0x08 */ u8* read_pos;
    /* 0x0C */ u8* loop_pos;
    /* 0x10 */ u8 loop_active;
    /* 0x11 */ u8 running_status;
    /* 0x12 */ u8 channel_idx;
    /* 0x13 */ u8 rpn1;
    /* 0x14 */ u8 rpn2;
    /* 0x15 */ u8 nrpn1;
    /* 0x16 */ u8 nrpn2;
    /* 0x17 */ u8 panpot[16];
    /* 0x27 */ u8 loop_pending;
    /* 0x28 */ u8 loop_count;
    /* 0x29 */ u8 rpn_count;
    /* 0x2A */ u8 nrpn_count;
    /* 0x2B */ u8 play_mode;
    /* 0x2C */ u8 programs[16];
    /* 0x3C */ u8 next_sep;
    /* 0x3E */ short vol_l;
    /* 0x40 */ short vol_r;
    /* 0x42 */ short vol_step;
    /* 0x44 */ s16 tempo_step;
    /* 0x46 */ s16 l_count;
    /* 0x48 */ s16 loops_done;
    /* 0x4A */ s16 resolution;
    /* 0x4C */ s16 vab_id;
    /* 0x4E */ short vol[16];
    /* 0x6E */ s16 tick_wait;
    /* 0x70 */ s16 tick_rate;
    /* 0x72 */ s16 first_tick_rate;
    /* 0x74 */ u16 voll;
    /* 0x76 */ u16 volr;
    /* 0x78 */ s16 saved_voll;
    /* 0x7A */ s16 saved_volr;
    /* 0x7C */ s32 first_delta;
    /* 0x80 */ s32 elapsed;
    /* 0x84 */ s32 tempo;
    /* 0x88 */ s32 delta_value;
    /* 0x8C */ u32 current_tempo;
    /* 0x90 */ unsigned int flags;
    /* 0x94 */ unsigned int v_time_l;
    /* 0x98 */ unsigned int v_time_r;
    /* 0x9C */ u32 tempo_total;
    /* 0xA0 */ u32 tempo_time;
    /* 0xA4 */ s32 tempo_target;
    /* 0xA8 */ s16 channel_mute;
};

struct SndSeqTickEnv {
    /* 0x00 */ s32 tick_mode;
    /* 0x04 */ s32 manual_tick;
    /* 0x08 */ void (*tick_cb)(void);
    /* 0x0C */ void (*vsync_cb)();
    /* 0x10 */ u8 vsync_tick;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 alarm_tick;
    /* 0x14 */ int unk14;
};

struct SpuVoice {
    s16 vag_idx;
    s16 unk2;
    s16 unk04;
    u16 key_stat;
    s16 voll1;
    char pan;
    char unkb;
    s16 note; /* 0xC */
    s16 seq_sep_no;
    s16 fake_program;
    s16 prog;  /* 0x12 */
    s16 tone;  /* 0x14*/
    s16 vabId; /* 0x16 */
    s16 priority;
    u8 pad4[1];
    u8 unk1b;
    s16 auto_vol; /* 0x1c */
    s16 unk1e;
    s16 unk20;
    s16 unk22;
    s16 start_vol; /* 0x24 */
    s16 end_vol;   /* 0x26 */
    s16 auto_pan;  /* 0x28 */
    s16 unk2a;
    s16 unk2c;
    s16 unk2e;
    s16 start_pan; /* 0x30 */
    s16 end_pan;   /* 0x32 */
};

// The sequence number of the voices that play sound effects
#define SE_SEQ 33

struct struct_svm {
    char prog_tones;
    char vabId;
    char note;
    char fine;
    char volume;
    char pan;
    char prog;
    char fake_program;
    char field_8_unknown;
    char field_0x9;
    char mvol;
    char mpan;
    char tone;
    char tone_vol;
    char tone_pan;
    char tone_prior;
    char tone_center;
    unsigned char tone_shift;
    char tone_min;
    char tone_max;
    u8 tone_mode;
    u8 pad;
    /* 0x8011110E 0x16 */ short seq_sep_no;
    short tone_vag_idx;
    short voice;
    short voiceOffset;
    short field_0x1e;
};

extern SndSsMarkCallbackProc _SsMarkCallback[32][16];
extern s32 _snd_ev_flag;
extern s32 _snd_openflag;
extern s16 _snd_seq_s_max;
extern s16 _snd_seq_t_max;
extern struct SndSeqTickEnv _snd_seq_tick_env;
extern SPU_RXX* _svm_sreg;

/* libsnd accesses the SPU registers through its own _svm_sreg pointer, not
 * libspu's _spu_RXX. Override the SPUR/SPUW macros from libspu_private.h so the
 * decomp build relocates against _svm_sreg and matches the original library. */
#undef SPUR
#undef SPUW
#undef SPURV
#undef SPUWV
#define SPUR(field) (_svm_sreg->field)
#define SPUW(field, val) _svm_sreg->field = (val)
/* Voice-register access via the SPU base treated as an array of voice regs.
 * Matches the original ((SPU_VOICE_REG*)_svm_sreg)[n].field codegen. */
#define SPURV(n, field) (((SPU_VOICE_REG*)_svm_sreg)[n].field)
#define SPUWV(n, field, val) ((SPU_VOICE_REG*)_svm_sreg)[n].field = (val)

extern struct SeqStruct* _ss_score[32];
extern short kMaxPrograms;
extern struct struct_svm _svm_cur;
extern s16 _svm_damper;
extern unsigned short _svm_okon1;
extern unsigned short _svm_okon2;
extern unsigned short _svm_okof1;
extern unsigned short _svm_okof2;
extern unsigned short _svm_orev1;
extern unsigned short _svm_orev2;
extern struct SpuVoice _svm_voice[NUM_VOICES];
extern int _svm_envx_hist[16];
extern SpuReverbAttr _svm_rattr;
extern u8 _svm_vab_used[NUM_VAB];
extern char _SsVmMaxVoice;
extern VabHdr* _svm_vab_vh[NUM_VAB];
extern ProgAtr* _svm_vab_pg[NUM_VAB];
extern VagAtr* _svm_vab_tn[NUM_VAB];
extern unsigned _svm_vab_start[NUM_VAB];
extern s32 _svm_vab_total[NUM_VAB];
extern VabHdr* _svm_vh;
extern ProgAtr* _svm_pg;
extern VagAtr* _svm_tn;
extern u16 _svm_vab_count;
extern short _svm_stereo_mono;
extern u32 VBLANK_MINUS;
extern _SsFCALL SsFCALL;
extern void (*_autovol)();
extern void (*_autopan)();
extern SPU_VOICE_REG _svm_sreg_buf[NUM_VOICES];
extern char _svm_sreg_dirty[NUM_VOICES];

void Snd_SetPlayMode(s16, s16, u8, s16);
long SpuIsTransferCompleted(long);
void SpuSetCommonAttr(SpuCommonAttr* attr);
void _SsInit(void);
void SsSeqCalledTbyT(void);
void _SsVmInit(char numVoices);
void _SsVmFlush(void);
void _SsSndPlay(short seq_access_num, short seq_num);
void _SsSeqPlay(short seq_access_num, short seq_num);
void _SsSndCrescendo(short seq_access_num, short seq_num);
void _SsSndDecrescendo(short seq_access_num, short seq_num);
void _SsSndTempo(short seq_access_num, short seq_num);
void _SsSndPause(short seq_access_num, short seq_num);
void _SsSndReplay(short seq_access_num, short arg1);
void _SsSndStop(short seq_access_num, short arg1);
void _SsUtBuildADSR(struct AdsrFields* fields, u16* adsr1, u16* adsr2);
void _SsUtResolveADSR(u16 arg0, u16 arg1, struct AdsrFields* arg2);
void _SsVmSeqKeyOff(s16 seq_sep_num);
short _SsVmSetSeqVol(
    short seq_sep_no, unsigned short voll, unsigned short volr, short arg3);
short _SsVmGetSeqVol(short seq_sep_no, short* voll, short* volr);
void _spu_setInTransfer(s32);
void _SsVmDamperOff(void);
void _SsVmDamperOn(void);
int _SsVmKeyOn(short seq_sep_no, short vab_id, short prog, u16 note, u16 voll, u16 volr);
int _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, u16 note);
int _SsVmPitchBend(short seq_sep_no, short vab_id, short prog, u16 bend);
int _SsVmSetVol(short seq_sep_no, short vab_id, short prog, u16 vol, u16 pan);
short _SsInitSoundSeq(short seq_no, short vab_id, u8* addr);
int _SsReadDeltaValue(short seq_access_num, short seq_num);
char _SsVmAlloc(short voice);
void vmNoiseOn(char voice);
void vmNoiseOff(char voice);
unsigned short note2pitch2(unsigned short note, unsigned short fine);
void _SsVmKeyOnNow(unsigned short vagCount, unsigned short pitch);
int _SsVmVSetUp(short vabId, short prog);
void _SsVmDoAllocate(void);

void _SsNoteOn(short seq_access_num, short seq_num, unsigned char note, unsigned char velocity);
void _SsSetProgramChange(short seq_access_num, short seq_num, unsigned char value);
void _SsGetMetaEvent(short seq_access_num, short seq_num, unsigned char value);
void _SsSetPitchBend(short seq_access_num, short seq_num);
void _SsSetControlChange(short seq_access_num, short seq_num, unsigned char value);
void _SsContBankChange(short seq_access_num, short seq_num);
void _SsContDataEntry(short seq_access_num, short seq_num, unsigned char value);
void _SsContMainVol(short seq_access_num, short seq_num, unsigned char value);
void _SsContPanpot(short seq_access_num, short seq_num, unsigned char value);
void _SsContDamper(short seq_access_num, short seq_num, unsigned char value);
void _SsContExternal(short seq_access_num, short seq_num, unsigned char value);
void _SsContNrpn1(short seq_access_num, short seq_num, unsigned char value);
void _SsContNrpn2(short seq_access_num, short seq_num, unsigned char value);
void _SsContRpn1(short seq_access_num, short seq_num, unsigned char value);
void _SsContRpn2(short seq_access_num, short seq_num, unsigned char value);
void _SsContResetAll(short seq_access_num, short seq_num);

void _SsSetNrpnVabAttr0(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr1(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr2(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr3(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr4(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr5(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr6(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr7(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr8(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr9(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr10(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr11(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr12(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr13(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr14(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr15(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr16(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr17(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr18(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);
void _SsSetNrpnVabAttr19(
    short vab_id, short prog, short tone, VagAtr atr, short attr_no, unsigned char value);

#endif
