//! PSYQ=4.0 CC1=2.7.2
#include <common.h>
#include <libetc.h>
#include <libgte.h>
#include <libgpu.h>
#include <game.h>
#include "../../../src/retail/chocobo/race_mode.h"

#define NUM_CHOCOBO 6
#define CHOCOBO_TRACK ((ChocoboTrack*)0x80110000)

typedef struct {
    /* 0x00 */ s8 type;
    /* 0x01 */ s8 unk1;
    /* 0x02 */ u8 unk2[0x8];
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u8 unkC[0x8];
} ChocoboTrackEvent;

typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ ChocoboTrackEvent event;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 fadeSpeed;
} ChocoboEventState;

typedef struct {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ void* segments;
    /* 0x0C */ u8 pad0C[0x2C];
    /* 0x38 */ ChocoboTrackEvent* events;
} ChocoboTrack;

typedef struct {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u32 unk8;
    /* 0x0C */ ChocoboTrack* track;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ s32 unk20;
} ChocoboTrackHolder;

typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u32 pressed;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
} ChocoboPadState;

typedef struct {
    /* 0x00 */ u8 pad00[0x94];
    /* 0x94 */ s16 unk94;
    /* 0x96 */ s16 unk96;
} ChocoboRacerState;

typedef struct {
    /* 0x00 */ void* modelData;
} ChocoboModelHolder;

typedef struct {
    /* 0x00 */ s16 opcode;
    /* 0x02 */ s16 pad;
    /* 0x04 */ s32 params[5];
} ChocoboAkaoCmd;

typedef struct {
    /* 0x00000 */ u_long ot[0x1000];
    /* 0x04000 */ u8 unk4000[0x10];
    /* 0x04010 */ POLY_FT4 prims[2500];
    /* 0x1C6B0 */ POLY_F4 unk1C6B0[NUM_CHOCOBO];
    /* 0x1C740 */ POLY_FT4 unk1C740;
    /* 0x1C768 */ u8 unk1C768[0x18];
    /* 0x1C780 */ POLY_F4 unk1C780;
    /* 0x1C798 */ u8 unk1C798[0x28];
    /* 0x1C7C0 */ POLY_FT4 unk1C7C0;
    /* 0x1C7E8 */ u_long ot2[4];
    /* 0x1C7F8 */ POLY_G3 polys[250];
    /* 0x1E350 */ POLY_F4 bg;
    /* 0x1E368 */ POLY_FT4 unk1E368[5][3];
    /* 0x1E5C0 */ POLY_FT4 unk1E5C0[5][3];
    /* 0x1E818 */ POLY_FT4 unk1E818[5][3];
    /* 0x1EA70 */ DRAWENV draw;
    /* 0x1EACC */ DISPENV disp;
} ChocoboGpuBuffer;

extern RECT g_ChocoboClearRect;
extern s32 g_ChocoboBssStart;
extern s32 g_ChocoboBssEnd;
extern ChocoboGpuBuffer g_ChocoboBuffers[2];
extern s16 g_ChocoboState0;
extern s16 g_ChocoboState1;
extern s16 g_ChocoboState2;
extern ChocoboEventState g_ChocoboEventState;
extern ChocoboTrackHolder g_ChocoboTrackHolder;
extern ChocoboPadState g_ChocoboPadState;
extern ChocoboRacerState g_ChocoboRacers[NUM_CHOCOBO + 1];
extern s32 g_ChocoboFadeAlpha;
extern s32 g_ChocoboUnk759C;
extern s32 g_ChocoboSegCount;
extern s32 g_ChocoboUnk7478;
extern void* g_ChocoboSegments;
extern s32 g_ChocoboBonusFlag;
extern s32 g_ChocoboUnk74F8;
extern s32 g_ChocoboUnkF5124;
extern s32 g_ChocoboUnk7594;
extern POLY_FT4 g_ChocoboGaugeTemplateA;
extern POLY_FT4 g_ChocoboGaugeTemplateB;
extern ChocoboModelHolder g_ChocoboModelHolder;
extern ChocoboAkaoCmd g_ChocoboAkaoCmd;

u32 InputReadPadsRaw(void);
void srand(u32 seed);
void ChocoboLoadTextures(void);
void ChocoboLoadTrackData(s32 course, s32 bg);
void ChocoboInitModels(void* data, s32 course);
void ChocoboInitTrackProps(void);

// Differs from the original in two instructions: the values of g_ChocoboUnk759C and fadeSpeed are stored in the other
// order. With the statements in the order of the original the loads from the track move behind the first stores.
void ChocoboRaceInit(void) {
    u32 pad;

    g_ChocoboTrackHolder.track = CHOCOBO_TRACK;
    g_ChocoboSegCount = CHOCOBO_TRACK->count;
    g_ChocoboSegments = CHOCOBO_TRACK->segments;
    g_ChocoboUnk7478 = 0;
    g_ChocoboFadeAlpha = 0xFF;
    g_ChocoboUnk759C = -1;
    g_ChocoboEventState.fadeSpeed = -0x10;
    g_ChocoboBonusFlag = ((Savemap.memory_bank_1[0] + (Savemap.memory_bank_1[1] * 256)) >= 1000) ? -1 : 0;
    pad = InputReadPadsRaw() >> 16;
    if ((pad & 0xF0) == 0xF0) {
        if (pad & 8) {
            Savemap.memory_bank_3[6] = 1;
        }
        if (pad & 2) {
            Savemap.memory_bank_3[6] = 2;
        }
    }
    if (Savemap.memory_bank_3[8]) {
        Savemap.memory_bank_3[9] = 0xFF;
    }
    g_ChocoboPadState.unk8 = 0;
    g_ChocoboUnk74F8 = 0;
    g_ChocoboPadState.unkC = 0;
    g_ChocoboEventState.unkC = -1;
    g_ChocoboTrackHolder.unk14 = -1;
    g_ChocoboEventState.unk10 = (g_ChocoboTrackHolder.unk20 + 3) * 2;
    g_ChocoboTrackHolder.unk20 = Savemap.memory_bank_3[23];
    if (Savemap.memory_bank_3[9]) {
        g_ChocoboModeFlags.playerRacing = -1;
    } else {
        g_ChocoboModeFlags.playerRacing = 0;
    }
    g_ChocoboUnkF5124 = 1;
    g_ChocoboTrackHolder.unk10 = -1;
    g_ChocoboUnk7594 = -1;
    g_ChocoboEventState.unk0 = 0;
    g_ChocoboEventState.unk8 = 0;
    g_ChocoboModeFlags.raceStarted = 0;
    g_ChocoboEventState.unk4 = 0;
    g_ChocoboRacers[0].unk94 = 30;
    g_ChocoboPadState.unkC = 0;
}
