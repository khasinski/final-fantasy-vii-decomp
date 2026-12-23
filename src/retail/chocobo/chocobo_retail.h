#ifndef CHOCOBO_RETAIL_H
#define CHOCOBO_RETAIL_H

#include "../kawai_model.h"
#include "race_mode.h"

// Shared by the original Japanese build and the later retail releases.
// Race, camera and betting logic based on the US routines in Xeeynamo/ff7-decomp.
#define NUM_CHOCOBO 6

typedef struct {
    /* 0x00 */ s16 segment;
    /* 0x02 */ s16 nextSegment;
    /* 0x04 */ s16 speed;
    /* 0x06 */ s16 movementMode;
    /* 0x08 */ SVECTOR smoothPos;
    /* 0x10 */ SVECTOR pos;
    /* 0x18 */ VECTOR fraction;
    /* 0x28 */ SVECTOR next;
    /* 0x30 */ SVECTOR targetRot;
    /* 0x38 */ SVECTOR rot;
    /* 0x40 */ SVECTOR prevPos;
    /* 0x48 */ s16 dashTime; // In segments. A dash uses topSpeed and costs stamina.
    /* 0x4A */ s16 smoothLane;
    /* 0x4C */ s16 effectMode;
    /* 0x4E */ s16 targetSpeed; // paceSpeed follows it as fast as the acceleration allows.
    /* 0x50 */ s16 laneBias; // Added to each change of the lane. No code sets it.
    /* 0x52 */ s16 racingLine; // 0 is the line of the cleverest birds, 3 the worst one.
    /* 0x54 */ s16 paceSpeed; // Speed without the effects of the course.
    /* 0x56 */ s16 runSpeed;
    /* 0x58 */ s16 topSpeed;
    /* 0x5A */ s16 speedChange; // Percent that targetSpeed gains at each segment, counted down to 0.
    /* 0x5C */ s16 unk5C; // An eighth of the intelligence. No code reads it.
    /* 0x5E */ s16 acceleration;
    /* 0x60 */ s16 manualControl;
    /* 0x62 */ s16 cooperation;
    /* 0x64 */ s16 intelligence;
    /* 0x66 */ s16 laneStep; // Largest change of the lane at one segment.
    /* 0x68 */ s32 stamina;
    /* 0x6C */ s32 maxStamina;
    /* 0x70 */ s16 finishPlace;
    /* 0x72 */ s16 animationTime;
    /* 0x74 */ s16 riderTime;
    /* 0x76 */ s16 animationStep;
    /* 0x78 */ s16 lastAnimation;
    /* 0x7A */ u8 unk7A[0x2];
    /* 0x7C */ s16 laneWeight; // Place between the sides p1 (0) and p0 (256) of the course.
    /* 0x7E */ s16 finished;
    /* 0x80 */ s16 animation;
    /* 0x82 */ s16 rank;
    /* 0x84 */ s16 stuckTime; // Frames since the last new segment. After 16 the bird is put back on the course.
    /* 0x86 */ s16 slowSurfaces; // The surfaces of the course that slow the bird down.
    /* 0x88 */ u8 name[8];
    /* 0x90 */ s16 riderModel;
    /* 0x92 */ s16 mountModel;
    /* 0x94 */ s16 cryDelay; // Frames until the bird of the player can cry again when it is pushed.
    /* 0x96 */ s16 spurtLane; // The lane at the start, taken again in the final spurt.
    /* 0x98 */ s16 spurtSegment; // The final spurt starts here.
    /* 0x9A */ s16 canSpurt;
    /* 0x9C */ s16 effect7; // Set by an item effect. No code reads it.
    /* 0x9E */ s16 unk9E;
    /* 0xA0 */ s16 fastStart; // A long and very fast dash after the start.
    /* 0xA2 */ s16 steadySpeed; // Always runs at runSpeed when it does not dash.
} Chocobo;

typedef struct {
    /* 0x00 */ SVECTOR p0; // pad: number of a sound of the course
    /* 0x08 */ SVECTOR p1; // pad: node whose animation starts
    /* 0x10 */ s8 event;   // Camera event that the first racer starts.
    /* 0x11 */ u8 prop;
    /* 0x12 */ u8 visibleCount;
    /* 0x13 */ s8 surface; // Bits 0 and 1 slow some birds down, bit 7 hides the back faces.
    /* 0x14 */ u8 r;
    /* 0x15 */ u8 g;
    /* 0x16 */ u8 b;
    /* 0x17 */ u8 flags;
} ChocoboTrackSegment;

typedef struct {
    /* 0x0 */ u8 strIndex;
    /* 0x1 */ u8 bonusOnly;
    /* 0x2 */ u8 value;
    /* 0x3 */ u8 exclusive;
} ChocoboPrize;

// One pool holds every kind of primitive of the frame.
typedef union {
    POLY_FT4 ft4;
    POLY_FT3 ft3;
    POLY_G4 g4;
    POLY_G3 g3;
    POLY_F4 f4;
    SPRT sprt;
    SPRT_16 sprt16;
} ChocoboPrim;

typedef struct {
    /* 0x00000 */ OT_TYPE ot[0x1000];
    /* 0x04000 */ OT_TYPE menuOt[4];
    /* 0x04010 */ ChocoboPrim prims[2500];
    /* 0x1C6B0 */ POLY_F4 racerMarkers[NUM_CHOCOBO];
    /* 0x1C740 */ POLY_FT4 courseMap;
    /* 0x1C768 */ u8 unk1C768[0x18];
    /* 0x1C780 */ POLY_F4 gaugeFill;
    /* 0x1C798 */ u8 unk1C798[0x28];
    /* 0x1C7C0 */ POLY_FT4 gaugeFrame;
    /* 0x1C7E8 */ OT_TYPE ot2[4];
    /* 0x1C7F8 */ POLY_G3 polys[250];
    /* 0x1E350 */ POLY_F4 bg;
    /* 0x1E368 */ POLY_FT4 betIcons[5][3];
    /* 0x1E5C0 */ POLY_FT4 betLabels[5][3];
    /* 0x1E818 */ POLY_FT4 betFrames[5][3];
    /* 0x1EA70 */ DRAWENV draw;
    /* 0x1EACC */ DISPENV disp;
} ChocoboGpuBuffer;

typedef struct {
    /* 0x0 */ u8 index;
    /* 0x1 */ u8 otBits;
    /* 0x2 */ u8 unk2[2];
    /* 0x04 */ ChocoboGpuBuffer* cur;
    /* 0x08 */ u8 unk8[4];
    /* 0x0C */ DRAWENV draw[2];
    /* 0xC4 */ DISPENV disp[2];
} ChocoboGpuBufferPtr;

typedef struct {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 pressed;
    /* 0x8 */ s32 frame;
} ChocoboPadState;

// The racer that the camera follows.
typedef struct {
    s32 racer;
} ChocoboFocus;

typedef struct {
    /* 0x00 */ s8 type;
    /* 0x01 */ s8 speedMode;
    /* 0x02 */ s16 height;
    /* 0x04 */ SVECTOR eye;    // pad: first visible segment
    /* 0x0C */ SVECTOR target; // pad: last visible segment
} ChocoboTrackEvent;

// The camera that follows the racers: one for a player, one for a race that is watched, one for the demo.
typedef struct {
    /* 0x0 */ s16 eyeHeight;
    /* 0x2 */ s16 targetHeight;
    /* 0x4 */ s16 distanceShift;
} ChocoboChaseCamera;

typedef struct {
    /* 0x00 */ s32 startFrame;
    /* 0x04 */ s32 finalSpurt; // Set when a racer spurts. No code reads it.
    /* 0x08 */ s32 finishFrames;
    /* 0x0C */ s32 eventIndex;
    /* 0x10 */ u8 unk10[0x4]; // g_ChocoboClassDelay
    /* 0x14 */ ChocoboTrackEvent event;
    /* 0x28 */ s16 vblank;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 fadeSpeed;
} ChocoboEventState;

typedef struct {
    /* 0x0 */ s16 x;
    /* 0x2 */ s16 y;
    /* 0x4 */ s16 z;
    /* 0x6 */ s16 flags;
    /* 0x8 */ s16 step;
    /* 0xA */ s16 frame;
    /* 0xC */ u8 rotX;
    /* 0xD */ u8 rotY;
    /* 0xE */ u8 rotZ;
    /* 0xF */ u8 model;
} ChocoboTrackNode;

// The fourth halfword of each course vertex carries part of the colour data.
typedef struct {
    SVECTOR vertex[3];
    u32 color;
} ChocoboCourseTri;

typedef struct {
    SVECTOR vertex[4];
    u32 color3;
    u32 color0;
} ChocoboCourseQuad;

typedef struct {
    s16 x, y, z;
    u16 clut, tpage;
    s16 width, height;
    u16 uv1, uv3, uv0, uv2;
} ChocoboCourseSprite;

// Bias that a light adds to the colours of a model.
typedef struct {
    s8 r, g, b, pad;
} ChocoboLight;

typedef struct ChocoboTri {
    /* 0x00 */ SVECTOR v[3];
    /* 0x18 */ u32 rgb[3];
} ChocoboTri;

// Sound command that starts when the camera passes a segment.
typedef struct {
    /* 0x0 */ u16 opcode;
    /* 0x2 */ u16 params[6];
    /* 0xE */ u8 unkE[2];
} ChocoboTrackSound;

// The lanes that the racers aim at in a segment, and the 1024ths of their speed that they gain there.
typedef struct {
    /* 0x0 */ u8 lane[4];
    /* 0x4 */ s8 speed[4];
} ChocoboRacingLines;

typedef struct {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 spurtSegment;
    /* 0x08 */ ChocoboTrackSegment* segments;
    /* 0x0C */ s32 quadCount;
    /* 0x10 */ ChocoboCourseQuad* quads;
    /* 0x14 */ s32 triangleCount;
    /* 0x18 */ ChocoboCourseTri* triangles;
    /* 0x1C */ s16* commandOffsets;
    /* 0x20 */ u32* commands;
    /* 0x24 */ s16 nTris;
    /* 0x26 */ u8 unk26[0x2];
    /* 0x28 */ ChocoboTri* tris;
    /* 0x2C */ s32 spriteCount;
    /* 0x30 */ ChocoboCourseSprite* sprites;
    /* 0x34 */ ChocoboRacingLines* racingLines;
    /* 0x38 */ ChocoboTrackEvent* events;
    /* 0x3C */ u32 nodeCount;
    /* 0x40 */ ChocoboTrackNode* nodes;
    /* 0x44 */ ChocoboTrackSound* sounds;
} ChocoboTrack;

typedef struct {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 endSegment;
    /* 0x08 */ u32 previousButtons;
    /* 0x0C */ u8 unkC[0x4]; // g_ChocoboTrack
    /* 0x10 */ s32 selectedRacer;
    /* 0x14 */ s32 eventRacer;
    /* 0x18 */ s16 drawStart;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 drawEnd;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ s32 raceClass;
    /* 0x24 */ s16 queuedEvent;
} ChocoboTrackHolder;

typedef struct {
    ChocoboPrize* entries;
} ChocoboPrizePtr;

// A ticket of the bet board turns around its vertical axis: one side closes, then the other one opens.
enum ChocoboTicketPhase {
    TICKET_HIDDEN,
    TICKET_FRONT,
    TICKET_BACK,
    TICKET_CLOSE_FRONT,
    TICKET_OPEN_FRONT,
    TICKET_CLOSE_BACK,
    TICKET_OPEN_BACK
};

enum ChocoboTicketRequest { CHOCOBO_TICKET_SELECT = 1, CHOCOBO_TICKET_CLEAR };

typedef struct {
    /* 0x0 */ s16 phase;
    /* 0x2 */ u8 width; // 0 to 16
    /* 0x3 */ u8 prizeVisible;
    /* 0x4 */ u8 back; // The unselected side is up.
    /* 0x5 */ u8 request;
    /* 0x6 */ u8 prizeId;
    /* 0x7 */ u8 prizeGroup;
} ChocoboBetSlot;

// The two racers of a ticket and its place on the board.
typedef struct {
    s16 first;
    s16 second;
    s16 column;
    s16 row;
} ChocoboBetPair;
// Members of structures: the code reads them again after it writes to a racer.
typedef struct {
    s32 value;
} ChocoboSegmentCount;

typedef struct {
    ChocoboTrackSegment* entries;
} ChocoboSegmentTable;

typedef struct {
    s32 ground; // Height of the course under the focused racer, smoothed.
} ChocoboCameraHeight;

extern s32 g_ChocoboPreviewPitch;
extern s32 g_ChocoboPreviewYaw;
extern s32 g_ChocoboPreviewRoll;
extern s32 g_ChocoboPreviewX;
extern s32 g_ChocoboPreviewY;
extern s32 g_ChocoboPreviewZ;
extern s32 g_ChocoboPreviewFrame;
extern POLY_FT3 g_ChocoboDigitPage;
extern u8* g_ChocoboLight;
extern ChocoboLight g_ChocoboMountLight[NUM_CHOCOBO];
extern ChocoboLight g_ChocoboPlayerLight[5];
extern ChocoboLight g_ChocoboPlayerLightAlt[5];
extern u8* g_ChocoboNextPacket;
extern ChocoboLight g_ChocoboLightColors[NUM_CHOCOBO];
extern FieldModelData* g_ChocoboModelData;
extern s32 g_ChocoboCanSkip;
extern s32 g_ChocoboLastRacerId;
extern ChocoboSegmentTable g_ChocoboSegmentTable;
// The original loads the table through its address, so writes to a racer do not reload it.
#define g_ChocoboSegments (*&g_ChocoboSegmentTable.entries)
extern s32 g_ChocoboFadeAlpha;
extern MATRIX g_ChocoboWorldMatrix;
extern s32 g_ChocoboRacerVisible[6];
extern s32 g_ChocoboRacerDepth[NUM_CHOCOBO];
extern Chocobo g_ChocoboRacers[NUM_CHOCOBO + 1];
extern ChocoboGpuBufferPtr g_ChocoboGpuPtr;
extern ChocoboPadState g_ChocoboPadState;
extern ChocoboFocus g_ChocoboFocus;
extern ChocoboEventState g_ChocoboEventState;
extern ChocoboGpuBuffer* g_ChocoboCurBuf;
extern ChocoboGpuBuffer g_ChocoboBuffers[2];
extern ChocoboTrackHolder g_ChocoboTrackHolder;
extern ChocoboTrack* g_ChocoboTrack;
extern s32 g_ChocoboClassDelay;
extern FieldModel* g_ChocoboDrawQueue[];
extern ChocoboSegmentCount g_ChocoboSegmentCount;
#define g_ChocoboSegCount g_ChocoboSegmentCount.value
extern s32 g_ChocoboBonusFlag;
extern s32 g_ChocoboPrizeIndices[3];
extern POLY_F4 g_ChocoboFadePoly;
// The race borrows the menu packet workspace for the four AKAO tracks.
extern u8 g_ChocoboMusic[2][0x4000];

extern s32 g_ChocoboFirstVisibleSegment;
extern s32 g_ChocoboPrimCount;
extern s16 g_ChocoboQueuedRacer;
extern s32 g_ChocoboEventPending;
extern s32 g_ChocoboSnapCamera;
extern ChocoboCameraHeight g_ChocoboCameraHeight;
extern s32 g_ChocoboFinishCameraRacer;
extern u8 g_ChocoboFinishMusic[2][0x800]; // The first one is for a race that the player won, or watched.
extern SVECTOR g_ChocoboEye;
extern SVECTOR g_ChocoboTarget;
extern SVECTOR g_ChocoboEyeGoal;
extern SVECTOR g_ChocoboTargetGoal;
extern s32 g_ChocoboBetState;
extern s32 g_ChocoboRaceActive;
extern ChocoboChaseCamera g_ChocoboChaseCameras[3];

#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
// The six kana are stored without a terminator. The final two bytes vary with the name.
typedef struct {
    u8 name[6];
    u8 suffix[2];
} ChocoboName;
#endif

typedef struct {
#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
    ChocoboName names[33];
#elif defined(RETAIL_PAL_FR)
    u8 names[39][10];
#elif defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
    u8 names[41][8];
#else
    u8 names[44][8];
#endif
    u16 acos[8192];
} ChocoboRacerData;

extern ChocoboRacerData g_ChocoboRacerData;
void ChocoboSelectRacer(s32 id);
void ChocoboDrawTrackSegmentRange(s32 start, s32 end);
void ChocoboDrawBetNumber(u32 number, s32 x, s32 y);
void ChocoboDrawBetPreview(s32 racerId);
void ChocoboDrawBetTickets(s32 betting);
void ChocoboDrawText(const u8* str, s32 len, s32 x, s32 y);

// Each class pool starts with a count. The class C pool changed in translation.
#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
#define CHOCOBO_C_PRIZES 9
#else
#define CHOCOBO_C_PRIZES 10
#endif

#define CHOCOBO_POOL_TYPE(rank, n) \
    typedef struct {               \
        s32 count;                 \
        ChocoboPrize prizes[n];    \
    } ChocoboPrizePool##rank

CHOCOBO_POOL_TYPE(S, 22);
CHOCOBO_POOL_TYPE(A, 20);
CHOCOBO_POOL_TYPE(B, 15);
CHOCOBO_POOL_TYPE(C, CHOCOBO_C_PRIZES);
#undef CHOCOBO_POOL_TYPE

extern ChocoboPrizePoolS g_ChocoboPrizeTableS;
extern ChocoboPrizePoolA g_ChocoboPrizeTableA;
extern ChocoboPrizePoolB g_ChocoboPrizeTableB;
extern ChocoboPrizePoolC g_ChocoboPrizeTableC;
extern ChocoboPrizePtr g_ChocoboPrizePtr[1];
extern ChocoboBetSlot g_ChocoboBetSlots[5][3];
extern ChocoboBetPair g_ChocoboBetPairs[15];
extern s32 g_ChocoboBetBlink;
extern s32 g_ChocoboBetCursorVisible;
extern s32 g_ChocoboBetColumn;
extern s32 g_ChocoboBetRow;
extern RECT g_ChocoboBetScreen;
extern s32 g_ChocoboResultRows[NUM_CHOCOBO];
extern s32 g_ChocoboBetCost[4][4]; // For no to three tickets in each class.
extern SPRT g_ChocoboBetBackground;
extern SPRT g_ChocoboBetBackgroundRight;
extern POLY_FT4 g_ChocoboBetPanels[4 * 10];
extern POLY_FT4 g_ChocoboResultPanels[4 * 9];
extern u32* g_ChocoboGilPtr;

#if defined(RETAIL_JP_INT) || defined(RETAIL_JP)
#define CHOCOBO_PRIZE_STRIDE 16
#define CHOCOBO_PRIZE_NAME_LEN 9
#elif defined(RETAIL_PAL_FR)
#define CHOCOBO_PRIZE_STRIDE 18
#define CHOCOBO_PRIZE_NAME_LEN 18
#elif defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define CHOCOBO_PRIZE_STRIDE 17
#define CHOCOBO_PRIZE_NAME_LEN 17
#else
#define CHOCOBO_PRIZE_STRIDE 16
#define CHOCOBO_PRIZE_NAME_LEN 16
#endif

extern u8 g_ChocoboPrizeNames[][CHOCOBO_PRIZE_STRIDE];

extern const SVECTOR g_ChocoboZeroRot;
extern const VECTOR g_ChocoboInitPos;
extern const RECT g_ChocoboClearRect;
extern const RECT g_ChocoboTextureRect;
extern const RECT g_ChocoboBackgroundRect;
extern s32 g_ChocoboBssStart;
extern s32 g_ChocoboBssEnd;
// Ranges of the random speeds of the rivals in each class.
typedef struct {
    s16 dash, dashRange;
    s16 run, runRange;
} ChocoboClassSpeed;

extern ChocoboClassSpeed g_ChocoboClassSpeeds[4];
extern u8 g_ChocoboTeiohName[8];
extern s16 g_ChocoboState0;
extern s16 g_ChocoboState1;
extern s16 g_ChocoboState2;
extern POLY_FT4 g_ChocoboCourseMapTemplate;
extern POLY_FT4 g_ChocoboGaugeFrameTemplate;
void ChocoboLoadMusic(void);
void ChocoboLoadTrackData(s32 course, s32 bg);
void ChocoboInitModels(FieldModelData* data, s32 course);
void ChocoboInitTrackProps(void);

s32 ChocoboCalcAngle(s16 x, s16 y);
s32 ChocoboCalcAngleToPoint(SVECTOR* from, SVECTOR* to);
void ChocoboApplyItemEffect(s32 id, s32 effect);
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
void ChocoboUpdateRacer(s16 id);
void ChocoboMoveRacer(s16 id);
void ChocoboUpdateRacerAi(s32 mode);
void ChocoboSetNodeStep(s16 node);

// Display of the race.
extern SPRT g_ChocoboPlaceSprites[NUM_CHOCOBO];
extern SPRT g_ChocoboMountSprites[NUM_CHOCOBO];
extern s32 g_ChocoboMoodFrames[5];
extern s32 g_ChocoboFinishFrames[7];
extern SPRT g_ChocoboSkipSprites[2];
extern POLY_FT4 g_ChocoboManualSign;
extern POLY_FT4 g_ChocoboAutoSign;
extern s32 g_ChocoboPlaceY[NUM_CHOCOBO];

#endif
