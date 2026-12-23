#ifndef CHOCOBO_RETAIL_H
#define CHOCOBO_RETAIL_H

#include <game.h>
#include "race_mode.h"

#define NUM_CHOCOBO 6

typedef struct {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 speed;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ u8 unk8[0x8];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 unk16[0x12];
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ u8 unk2E[0xC];
    /* 0x3A */ s16 unk3A;
    /* 0x3C */ u8 unk3C[0xC];
    /* 0x48 */ s16 unk48;
    /* 0x4A */ u8 unk4A[0x2];
    /* 0x4C */ s16 unk4C;
    /* 0x4E */ u8 unk4E[0x4];
    /* 0x52 */ s16 unk52;
    /* 0x54 */ u8 unk54[0xC];
    /* 0x60 */ s16 unk60;
    /* 0x62 */ u8 unk62[0x2];
    /* 0x64 */ s16 unk64;
    /* 0x66 */ u8 unk66[0x2];
    /* 0x68 */ s32 unk68;
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ s16 unk70;
    /* 0x72 */ s16 unk72;
    /* 0x74 */ u8 unk74[0x8];
    /* 0x7C */ s16 unk7C;
    /* 0x7E */ s16 unk7E;
    /* 0x80 */ s16 unk80;
    /* 0x82 */ s16 rank;
    /* 0x84 */ s16 unk84;
    /* 0x86 */ s16 unk86;
    /* 0x88 */ u8 unk88[0x8];
    /* 0x90 */ s16 unk90;
    /* 0x92 */ s16 unk92;
    /* 0x94 */ s16 unk94;
    /* 0x96 */ u8 unk96[0x2];
    /* 0x98 */ s16 unk98;
    /* 0x9A */ s16 unk9A;
    /* 0x9C */ s16 unk9C;
    /* 0x9E */ u8 unk9E[0x2];
    /* 0xA0 */ s16 unkA0;
    /* 0xA2 */ s16 unkA2;
} Chocobo;

typedef struct {
    /* 0x00 */ SVECTOR p0;
    /* 0x08 */ SVECTOR p1;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 prop;
    /* 0x12 */ u8 unk12[0x2];
    /* 0x14 */ u8 r;
    /* 0x15 */ u8 g;
    /* 0x16 */ u8 b;
    /* 0x17 */ u8 flags;
} ChocoboTrackSegment;

typedef struct {
    /* 0x0 */ FieldModelData* unk0;
} ChocoboModelTable;

typedef struct {
    /* 0x0 */ u8 strIndex;
    /* 0x1 */ u8 unk1;
    /* 0x2 */ u8 unk2;
    /* 0x3 */ u8 unk3;
} ChocoboPrize;

typedef struct {
    /* 0x00000 */ OT_TYPE ot[0x1000];
    /* 0x04000 */ u8 unk4000[0x10];
    /* 0x04010 */ POLY_FT4 prims[2500];
    /* 0x1C6B0 */ POLY_F4 unk1C6B0[NUM_CHOCOBO];
    /* 0x1C740 */ POLY_FT4 unk1C740;
    /* 0x1C768 */ u8 unk1C768[0x18];
    /* 0x1C780 */ POLY_F4 unk1C780;
    /* 0x1C798 */ u8 unk1C798[0x28];
    /* 0x1C7C0 */ POLY_FT4 unk1C7C0;
    /* 0x1C7E8 */ OT_TYPE ot2[4];
    /* 0x1C7F8 */ POLY_G3 polys[250];
    /* 0x1E350 */ POLY_F4 bg;
    /* 0x1E368 */ POLY_FT4 unk1E368[5][3];
    /* 0x1E5C0 */ POLY_FT4 unk1E5C0[5][3];
    /* 0x1E818 */ POLY_FT4 unk1E818[5][3];
    /* 0x1EA70 */ DRAWENV draw;
    /* 0x1EACC */ DISPENV disp;
} ChocoboGpuBuffer;

typedef struct {
    /* 0x0 */ u8 index;
    /* 0x1 */ u8 unk1[3];
    /* 0x4 */ ChocoboGpuBuffer* cur;
} ChocoboGpuBufferPtr;

typedef struct {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 pressed;
    /* 0x8 */ s32 unk8;
    /* 0xC */ s32 unkC;
} ChocoboPadState;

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
    /* 0x0 */ s16 x;
    /* 0x2 */ s16 y;
    /* 0x4 */ s16 z;
    /* 0x6 */ u16 flags;
    /* 0x8 */ s16 step;
    /* 0xA */ s16 frame;
    /* 0xC */ u8 r;
    /* 0xD */ u8 g;
    /* 0xE */ u8 b;
    /* 0xF */ u8 model;
} ChocoboTrackNode;

typedef struct ChocoboTri {
    /* 0x00 */ SVECTOR v[3];
    /* 0x18 */ u32 rgb[3];
} ChocoboTri;

typedef struct {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ ChocoboTrackSegment* segments;
    /* 0x0C */ u8 unkC[0x18];
    /* 0x24 */ s16 nTris;
    /* 0x26 */ u8 unk26[0x2];
    /* 0x28 */ ChocoboTri* tris;
    /* 0x2C */ u8 unk2C[0xC];
    /* 0x38 */ ChocoboTrackEvent* events;
    /* 0x3C */ u8 unk3C[0x4];
    /* 0x40 */ ChocoboTrackNode* nodes;
} ChocoboTrack;

typedef struct {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u32 previousButtons;
    /* 0x0C */ ChocoboTrack* track;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s16 unk24;
} ChocoboTrackHolder;

typedef struct {
    ChocoboPrize* entries;
} ChocoboPrizePtr;

typedef struct {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ u8 unk2;
    /* 0x3 */ u8 unk3;
    /* 0x4 */ u8 unk4;
    /* 0x5 */ u8 unk5;
    /* 0x6 */ u8 unk6;
    /* 0x7 */ u8 unk7;
} ChocoboBetSlot;

extern ChocoboModelTable g_ChocoboModelTable;
extern s32 g_ChocoboUnk7478;
extern s32 g_ChocoboLastRacerId;
extern ChocoboTrackSegment* g_ChocoboSegments;
extern s32 g_ChocoboFadeAlpha;
extern MATRIX g_ChocoboWorldMatrix;
extern s32 g_ChocoboRacerVisible[6];
extern Chocobo g_ChocoboRacers[NUM_CHOCOBO + 1];
extern ChocoboGpuBufferPtr g_ChocoboGpuPtr;
extern ChocoboPadState g_ChocoboPadState;
extern ChocoboEventState g_ChocoboEventState;
extern ChocoboGpuBuffer* g_ChocoboCurBuf;
extern ChocoboGpuBuffer g_ChocoboBuffers[2];
extern ChocoboTrackHolder g_ChocoboTrackHolder;
extern FieldModel* g_ChocoboDrawQueue[];
extern s32 g_ChocoboSegCount;
extern s32 g_ChocoboBonusFlag;
extern s32 g_ChocoboPrizeIndices[3];
extern POLY_F4 g_ChocoboFadePoly;
extern u8 g_ChocoboTexBuf[2][0x4000];

s32 ChocoboCalcAngle(s16 x, s16 y);
// Sixteen BGR555 entries per rider, transferred as 32-bit words.
#define CHOCOBO_CLUT_WORDS 8
#define CHOCOBO_PLAYER_COLOR 17
#define CHOCOBO_SPECIAL_RIVAL 22

extern u32 g_ChocoboDefaultCluts[NUM_CHOCOBO * CHOCOBO_CLUT_WORDS];
extern u32 g_ChocoboSpecialCluts[4][CHOCOBO_CLUT_WORDS];
extern CVECTOR g_ChocoboIndicatorColors[NUM_CHOCOBO];
extern CVECTOR g_ChocoboPlayerColors[5];

void ChocoboLoadRacerPalettes(void);
void ChocoboEditFieldVariables(void);
s32 ChocoboSetPacketMode(FieldModel* model, u8* params);
void ChocoboInit(void);
void ChocoboRaceInit(void);
void ChocoboInitMusic(void);
void ChocoboSetupRacers(void);
void ChocoboSelectRacerAtSegment(s32 id, s32 speed, s32 seg);
void ChocoboBetMenu(void);
void ChocoboBetResult(void);
void ChocoboResetRacerColors(void);
void ChocoboUpdateCameraAndEvents(void);
void ChocoboDrawTrackTris(void);
void ChocoboUpdateRanking(void);
void ChocoboDrawTrackSegments(void);
void ChocoboDrawTrackProps(void);
void ChocoboDrawTrackPropRange(s32 start, s32 end);
void ChocoboDrawHud(void);
void ChocoboDrawFade(void);
void ChocoboUpdateRacer(s32 id);
void ChocoboUpdateRacerAi(s32 mode);
void ChocoboModelQueueDraw(FieldModel* model);
void ChocoboModelTransform(FieldModel* model, MATRIX* mtx, s32 arg2, s32 frame);

#endif
