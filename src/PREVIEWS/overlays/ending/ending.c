//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libgpu.h>
#include <libcd.h>
#include <psxsdk/inline_o.h>
#include "disc_files.h"

#ifdef ENDING_INTERNATIONAL
#define FILE_BUFFER 0x800D0000
#ifdef RETAIL_JP_INT
#define TIM_BUFFER 0x80180000
#else
#define TIM_BUFFER 0x80120000
#endif
#define MOVIE_BUFFER 0x801A0000
#else
#define FILE_BUFFER 0x80100000
#define TIM_BUFFER 0x800E0000
#define MOVIE_BUFFER 0x80180000
#endif
#define PRIM_BUFFER 0x801F0000

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define SPRITE_TASK_ID 4
#define SPRITE_TASK_PRIO 0x80

// The staff roll scrolls between two black bars.
#define ROLL_BAR_HEIGHT 40
#define ROLL_BOTTOM 200
#if defined(ENDING_INTERNATIONAL) && !defined(RETAIL_JP_INT)
#define ENDING_WESTERN
#endif
#ifdef RETAIL_JP_INT
#define ROLL_LINE_X 32
#else
#define ROLL_LINE_X 24
#endif

#if defined(RETAIL_PAL) || defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES)
#define ENDING_PAL
#define PAL_SCREEN_Y 24
#endif

enum {
    ENDING_NODE_SENTINEL = 1,
    ENDING_NODE_NEW = 2,
    ENDING_NODE_RUNNING = 4,
    ENDING_NODE_PAUSED = 8,
    ENDING_NODE_DEAD = 0x10,
};

enum {
    ENDING_SPR_ACTIVE = 1,
    ENDING_SPR_ANIMATED = 2,
    ENDING_SPR_LOOPING = 4,
    ENDING_SPR_FADING = 8,
    ENDING_SPR_MOVING = 0x10,
    ENDING_SPR_BLEND_MASK = 0x6000,
    ENDING_SPR_SEMITRANS = 0x8000,
};

typedef struct EndingNode {
    struct EndingNode* prev;
    struct EndingNode* next;
    void (*fn)(struct EndingNode*);
    u16 id;
    u8 state;
    u8 prio;
} EndingNode;

typedef struct EndingObj {
    struct EndingObj* parent;
    u_long child;
    MATRIX mtx;
    VECTOR scale;
    SVECTOR rot;
    SVECTOR pos;
} EndingObj;

typedef struct {
    EndingObj obj;
    s32 pad;
} EndingBody;

typedef struct {
    u16 flags;
    s16 timer;
    s16 speed;
    u16 delay;
    u16 frame;
    u16 pad0;
    void* anim;
    u8 r;
    u8 g;
    u8 b;
    u8 pad1;
    u8 dr;
    u8 dg;
    u8 db;
    u8 pad2;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 pad3;
    EndingBody body;
    s32 fixedX;
    s32 fixedY;
    s32 fixedZ;
    u8 pad4[4];
    VECTOR target;
} EndingSprite;

typedef struct {
    u8 pad0;
    u8 delay;
    u16 pad1;
    u16 originY;
    u16 originX;
} EndingFrameHeader;

typedef struct {
    u8 x;
    u8 y;
    u8 u;
    u8 v;
    u16 w;
    u16 h;
    u16 tpage;
    u16 clut;
} EndingFramePart;

s32 EndingOpHalt(void);
s32 EndingOpLoadFile(void);
s32 EndingOpLoadFileLzsAsync(void);
s32 EndingOpWaitCdIdle(void);
s32 EndingOpLoadTim(void);
s32 EndingOpLoadTimLzs(void);
s32 EndingOpPlayMovie(void);
s32 EndingOpWaitCdIdle2(void);
s32 EndingOpSetResolution(void);
s32 EndingOpSetDispMask(void);
s32 EndingOpWaitFrames(void);
s32 EndingOpStartFixedSprites(void);
s32 EndingOpStopSpriteTask(void);
s32 EndingOpSetLoopingSprite(void);
s32 EndingOpJumpBack(void);
s32 EndingOpFadeSprite(void);
s32 EndingOpSetVSyncMode(void);
s32 EndingOpStartStaffRoll(void);
s32 EndingOpAddStaffRollLine(void);
s32 EndingOpEnd(void);
s32 EndingOpStartMovingSprites(void);
s32 EndingOpSetSprite(void);
s32 EndingOpHideSprite(void);
s32 EndingOpMoveSprite(void);
s32 EndingOpPlayMusic(void);
s32 EndingOpWaitCdState8(void);
s32 EndingOpAkaoCommand(void);
s32 EndingOpWaitMovieFrame(void);
static void EndingLoadTim(void* addr, s16* tpage, s16* clut);
static s32 EndingSpriteStepToward(EndingObj* obj, VECTOR* target, VECTOR* out, s32 speed);
static void EndingInsertNode(EndingNode* newNode, s16 id, u8 prio, void (*fn)(EndingNode*));
static void EndingTaskFixedSprites(void);
static void SetGameResolution(s32 w, s32 h, s32 dist, u8 r, u8 g, u8 b);
static s32 StartFrame(s32 sync);
static void EndingInitNodes(void);
static void EndingInitScriptPc(s16* script);
static void EndingExecuteScript(void);
static void EndingRunNodes(void);
static void EndingSpriteMove(EndingSprite* spr);
static void EndingSpriteFade(EndingSprite* spr);
static POLY_FT4* EndingSpriteDraw(void* ot, s32 unused, POLY_FT4* prim, EndingSprite* spr);
static void EndingTaskStaffRoll(void);
static void EndingSpriteAnimate(EndingSprite* spr);
static void EndingRemoveNodeFromList(EndingNode* node);
static EndingNode* EndingFindNodeById(s16 id);

#ifdef ENDING_INTERNATIONAL
extern s16 script_intro_credits[];
extern s16 script_ending_credits[];
extern s32 g_endingOpcodeFirstRun;
extern s32 g_endingScriptFrameFinished;
extern s32 g_endingFiles[6];
extern s32 g_endingWaitFrames;
extern s32 (*g_endingOpcodeHandlers[])(void);
extern OT_TYPE g_endingFadeOutOT[2];
extern TILE g_endingFadeOutTile[2];
extern DR_MODE g_endingFadeOutDrMode[2];
#else
s16 script_intro_credits[2954] = {
    8, 320, 240, 512, 0, 0, 64, 16, 2, 10, 30, 9, 1, 26, 192, 127, 0, 1, 2, 3, 20, 5, 21, 21, 0, -24575, 22, 0, 68,
    108, 0, 0, 0, 0, 15, 0, 32, 128, 10, 152, 15, 0, 32, 0, 10, 32, 10, 60, 24, 16, 10, 60, 22, 0, 5, 0, 5, 1, 5, 2,
    5, 3, 5, 4, 5, 5, 5, 6, 5, 7, 5, 17, 5, 18, 21, 29, -24575, 19, 0, 0, 0, 0, 0, 0, 0, 21, 30, -24575, 20, 0, 255,
    0, 0, 0, 0, 0, 15, 29, 32, 128, 15, 30, 32, 128, 10, 30, 21, 0, -24575, 8, 0, 368, 16, 0, 128, 128, 128, 21, 1,
    -24575, 8, 1, 48, -304, 0, 128, 128, 128, 21, 2, -16383, 8, 0, -591, 17, 0, 64, 64, 64, 21, 3, -16383, 8, 1, 49,
    657, 0, 64, 64, 64, 23, 0, 48, 16, 0, 8192, 23, 1, 48, 16, 0, 8192, 23, 2, 49, 17, 0, 16384, 23, 3, 49, 17, 0,
    16384, 10, 120, 21, 4, -24575, 8, 2, 16, 480, 0, 128, 128, 128, 21, 5, -24575, 8, 3, -304, 160, 0, 128, 128, 128,
    21, 6, -16383, 8, 2, 17, -479, 0, 64, 64, 64, 21, 7, -16383, 8, 3, 657, 161, 0, 64, 64, 64, 23, 4, 16, 160, 0,
    8192, 23, 5, 16, 160, 0, 8192, 23, 6, 17, 161, 0, 16384, 23, 7, 17, 161, 0, 16384, 10, 40, 15, 0, 32, 0, 15, 1,
    32, 0, 15, 2, 32, 0, 15, 3, 32, 0, 10, 80, 21, 0, -24575, 8, 4, -304, 16, 0, 128, 128, 128, 21, 1, -24575, 8, 5,
    16, -304, 0, 128, 128, 128, 21, 2, -16383, 8, 4, 657, 17, 0, 64, 64, 64, 21, 3, -16383, 8, 5, 17, 657, 0, 64, 64,
    64, 23, 0, 16, 16, 0, 8192, 23, 1, 16, 16, 0, 8192, 23, 2, 17, 17, 0, 16384, 23, 3, 17, 17, 0, 16384, 10, 40, 15,
    4, 32, 0, 15, 5, 32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575, 8, 6, 48, 480, 0, 128, 128, 128, 21,
    5, -24575, 8, 7, 368, 160, 0, 128, 128, 128, 21, 6, -16383, 8, 6, 49, -479, 0, 64, 64, 64, 21, 7, -16383, 8, 7,
    -591, 161, 0, 64, 64, 64, 23, 4, 48, 160, 0, 8192, 23, 5, 48, 160, 0, 8192, 23, 6, 49, 161, 0, 16384, 23, 7, 49,
    161, 0, 16384, 10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15, 3, 32, 0, 10, 80, 21, 0, -24575, 9, 0, 368,
    16, 0, 128, 128, 128, 21, 1, -24575, 9, 1, 48, -304, 0, 128, 128, 128, 21, 2, -16383, 9, 0, -591, 17, 0, 64, 64,
    64, 21, 3, -16383, 9, 1, 49, 657, 0, 64, 64, 64, 23, 0, 48, 16, 0, 8192, 23, 1, 48, 16, 0, 8192, 23, 2, 49, 17,
    0, 16384, 23, 3, 49, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5, 32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4,
    -24575, 9, 2, 16, 480, 0, 128, 128, 128, 21, 5, -24575, 9, 3, -304, 160, 0, 128, 128, 128, 21, 6, -16383, 9, 2,
    17, -479, 0, 64, 64, 64, 21, 7, -16383, 9, 3, 657, 161, 0, 64, 64, 64, 23, 4, 16, 160, 0, 8192, 23, 5, 16, 160,
    0, 8192, 23, 6, 17, 161, 0, 16384, 23, 7, 17, 161, 0, 16384, 10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0,
    15, 3, 32, 0, 10, 80, 21, 0, -24575, 9, 4, -304, 16, 0, 128, 128, 128, 21, 1, -24575, 9, 5, 16, -304, 0, 128,
    128, 128, 21, 2, -16383, 9, 4, 657, 17, 0, 64, 64, 64, 21, 3, -16383, 9, 5, 17, 657, 0, 64, 64, 64, 23, 0, 16,
    16, 0, 8192, 23, 1, 16, 16, 0, 8192, 23, 2, 17, 17, 0, 16384, 23, 3, 17, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15,
    5, 32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575, 9, 6, 48, 480, 0, 128, 128, 128, 21, 5, -24575, 9,
    7, 368, 160, 0, 128, 128, 128, 21, 6, -16383, 9, 6, 49, -479, 0, 64, 64, 64, 21, 7, -16383, 9, 7, -591, 161, 0,
    64, 64, 64, 23, 4, 48, 160, 0, 8192, 23, 5, 48, 160, 0, 8192, 23, 6, 49, 161, 0, 16384, 23, 7, 49, 161, 0, 16384,
    10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15, 3, 32, 0, 10, 80, 21, 0, -24575, 10, 0, 368, 16, 0, 128,
    128, 128, 21, 1, -24575, 10, 1, 48, -304, 0, 128, 128, 128, 21, 2, -16383, 10, 0, -591, 17, 0, 64, 64, 64, 21, 3,
    -16383, 10, 1, 49, 657, 0, 64, 64, 64, 23, 0, 48, 16, 0, 8192, 23, 1, 48, 16, 0, 8192, 23, 2, 49, 17, 0, 16384,
    23, 3, 49, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5, 32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575,
    10, 2, 16, 480, 0, 128, 128, 128, 21, 5, -24575, 10, 3, -304, 160, 0, 128, 128, 128, 21, 6, -16383, 10, 2, 17,
    -479, 0, 64, 64, 64, 21, 7, -16383, 10, 3, 657, 161, 0, 64, 64, 64, 23, 4, 16, 160, 0, 8192, 23, 5, 16, 160, 0,
    8192, 23, 6, 17, 161, 0, 16384, 23, 7, 17, 161, 0, 16384, 10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15,
    3, 32, 0, 10, 80, 21, 0, -24575, 10, 4, -304, 16, 0, 128, 128, 128, 21, 1, -24575, 10, 5, 16, -304, 0, 128, 128,
    128, 21, 2, -16383, 10, 4, 657, 17, 0, 64, 64, 64, 21, 3, -16383, 10, 5, 17, 657, 0, 64, 64, 64, 23, 0, 16, 16,
    0, 8192, 23, 1, 16, 16, 0, 8192, 23, 2, 17, 17, 0, 16384, 23, 3, 17, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5,
    32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575, 10, 6, 48, 480, 0, 128, 128, 128, 21, 5, -24575, 10, 7,
    368, 160, 0, 128, 128, 128, 21, 6, -16383, 10, 6, 49, -479, 0, 64, 64, 64, 21, 7, -16383, 10, 7, -591, 161, 0,
    64, 64, 64, 23, 4, 48, 160, 0, 8192, 23, 5, 48, 160, 0, 8192, 23, 6, 49, 161, 0, 16384, 23, 7, 49, 161, 0, 16384,
    10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15, 3, 32, 0, 10, 80, 21, 0, -24575, 11, 0, 368, 16, 0, 128,
    128, 128, 21, 1, -24575, 11, 1, 48, -304, 0, 128, 128, 128, 21, 2, -16383, 11, 0, -591, 17, 0, 64, 64, 64, 21, 3,
    -16383, 11, 1, 49, 657, 0, 64, 64, 64, 23, 0, 48, 16, 0, 8192, 23, 1, 48, 16, 0, 8192, 23, 2, 49, 17, 0, 16384,
    23, 3, 49, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5, 32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575,
    11, 2, 16, 480, 0, 128, 128, 128, 21, 5, -24575, 11, 3, -304, 160, 0, 128, 128, 128, 21, 6, -16383, 11, 2, 17,
    -479, 0, 64, 64, 64, 21, 7, -16383, 11, 3, 657, 161, 0, 64, 64, 64, 23, 4, 16, 160, 0, 8192, 23, 5, 16, 160, 0,
    8192, 23, 6, 17, 161, 0, 16384, 23, 7, 17, 161, 0, 16384, 10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15,
    3, 32, 0, 10, 80, 21, 0, -24575, 11, 4, -304, 16, 0, 128, 128, 128, 21, 1, -24575, 11, 5, 16, -304, 0, 128, 128,
    128, 21, 2, -16383, 11, 4, 657, 17, 0, 64, 64, 64, 21, 3, -16383, 11, 5, 17, 657, 0, 64, 64, 64, 23, 0, 16, 16,
    0, 8192, 23, 1, 16, 16, 0, 8192, 23, 2, 17, 17, 0, 16384, 23, 3, 17, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5,
    32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575, 11, 6, 48, 480, 0, 128, 128, 128, 21, 5, -24575, 11, 7,
    368, 160, 0, 128, 128, 128, 21, 6, -16383, 11, 6, 49, -479, 0, 64, 64, 64, 21, 7, -16383, 11, 7, -591, 161, 0,
    64, 64, 64, 23, 4, 48, 160, 0, 8192, 23, 5, 48, 160, 0, 8192, 23, 6, 49, 161, 0, 16384, 23, 7, 49, 161, 0, 16384,
    10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15, 3, 32, 0, 10, 80, 21, 0, -24575, 12, 0, 368, 16, 0, 128,
    128, 128, 21, 1, -24575, 12, 1, 48, -304, 0, 128, 128, 128, 21, 2, -16383, 12, 0, -591, 17, 0, 64, 64, 64, 21, 3,
    -16383, 12, 1, 49, 657, 0, 64, 64, 64, 23, 0, 48, 16, 0, 8192, 23, 1, 48, 16, 0, 8192, 23, 2, 49, 17, 0, 16384,
    23, 3, 49, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5, 32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575,
    12, 2, 16, 480, 0, 128, 128, 128, 21, 5, -24575, 12, 3, -304, 160, 0, 128, 128, 128, 21, 6, -16383, 12, 2, 17,
    -479, 0, 64, 64, 64, 21, 7, -16383, 12, 3, 657, 161, 0, 64, 64, 64, 23, 4, 16, 160, 0, 8192, 23, 5, 16, 160, 0,
    8192, 23, 6, 17, 161, 0, 16384, 23, 7, 17, 161, 0, 16384, 10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15,
    3, 32, 0, 10, 80, 21, 8, -24575, 12, 4, -304, 16, 0, 128, 128, 128, 21, 10, -16383, 12, 4, 657, 17, 0, 64, 64,
    64, 21, 9, -24575, 12, 5, 16, 336, 0, 128, 128, 128, 21, 11, -16383, 12, 5, 17, -623, 0, 64, 64, 64, 21, 13,
    -24575, 12, 6, -304, 16, 0, 128, 128, 128, 21, 12, -16383, 12, 6, 657, 17, 0, 64, 64, 64, 21, 15, -24575, 12, 7,
    16, -304, 0, 128, 128, 128, 21, 14, -16383, 12, 7, 17, 657, 0, 64, 64, 64, 23, 8, 16, 16, 0, 8192, 23, 10, 17,
    17, 0, 16384, 23, 9, 16, 16, 0, 8192, 23, 11, 17, 17, 0, 16384, 23, 13, 16, 16, 0, 8192, 23, 12, 17, 17, 0,
    16384, 23, 15, 16, 16, 0, 8192, 23, 14, 17, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5, 32, 0, 15, 6, 32, 0, 15,
    7, 32, 0, 10, 80, 21, 4, -24575, 13, 0, 48, 480, 0, 128, 128, 128, 21, 5, -24575, 13, 1, 368, 160, 0, 128, 128,
    128, 21, 6, -16383, 13, 0, 49, -479, 0, 64, 64, 64, 21, 7, -16383, 13, 1, -591, 161, 0, 64, 64, 64, 23, 4, 48,
    160, 0, 8192, 23, 5, 48, 160, 0, 8192, 23, 6, 49, 161, 0, 16384, 23, 7, 49, 161, 0, 16384, 10, 40, 15, 8, 32, 0,
    15, 9, 32, 0, 15, 10, 32, 0, 15, 11, 32, 0, 15, 12, 32, 0, 15, 13, 32, 0, 15, 14, 32, 0, 15, 15, 32, 0, 10, 76,
    22, 8, 22, 9, 22, 10, 22, 11, 22, 12, 22, 13, 22, 14, 22, 15, 21, 0, -24575, 13, 2, 368, 16, 0, 128, 128, 128,
    21, 1, -24575, 13, 3, 48, -304, 0, 128, 128, 128, 21, 2, -16383, 13, 2, -591, 17, 0, 64, 64, 64, 21, 3, -16383,
    13, 3, 49, 657, 0, 64, 64, 64, 23, 0, 48, 16, 0, 8192, 23, 1, 48, 16, 0, 8192, 23, 2, 49, 17, 0, 16384, 23, 3,
    49, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5, 32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575, 13, 4,
    16, 480, 0, 128, 128, 128, 21, 5, -24575, 13, 5, -304, 160, 0, 128, 128, 128, 21, 6, -16383, 13, 4, 17, -479, 0,
    64, 64, 64, 21, 7, -16383, 13, 5, 657, 161, 0, 64, 64, 64, 23, 4, 16, 160, 0, 8192, 23, 5, 16, 160, 0, 8192, 23,
    6, 17, 161, 0, 16384, 23, 7, 17, 161, 0, 16384, 10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15, 3, 32, 0,
    10, 80, 21, 0, -24575, 13, 6, -304, 16, 0, 128, 128, 128, 21, 1, -24575, 13, 7, 16, -304, 0, 128, 128, 128, 21,
    2, -16383, 13, 6, 657, 17, 0, 64, 64, 64, 21, 3, -16383, 13, 7, 17, 657, 0, 64, 64, 64, 23, 0, 16, 16, 0, 8192,
    23, 1, 16, 16, 0, 8192, 23, 2, 17, 17, 0, 16384, 23, 3, 17, 17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5, 32, 0, 15,
    6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575, 14, 0, 48, 480, 0, 128, 128, 128, 21, 5, -24575, 14, 1, 368, 160,
    0, 128, 128, 128, 21, 6, -16383, 14, 0, 49, -479, 0, 64, 64, 64, 21, 7, -16383, 14, 1, -591, 161, 0, 64, 64, 64,
    23, 4, 48, 160, 0, 8192, 23, 5, 48, 160, 0, 8192, 23, 6, 49, 161, 0, 16384, 23, 7, 49, 161, 0, 16384, 10, 40, 15,
    0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15, 3, 32, 0, 10, 80, 21, 0, -24575, 14, 2, 368, 16, 0, 128, 128, 128, 21,
    1, -24575, 14, 3, 48, -304, 0, 128, 128, 128, 21, 2, -16383, 14, 2, -591, 17, 0, 64, 64, 64, 21, 3, -16383, 14,
    3, 49, 657, 0, 64, 64, 64, 23, 0, 48, 16, 0, 8192, 23, 1, 48, 16, 0, 8192, 23, 2, 49, 17, 0, 16384, 23, 3, 49,
    17, 0, 16384, 10, 40, 15, 4, 32, 0, 15, 5, 32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 4, -24575, 14, 4, 16,
    480, 0, 128, 128, 128, 21, 5, -24575, 14, 5, -304, 160, 0, 128, 128, 128, 21, 6, -16383, 14, 4, 17, -479, 0, 64,
    64, 64, 21, 7, -16383, 14, 5, 657, 161, 0, 64, 64, 64, 23, 4, 16, 160, 0, 8192, 23, 5, 16, 160, 0, 8192, 23, 6,
    17, 161, 0, 16384, 23, 7, 17, 161, 0, 16384, 10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15, 3, 32, 0, 10,
    80, 21, 8, -24575, 14, 6, -304, 16, 0, 128, 128, 128, 21, 10, -16383, 14, 6, 657, 17, 0, 64, 64, 64, 21, 9,
    -24575, 15, 0, 16, -304, 0, 128, 128, 128, 21, 11, -16383, 15, 0, 17, 657, 0, 64, 64, 64, 21, 12, -24575, 15, 1,
    -304, 16, 0, 128, 128, 128, 21, 13, -16383, 15, 1, 657, 17, 0, 64, 64, 64, 23, 8, 16, 16, 0, 8192, 23, 10, 17,
    17, 0, 16384, 23, 9, 16, 16, 0, 8192, 23, 11, 17, 17, 0, 16384, 23, 12, 16, 16, 0, 8192, 23, 13, 17, 17, 0,
    16384, 10, 40, 15, 4, 32, 0, 15, 5, 32, 0, 15, 6, 32, 0, 15, 7, 32, 0, 10, 80, 21, 0, -24575, 15, 2, 368, 144, 0,
    128, 128, 128, 21, 2, -16383, 15, 2, -593, 145, 0, 64, 64, 64, 21, 1, -24575, 15, 3, 48, 464, 0, 128, 128, 128,
    21, 3, -16383, 15, 3, 49, -495, 0, 64, 64, 64, 21, 4, -24575, 15, 4, 368, 144, 0, 128, 128, 128, 21, 5, -16383,
    15, 4, -591, 145, 0, 64, 64, 64, 23, 0, 48, 144, 0, 8192, 23, 2, 49, 145, 0, 16384, 23, 1, 48, 144, 0, 8192, 23,
    3, 49, 145, 0, 16384, 23, 4, 48, 144, 0, 8192, 23, 5, 49, 145, 0, 16384, 10, 40, 15, 8, 32, 0, 15, 9, 32, 0, 15,
    10, 32, 0, 15, 11, 32, 0, 15, 12, 32, 0, 15, 13, 32, 0, 10, 80, 21, 8, -24575, 15, 5, 48, -304, 0, 128, 128, 128,
    21, 10, -16383, 15, 5, 49, 657, 0, 64, 64, 64, 21, 9, -24575, 15, 6, 368, 16, 0, 128, 128, 128, 21, 11, -16383,
    15, 6, 689, 17, 0, 64, 64, 64, 21, 12, -24575, 15, 7, 48, -304, 0, 128, 128, 128, 21, 13, -16383, 15, 7, 49, 657,
    0, 64, 64, 64, 23, 8, 48, 16, 0, 8192, 23, 10, 49, 17, 0, 16384, 23, 9, 48, 16, 0, 8192, 23, 11, 49, 17, 0,
    16384, 23, 12, 48, 16, 0, 8192, 23, 13, 49, 17, 0, 16384, 10, 40, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15,
    3, 32, 0, 15, 4, 32, 0, 15, 5, 32, 0, 10, 120, 15, 8, 32, 0, 15, 9, 32, 0, 15, 10, 32, 0, 15, 11, 32, 0, 15, 12,
    32, 0, 15, 13, 32, 0, 10, 80, 21, 0, -24575, 22, 1, 16, 24, 0, 0, 0, 0, 16, 4, 6, 19, 25, 15, 29, 32, 0, 15, 30,
    32, 0, 15, 0, 32, 128, 7, 16, 0, 10, 60, 21, 1, -24575, 22, 2, 88, 190, 0, 0, 0, 0, 15, 1, 32, 128, 10, 600, 15,
    0, 32, 0, 15, 1, 32, 0, 26, 193, 60, 0, 10, 60, 12, 26, 240, 0, 0, 19,
};
s16 script_ending_credits[1394] = {
    26, 192, 127, 0, 1, 0, 8, 640, 240, 512, 0, 0, 0, 16, 3, 3, 9, 1, 6, 29, 27, 615, 24, 50, 7, 16, 0, 8, 320, 240,
    512, 0, 0, 0, 9, 1, 11, 13, 0, 0, 24, 51, 5, 1, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 2, 15, 0, 32,
    128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 3, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 4, 15, 0, 32, 128,
    10, 307, 15, 0, 32, 0, 10, 32, 5, 5, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 6, 15, 0, 32, 128, 10,
    307, 15, 0, 32, 0, 10, 32, 5, 7, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 8, 15, 0, 32, 128, 10, 307,
    15, 0, 32, 0, 10, 32, 5, 9, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 10, 15, 0, 32, 128, 10, 307, 15, 0,
    32, 0, 10, 32, 5, 11, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 12, 15, 0, 32, 128, 10, 307, 15, 0, 32,
    0, 10, 32, 5, 13, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 14, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0,
    10, 32, 5, 15, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 16, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10,
    32, 5, 17, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 18, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32,
    5, 19, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 20, 15, 0, 32, 128, 10, 322, 15, 0, 32, 0, 10, 32, 5,
    21, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 22, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 23,
    15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 24, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 25, 15,
    0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 26, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 27, 15, 0,
    32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 28, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 29, 15, 0, 32,
    128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 30, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 31, 15, 0, 32, 128,
    10, 307, 15, 0, 32, 0, 10, 32, 5, 32, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 33, 15, 0, 32, 128, 10,
    307, 15, 0, 32, 0, 10, 32, 5, 34, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 35, 15, 0, 32, 128, 10, 307,
    15, 0, 32, 0, 10, 32, 5, 36, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 37, 15, 0, 32, 128, 10, 307, 15,
    0, 32, 0, 10, 32, 5, 38, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 39, 15, 0, 32, 128, 10, 307, 15, 0,
    32, 0, 10, 32, 5, 40, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 41, 15, 0, 32, 128, 10, 307, 15, 0, 32,
    0, 10, 32, 5, 42, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 43, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0,
    10, 32, 5, 44, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 45, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10,
    32, 5, 46, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 47, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32,
    5, 48, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 5, 49, 15, 0, 32, 128, 10, 307, 15, 0, 32, 0, 10, 32, 12,
    16, 2, 1, 1, 3, 17, 10, 90, 5, 13, 18, 0, 0, 10, 150, 18, 0, 1, 10, 115, 5, 14, 18, 1, 0, 10, 110, 18, 1, 1, 10,
    220, 5, 15, 18, 2, 0, 10, 180, 5, 16, 18, 3, 0, 10, 120, 18, 3, 1, 10, 160, 5, 17, 18, 4, 0, 10, 120, 5, 18, 18,
    5, 0, 10, 70, 18, 5, 1, 10, 190, 18, 5, 2, 10, 120, 5, 19, 18, 6, 0, 10, 90, 18, 6, 1, 10, 150, 18, 6, 2, 10, 60,
    5, 20, 18, 7, 0, 10, 60, 18, 7, 1, 10, 200, 18, 7, 2, 10, 60, 18, 7, 3, 10, 60, 5, 21, 18, 8, 0, 10, 70, 18, 8,
    1, 10, 100, 18, 8, 2, 10, 80, 18, 8, 4, 10, 70, 18, 8, 5, 10, 70, 5, 22, 18, 9, 0, 10, 90, 18, 9, 1, 10, 200, 18,
    9, 2, 10, 140, 5, 23, 18, 10, 0, 10, 190, 5, 24, 18, 11, 0, 10, 200, 5, 25, 18, 12, 0, 10, 360, 12, 16, 0, 20, 5,
    27, 21, 0, 1, 28, 0, 40, 100, 0, 0, 0, 0, 15, 0, 32, 128, 10, 4, 21, 1, 1, 28, 1, 40, 100, 0, 0, 0, 0, 15, 1, 32,
    128, 10, 4, 21, 2, 1, 28, 2, 40, 100, 0, 0, 0, 0, 15, 2, 32, 128, 10, 4, 21, 3, 1, 28, 3, 40, 100, 0, 0, 0, 0,
    15, 3, 32, 128, 10, 4, 21, 4, 1, 28, 4, 40, 100, 0, 0, 0, 0, 15, 4, 32, 128, 10, 4, 21, 5, 1, 28, 5, 40, 100, 0,
    0, 0, 0, 15, 5, 32, 128, 10, 4, 21, 6, 1, 28, 6, 40, 100, 0, 0, 0, 0, 15, 6, 32, 128, 10, 4, 21, 7, 1, 28, 7, 40,
    100, 0, 0, 0, 0, 15, 7, 32, 128, 10, 4, 21, 8, 1, 28, 8, 40, 100, 0, 0, 0, 0, 15, 8, 32, 128, 10, 4, 21, 9, 1,
    28, 9, 40, 100, 0, 0, 0, 0, 15, 9, 32, 128, 10, 4, 21, 10, 1, 28, 10, 40, 100, 0, 0, 0, 0, 15, 10, 32, 128, 10,
    4, 21, 11, 1, 28, 11, 40, 100, 0, 0, 0, 0, 15, 11, 32, 128, 10, 4, 21, 12, 1, 28, 12, 40, 100, 0, 0, 0, 0, 15,
    12, 32, 128, 10, 4, 21, 13, 1, 28, 13, 40, 100, 0, 0, 0, 0, 15, 13, 32, 128, 10, 4, 21, 14, 1, 28, 14, 40, 100,
    0, 0, 0, 0, 15, 14, 32, 128, 10, 4, 21, 16, 1, 28, 16, 40, 100, 0, 0, 0, 0, 15, 16, 32, 128, 10, 4, 21, 15, 1,
    28, 15, 40, 100, 0, 0, 0, 0, 15, 15, 32, 128, 10, 4, 21, 17, 1, 28, 17, 40, 100, 0, 0, 0, 0, 15, 17, 32, 128, 10,
    4, 21, 18, 1, 28, 18, 40, 100, 0, 0, 0, 0, 15, 18, 32, 128, 10, 4, 21, 19, 1, 28, 19, 40, 100, 0, 0, 0, 0, 15,
    19, 32, 128, 10, 4, 21, 20, 1, 28, 20, 40, 100, 0, 0, 0, 0, 15, 20, 32, 128, 10, 34, 21, 21, 1, 28, 21, 116, 170,
    0, 128, 128, 128, 10, 120, 15, 0, 32, 0, 15, 1, 32, 0, 15, 2, 32, 0, 15, 3, 32, 0, 15, 4, 32, 0, 15, 5, 32, 0,
    15, 6, 32, 0, 15, 7, 32, 0, 15, 8, 32, 0, 15, 9, 32, 0, 15, 10, 32, 0, 15, 11, 32, 0, 15, 12, 32, 0, 15, 13, 32,
    0, 15, 14, 32, 0, 15, 15, 32, 0, 15, 16, 32, 0, 15, 17, 32, 0, 15, 18, 32, 0, 15, 19, 32, 0, 15, 20, 32, 0, 15,
    21, 32, 0, 10, 32, 12, 8, 640, 240, 512, 0, 0, 0, 16, 3, 9, 1, 6, 26, 7, 16, 1, 10, 1800, 0,
};
s32 g_endingOpcodeFirstRun = 1;
s32 g_endingScriptFrameFinished = 0;
s32 g_endingFiles[6] = {
    DISC_FILE(MOVIE_STAFF),
    DISC_FILE(MOVIE_STAFF2),
    DISC_FILE(MOVIE_OPENING),
};
s32 g_endingWaitFrames = 0;
s32 (*g_endingOpcodeHandlers[])(void) = {
    EndingOpHalt,
    EndingOpLoadFile,
    EndingOpLoadFileLzsAsync,
    EndingOpWaitCdIdle,
    EndingOpLoadTim,
    EndingOpLoadTimLzs,
    EndingOpPlayMovie,
    EndingOpWaitCdIdle2,
    EndingOpSetResolution,
    EndingOpSetDispMask,
    EndingOpWaitFrames,
    EndingOpStartFixedSprites,
    EndingOpStopSpriteTask,
    EndingOpSetLoopingSprite,
    EndingOpJumpBack,
    EndingOpFadeSprite,
    EndingOpSetVSyncMode,
    EndingOpStartStaffRoll,
    EndingOpAddStaffRollLine,
    EndingOpEnd,
    EndingOpStartMovingSprites,
    EndingOpSetSprite,
    EndingOpHideSprite,
    EndingOpMoveSprite,
    EndingOpPlayMusic,
    EndingOpWaitCdState8,
    EndingOpAkaoCommand,
    EndingOpWaitMovieFrame,
};
OT_TYPE g_endingFadeOutOT[2];
TILE g_endingFadeOutTile[2];
DR_MODE g_endingFadeOutDrMode[2];
u8 g_endingFadeWork[80];
#endif
void* g_endingMovieBuffer;
s16* g_endingScriptPc;
EndingSprite g_endingSprites[32];
EndingNode g_endingNode4;
TILE g_endingClearTile1[2];
TILE g_endingClearTile2[2];
#ifdef ENDING_INTERNATIONAL
#define NUM_STARS 256
EndingBody g_endingCamera;
EndingBody g_endingStars[NUM_STARS];
LINE_G2 g_endingStarLines[2][NUM_STARS];
VECTOR g_endingCamUp;
SVECTOR g_endingCamTarget;
OT_TYPE g_endingStarOT[2][NUM_STARS];
#endif
DRAWENV g_endingDrawEnvs[2];
DISPENV g_endingDispEnvs[2];
u32 g_endingPad0KeysReleased;
u32 g_endingPad1KeysReleased;
EndingNode g_endingNode0;
EndingNode g_endingNode1;
OT_TYPE* g_endingCurOT;
u32 g_endingPad0KeysPressed;
u32 g_endingPad1KeysPressed;
u32 g_endingPad0Keys;
u32 g_endingPad1Keys;
void* g_endingNextPrim;
OT_TYPE g_endingOT[2];
s32 g_endingDbIndex;
s32 g_endingVSyncMode;
s32 g_endingInProgress;

#ifdef ENDING_WESTERN
#include "../../../retail/ending/ending_logo.inc"
#endif

void ENDING_Loop(s32 isEndCredits) {
    u8 unused[0x100]; // the original reserves this space
    RECT rect;
    s16 col;
    TILE* tile;
    s32 h = 480;

    while (1) {
        SetGameResolution(SCREEN_WIDTH, SCREEN_HEIGHT, 512, 0, 0, 0);
        if (isEndCredits) {
            rect.x = 0;
            rect.y = 0;
            rect.w = 960;
            rect.h = h;
        } else {
            rect.x = 0;
            rect.y = 0;
            rect.w = h;
            rect.h = h;
        }
        ClearImage(&rect, 0, 0, 0);
        while (DrawSync(1)) {
        }
        EndingInitNodes();
        g_endingVSyncMode = 0;
        g_endingNextPrim = (void*)PRIM_BUFFER;
        if (isEndCredits) {
            EndingInitScriptPc(script_ending_credits);
        } else {
            EndingInitScriptPc(script_intro_credits);
        }
        g_endingInProgress = 1;
        while (g_endingInProgress) {
            VSync(1);
            DrawSync(0);
            VSync(1);
            g_endingDbIndex = StartFrame(g_endingVSyncMode);
            if (g_endingDbIndex != 0) {
                g_endingNextPrim = (void*)PRIM_BUFFER;
            }
            rect.x = g_CurrentDrawEnv->clip.x;
            rect.y = g_CurrentDrawEnv->clip.y;
            if (g_CurrentDispEnv->isrgb24 == 0) {
                rect.w = g_CurrentDrawEnv->clip.w;
            } else {
                rect.w = g_CurrentDrawEnv->clip.w * 3 / 2;
            }
            rect.h = g_CurrentDrawEnv->clip.h;
            ClearImage(&rect, 0, 0, 0);
            DrawSync(0);
            VSync(1);
            if (SystemCdromReadChain() == 10) {
                SysMovieStartPlay();
            }
            ClearOTagR(&g_endingOT[g_endingDbIndex], 1);
            g_endingCurOT = &g_endingOT[g_endingDbIndex];
            EndingExecuteScript();
            EndingRunNodes();
            DrawOTag(&g_endingOT[g_endingDbIndex]);
            VSync(1);
            if (!isEndCredits) {
                if (g_endingPad0KeysPressed &
                    (PAD_START | PAD_SELECT | PAD_TRIANGLE | PAD_CIRCLE | PAD_CROSS | PAD_SQUARE)) {
                    goto fade_out;
                }
            }
        }
    }

fade_out:
    g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
    g_AkaoCmd.params[0] = 60;
    g_AkaoCmd.params[1] = 0;
    AkaoExec();
    for (col = 0; col < 255; col += 4) {
        g_endingDbIndex = StartFrame(g_endingVSyncMode);
        rect.x = g_CurrentDrawEnv->clip.x;
        rect.y = g_CurrentDrawEnv->clip.y;
        rect.w = g_CurrentDrawEnv->clip.w;
        rect.h = g_CurrentDrawEnv->clip.h;
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
        if (SystemCdromReadChain() == 10) {
            SysMovieStartPlay();
        }
        ClearOTagR(&g_endingOT[g_endingDbIndex], 1);
        g_endingCurOT = &g_endingOT[g_endingDbIndex];
        EndingRunNodes();
        DrawOTag(&g_endingOT[g_endingDbIndex]);
        ClearOTagR(&g_endingFadeOutOT[g_endingDbIndex], 1);
        SetTile(&g_endingFadeOutTile[g_endingDbIndex]);
        SetSemiTrans(&g_endingFadeOutTile[g_endingDbIndex], 1);
        setRGB0(&g_endingFadeOutTile[g_endingDbIndex], col, col, col);
        tile = &g_endingFadeOutTile[g_endingDbIndex];
        setXY0(tile, 0, 0);
        setWH(tile, SCREEN_WIDTH, SCREEN_HEIGHT);
        AddPrim(&g_endingFadeOutOT[g_endingDbIndex], tile);
        SetDrawMode(&g_endingFadeOutDrMode[g_endingDbIndex], 0, 0, GetTPage(2, 2, 0, 0), NULL);
        AddPrim(&g_endingFadeOutOT[g_endingDbIndex], &g_endingFadeOutDrMode[g_endingDbIndex]);
        DrawOTag(&g_endingFadeOutOT[g_endingDbIndex]);
    }
    VSync(4);
    ResetGraph(1);
}

static void EndingTaskFixedSprites(void) {
    u8 unused[0x100]; // the original reserves this space
    s32 i;

    for (i = 0; i < LEN(g_endingSprites); i++) {
        if (g_endingSprites[i].flags & ENDING_SPR_ACTIVE) {
            EndingSprite* e = &g_endingSprites[i];

            g_endingSprites[i].body.obj.pos.vx = 40;
            g_endingSprites[i].body.obj.pos.vy = 32;
            g_endingSprites[i].body.obj.pos.vz = 0;

            EndingSpriteAnimate(e);
            EndingSpriteFade(e);
            g_endingNextPrim = EndingSpriteDraw(g_endingCurOT, 0, g_endingNextPrim, e);
        }
    }
}

s32 EndingOpStartFixedSprites(void) {
    s32 i;

    for (i = 0; i < LEN(g_endingSprites); i++) {
        g_endingSprites[i].flags = 0;
        g_endingSprites[i].delay = 0;
        g_endingSprites[i].frame = 0;
        g_endingSprites[i].anim = NULL;
        g_endingSprites[i].body.obj.pos.vx = 0;
        g_endingSprites[i].body.obj.pos.vy = 0;
        g_endingSprites[i].body.obj.pos.vz = 0;
        g_endingSprites[i].r = 0;
        g_endingSprites[i].g = 0;
        g_endingSprites[i].b = 0;
    }

    EndingInsertNode(&g_endingNode4, SPRITE_TASK_ID, SPRITE_TASK_PRIO, EndingTaskFixedSprites);
    return 1;
}

s32 EndingOpSetLoopingSprite(void) {
    s32 id = *g_endingScriptPc++;
    s32 pack = *g_endingScriptPc++;

    g_endingSprites[id].flags = ENDING_SPR_ACTIVE | ENDING_SPR_ANIMATED | ENDING_SPR_LOOPING;
    g_endingSprites[id].delay = 0;
    g_endingSprites[id].frame = 0;
    g_endingSprites[id].anim = SysCdromGetPackPointer((void*)FILE_BUFFER, pack);
    g_endingSprites[id].body.obj.pos.vx = 0;
    g_endingSprites[id].body.obj.pos.vy = 0;
    g_endingSprites[id].body.obj.pos.vz = 0;
    g_endingSprites[id].r = 0;
    g_endingSprites[id].g = 0;
    g_endingSprites[id].b = 0;
    return 1;
}

s32 EndingOpFadeSprite(void) {
    s32 id = *g_endingScriptPc++;
    s32 steps = *g_endingScriptPc++;
    s32 target = *g_endingScriptPc++;
    s32 dr = (target - g_endingSprites[id].r) / steps;
    s32 dg = (target - g_endingSprites[id].g) / steps;
    s32 db = (target - g_endingSprites[id].b) / steps;

    g_endingSprites[id].timer = steps;
    g_endingSprites[id].r0 = target;
    g_endingSprites[id].g0 = target;
    g_endingSprites[id].b0 = target;
    g_endingSprites[id].flags |= ENDING_SPR_FADING;
    g_endingSprites[id].dr = dr;
    g_endingSprites[id].dg = dg;
    g_endingSprites[id].db = db;
    g_endingScriptFrameFinished = 1;
    return 1;
}

static void EndingTaskStaffRoll(void) {
    s32 i;

    AddPrim(g_endingCurOT, &g_endingClearTile1[g_endingDbIndex]);
    AddPrim(g_endingCurOT, &g_endingClearTile2[g_endingDbIndex]);
    for (i = 0; i < LEN(g_endingSprites); i++) {
        if (g_endingSprites[i].flags & ENDING_SPR_ACTIVE) {
            EndingSprite* e = &g_endingSprites[i];

            g_endingSprites[i].body.obj.pos.vy--;
#ifdef ENDING_WESTERN
            if (g_endingSprites[i].body.obj.pos.vy == -16) {
                g_endingSprites[i].flags = 0;
            }
#endif
            EndingSpriteAnimate(e);
            EndingSpriteFade(e);
            g_endingNextPrim = EndingSpriteDraw(g_endingCurOT, 0, g_endingNextPrim, e);
#ifndef ENDING_WESTERN
            if (g_endingSprites[i].body.obj.pos.vy == -200) {
                g_endingSprites[i].flags = 0;
            }
#endif
        }
    }
}

s32 EndingOpStartStaffRoll(void) {
    s32 i;
    s32 w;
    s32 h;
    s32 k;

    for (i = 0; i < LEN(g_endingSprites); i++) {
        g_endingSprites[i].flags = 0;
        g_endingSprites[i].delay = 0;
        g_endingSprites[i].frame = 0;
        g_endingSprites[i].anim = NULL;
        g_endingSprites[i].body.obj.pos.vx = 0;
        g_endingSprites[i].body.obj.pos.vy = 0;
        g_endingSprites[i].body.obj.pos.vz = 0;
        g_endingSprites[i].r = 0;
        g_endingSprites[i].g = 0;
        g_endingSprites[i].b = 0;
    }
    EndingInsertNode(&g_endingNode4, SPRITE_TASK_ID, SPRITE_TASK_PRIO, EndingTaskStaffRoll);

    w = SCREEN_WIDTH;
    h = ROLL_BAR_HEIGHT;
    for (k = 0; k < LEN(g_endingClearTile1); k++) {
        SetTile(&g_endingClearTile1[k]);
        SetTile(&g_endingClearTile2[k]);
        g_endingClearTile1[k].x0 = 0;
        g_endingClearTile1[k].y0 = 0;
        g_endingClearTile1[k].w = w;
        g_endingClearTile1[k].h = h;
        g_endingClearTile2[k].x0 = 0;
        g_endingClearTile2[k].y0 = ROLL_BOTTOM;
        g_endingClearTile2[k].w = w;
        g_endingClearTile2[k].h = h;
        g_endingClearTile1[k].r0 = 0;
        g_endingClearTile1[k].g0 = 0;
        g_endingClearTile1[k].b0 = 0;
        g_endingClearTile2[k].r0 = 0;
        g_endingClearTile2[k].g0 = 0;
        g_endingClearTile2[k].b0 = 0;
    }
    return 1;
}

s32 EndingOpAddStaffRollLine(void) {
    s32 i = 0;
    s32 c = 128;
    s32 pack = *g_endingScriptPc++;
    s32 frame = *g_endingScriptPc++;

    for (; i < LEN(g_endingSprites); i++) {
        if (g_endingSprites[i].flags & ENDING_SPR_ACTIVE) {
            continue;
        }
        g_endingSprites[i].flags = ENDING_SPR_ACTIVE;
        g_endingSprites[i].delay = 0;
        g_endingSprites[i].frame = frame;
        g_endingSprites[i].anim = SysCdromGetPackPointer((void*)FILE_BUFFER, pack);
        g_endingSprites[i].body.obj.pos.vx = ROLL_LINE_X;
        g_endingSprites[i].body.obj.pos.vy = ROLL_BOTTOM;
        g_endingSprites[i].body.obj.pos.vz = 0;
        g_endingSprites[i].r = c;
        g_endingSprites[i].g = c;
        g_endingSprites[i].b = c;
        return 1;
    }
    return 0;
}

static void EndingTaskMovingSprites(void) {
    s32 i;

    for (i = 0; i < LEN(g_endingSprites); i++) {
        if (g_endingSprites[i].flags & ENDING_SPR_ACTIVE) {
            EndingSprite* e = &g_endingSprites[i];

            EndingSpriteMove(e);
            EndingSpriteAnimate(e);
            EndingSpriteFade(e);
            g_endingNextPrim = EndingSpriteDraw(g_endingCurOT, 0, g_endingNextPrim, e);
        }
    }
}

s32 EndingOpStartMovingSprites(void) {
    s32 i;

    for (i = 0; i < LEN(g_endingSprites); i++) {
        g_endingSprites[i].flags = 0;
        g_endingSprites[i].delay = 0;
        g_endingSprites[i].frame = 0;
        g_endingSprites[i].anim = NULL;
        g_endingSprites[i].body.obj.pos.vx = 0;
        g_endingSprites[i].body.obj.pos.vy = 0;
        g_endingSprites[i].body.obj.pos.vz = 0;
        g_endingSprites[i].fixedX = 0;
        g_endingSprites[i].fixedY = 0;
        g_endingSprites[i].fixedZ = 0;
        g_endingSprites[i].r = 0;
        g_endingSprites[i].g = 0;
        g_endingSprites[i].b = 0;
    }
    EndingInsertNode(&g_endingNode4, SPRITE_TASK_ID, SPRITE_TASK_PRIO, EndingTaskMovingSprites);
    return 1;
}

s32 EndingOpSetSprite(void) {
    s32 id = *g_endingScriptPc++;
    s32 pack;
    s32 frame;

    g_endingSprites[id].flags = *g_endingScriptPc++;
    pack = *g_endingScriptPc++;
    frame = *g_endingScriptPc++;
    g_endingSprites[id].delay = 0;
    g_endingSprites[id].frame = frame;
    g_endingSprites[id].anim = SysCdromGetPackPointer((void*)FILE_BUFFER, pack);
    g_endingSprites[id].body.obj.pos.vx = g_endingSprites[id].fixedX = *g_endingScriptPc++;
    g_endingSprites[id].body.obj.pos.vy = g_endingSprites[id].fixedY = *g_endingScriptPc++;
    g_endingSprites[id].body.obj.pos.vz = g_endingSprites[id].fixedZ = *g_endingScriptPc++;
    g_endingSprites[id].r = *(u8*)g_endingScriptPc++;
    g_endingSprites[id].g = *(u8*)g_endingScriptPc++;
    g_endingSprites[id].b = *(u8*)g_endingScriptPc++;
    g_endingSprites[id].fixedX <<= 12;
    g_endingSprites[id].fixedY <<= 12;
    g_endingSprites[id].fixedZ <<= 12;
    return 1;
}

s32 EndingOpMoveSprite(void) {
    s32 id = *g_endingScriptPc++;

    g_endingSprites[id].flags |= ENDING_SPR_MOVING;
    g_endingSprites[id].target.vx = *g_endingScriptPc++;
    g_endingSprites[id].target.vy = *g_endingScriptPc++;
    g_endingSprites[id].target.vz = *g_endingScriptPc++;
    g_endingSprites[id].speed = *g_endingScriptPc++;
    return 1;
}

#ifdef ENDING_INTERNATIONAL
#include "../../../retail/ending/ending_starfield.inc"
#endif

static void EndingExecuteScript(void) {
    s16* pc;

    do {
        pc = g_endingScriptPc++;
        g_endingScriptFrameFinished = 0;
        if (g_endingOpcodeHandlers[*pc]() == 0) {
            g_endingScriptPc = pc;
            g_endingOpcodeFirstRun = 0;
        } else {
            g_endingOpcodeFirstRun = 1;
        }
    } while (g_endingScriptFrameFinished != 0);
}

static void EndingInitScriptPc(s16* script) { g_endingScriptPc = script; }

// Never done: the script stops here for good.
s32 EndingOpHalt(void) { return 0; }

s32 EndingOpLoadFile(void) {
    s32 idx = *g_endingScriptPc++;

    SystemLoadFileBySector(g_endingFiles[idx * 2 + FILE_SECTOR], g_endingFiles[idx * 2 + FILE_SIZE],
                           (u_long*)FILE_BUFFER, NULL);
    return 1;
}

s32 EndingOpLoadFileLzsAsync(void) {
    s32 idx = *g_endingScriptPc++;

    SysCdromStartLoadLzs(g_endingFiles[idx * 2 + FILE_SECTOR], g_endingFiles[idx * 2 + FILE_SIZE], (u_long*)FILE_BUFFER,
                         NULL);
    return 1;
}

s32 EndingOpWaitCdIdle(void) { return SysCdromGetOp() == 0; }

s32 EndingOpLoadTim(void) {
    s16 tpage;
    s16 clut;

    EndingLoadTim(SysCdromGetPackPointer((void*)FILE_BUFFER, *g_endingScriptPc++), &tpage, &clut);

    return 1;
}

s32 EndingOpLoadTimLzs(void) {
    s16 tpage;
    s16 clut;
    s32 id = *g_endingScriptPc++;

    if (g_endingOpcodeFirstRun) {
        SysCdromSetLzsExtract(SysCdromGetPackPointer((void*)FILE_BUFFER, id), (void*)TIM_BUFFER);
    }
    if (SysCdromContinueLzsExtract()) {
        return 0;
    }
    EndingLoadTim((void*)TIM_BUFFER, &tpage, &clut);
    return 1;
}

s32 EndingOpPlayMovie(void) {
    g_endingMovieBuffer = (void*)MOVIE_BUFFER;
    SysMoviePlay((void*)MOVIE_BUFFER, *g_endingScriptPc++);
    return 1;
}

s32 EndingOpWaitCdIdle2(void) { return SysCdromGetOp() == 0; }

s32 EndingOpSetResolution(void) {
    u8 unused[8]; // the original reserves this space
    s32 w = *g_endingScriptPc++;
    s32 h = *g_endingScriptPc++;
    s32 dist = *g_endingScriptPc++;
    s32 r = *(u8*)g_endingScriptPc++;
    s32 g = *(u8*)g_endingScriptPc++;

    SetGameResolution(w, h, dist, r, g, *(u8*)g_endingScriptPc++);
    StartFrame(0);
    return 1;
}

s32 EndingOpSetDispMask(void) {
    SetDispMask(*g_endingScriptPc++);
    return 1;
}

s32 EndingOpWaitFrames(void) {
    if (g_endingOpcodeFirstRun != 0) {
        g_endingWaitFrames = *g_endingScriptPc++;
    } else {
        g_endingScriptPc++;
    }
    return --g_endingWaitFrames == 0;
}

s32 EndingOpStopSpriteTask(void) {
    EndingRemoveNodeFromList(EndingFindNodeById(SPRITE_TASK_ID));
    return 1;
}

s32 EndingOpJumpBack(void) {
    s32 count = *g_endingScriptPc + 1;

    g_endingScriptPc -= count;
    return 1;
}

s32 EndingOpSetVSyncMode(void) {
    g_endingVSyncMode = *g_endingScriptPc++;
    return 1;
}

s32 EndingOpEnd(void) {
    g_endingInProgress = 0;
    return 1;
}

s32 EndingOpHideSprite(void) {
    g_endingSprites[*g_endingScriptPc++].flags = 0;
    return 1;
}

s32 EndingOpPlayMusic(void) {
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = (u_long)SysCdromGetPackPointer((void*)FILE_BUFFER, *g_endingScriptPc++);
    AkaoExec();

    return 1;
}

s32 EndingOpAkaoCommand(void) {
    g_AkaoCmd.opcode = *g_endingScriptPc++;
    g_AkaoCmd.params[0] = *g_endingScriptPc++;
    g_AkaoCmd.params[1] = *g_endingScriptPc++;
    AkaoExec();

    return 1;
}

s32 EndingOpWaitCdState8(void) { return SysCdromGetOp() == 8; }

s32 EndingOpWaitMovieFrame(void) {
    if (g_MovieFrameHeader->frameCount >= *g_endingScriptPc++) {
        return 1;
    }
    return 0;
}

static void EndingResetSystem(void) {
    StopCallback();
    ResetCallback();
    ResetGraph(0);
    PadInit(0);
    InitGeom();
    SpuInit();
    SysCdromInit();
}

static void EndingStopDrawing(void) {
    s32 res;
    while ((res = BreakDraw()) == -1) {
        VSync(0);
    }
    if (res != 0) {
        do {
        } while (IsIdleGPU(1) != 0);
    }
}

static void SetGameResolution(s32 w, s32 h, s32 dist, u8 r, u8 g, u8 b) {
    RECT rect;
    s32 y;
    s32 res;

    y = (h != 480) ? 240 : 0;

    while ((res = BreakDraw()) == -1) {
        VSync(0);
    }
    if (res != 0) {
        do {
        } while (IsIdleGPU(1) != 0);
    }

    ResetGraph(1);
    SetDispMask(0);
#ifdef ENDING_INTERNATIONAL
    SetGraphDebug(0);
    SetGeomOffset(w / 2, h / 2);
    SetGeomScreen(dist);
#endif
    SetDefDrawEnv(&g_endingDrawEnvs[0], 0, 0, w, h);
    SetDefDispEnv(&g_endingDispEnvs[0], 0, y, w, h);
    SetDefDrawEnv(&g_endingDrawEnvs[1], 0, y, w, h);
    SetDefDispEnv(&g_endingDispEnvs[1], 0, 0, w, h);
#ifdef ENDING_PAL
    g_endingDispEnvs[0].screen.y = g_endingDispEnvs[1].screen.y = PAL_SCREEN_Y;
#endif
    g_endingDbIndex = 1;

    rect.w = w * 3 / 2;

    g_endingDispEnvs[1].isrgb24 = 0;
    g_endingDispEnvs[0].isrgb24 = 0;
    g_endingDrawEnvs[1].isbg = 0;
    g_endingDrawEnvs[0].isbg = 0;
    g_endingDrawEnvs[1].dfe = 0;
    g_endingDrawEnvs[0].dfe = 0;
    g_endingDrawEnvs[1].dtd = 0;
    g_endingDrawEnvs[0].dtd = 0;
    g_endingDrawEnvs[1].tpage = 0;
    g_endingDrawEnvs[0].tpage = 0;
    g_endingDrawEnvs[0].r0 = r;
    g_endingDrawEnvs[0].g0 = g;
    g_endingDrawEnvs[0].b0 = b;
    g_endingDrawEnvs[1].r0 = r;
    g_endingDrawEnvs[1].g0 = g;
    g_endingDrawEnvs[1].b0 = b;

    rect.x = 0;
    rect.y = 0;
    rect.h = 480;
    ClearImage(&rect, 0, 0, 0);
    StartFrame(0);
}

static s32 StartFrame(s32 sync) {
    u32 pad0;
    u32 pad1;
    u32 old1;
    u32 old2;

    g_endingDbIndex ^= 1;
    DrawSync(0);
    VSync(sync);
    PutDispEnv(&g_endingDispEnvs[g_endingDbIndex]);
    PutDrawEnv(&g_endingDrawEnvs[g_endingDbIndex]);
    g_CurrentDispEnv = &g_endingDispEnvs[g_endingDbIndex];
    g_CurrentDrawEnv = &g_endingDrawEnvs[g_endingDbIndex];

    pad0 = InputReadPadsRaw();
    old1 = g_endingPad0KeysReleased;
    old2 = g_endingPad1KeysReleased;
    pad1 = pad0 >> 16;

    g_endingPad0Keys = pad0;
    g_endingPad1Keys = pad1;
    g_endingPad0KeysReleased = ~pad0;
    g_endingPad1KeysReleased = ~pad1;
    g_endingPad0KeysPressed = old1 & pad0;
    g_endingPad1KeysPressed = old2 & pad1;

    return g_endingDbIndex;
}

static void EndingLoadTim(void* addr, s16* tpage, s16* clut) {
    TIM_IMAGE tim;

    OpenTIM(addr);
    ReadTIM(&tim);

    if (tim.paddr != NULL) {
        LoadImage(tim.prect, tim.paddr);
        *tpage = GetTPage(tim.mode, 0, tim.prect->x, tim.prect->y);
    }

    if (tim.caddr != NULL) {
        LoadImage(tim.crect, tim.caddr);
        *clut = GetClut(tim.crect->x, tim.crect->y);
    }
}

#ifdef ENDING_INTERNATIONAL
#include "../../../retail/ending/ending_object.inc"
#endif

static void EndingInitNodes(void) {
    g_endingNode0.id = 0;
    g_endingNode0.state = ENDING_NODE_SENTINEL;
    g_endingNode0.prio = 0xFF;
    g_endingNode0.prev = NULL;
    g_endingNode0.next = &g_endingNode1;

    g_endingNode1.id = 1;
    g_endingNode1.state = ENDING_NODE_SENTINEL;
    g_endingNode1.prio = 0;
    g_endingNode1.prev = &g_endingNode0;
    g_endingNode1.next = NULL;
}

static void EndingInsertNode(EndingNode* newNode, s16 id, u8 prio, void (*fn)(EndingNode*)) {
    EndingNode* node = &g_endingNode0;

    do {
        if (prio > node->prio) {
            newNode->id = id;
            newNode->fn = fn;
            newNode->state = ENDING_NODE_NEW;
            newNode->prio = prio;

            newNode->next = node;
            newNode->prev = node->prev;
            node->prev = newNode;
            node = newNode->prev;
            node->next = newNode;
            return;
        }
        node = node->next;
    } while (node->next);

    if (prio > node->prio) {
        newNode->id = id;
        newNode->fn = fn;
        newNode->state = ENDING_NODE_NEW;
        newNode->prio = prio;

        newNode->next = node;
        newNode->prev = node->prev;
        node->prev = newNode;
        node = newNode->prev;
        node->next = newNode;
    }
}

static void EndingRunNodes(void) {
    EndingNode* node = g_endingNode0.next;

    while (node->next != NULL) {
        if (node->state == ENDING_NODE_RUNNING) {
            node->fn(node);
        }
        node = node->next;
    }

    node = g_endingNode0.next;

    while (node->next != NULL) {
        if (node->state == ENDING_NODE_NEW) {
            node->state = ENDING_NODE_RUNNING;
        }
        node = node->next;
    }
}

static void EndingRemoveNodeFromList(EndingNode* node) {
    EndingNode* prev = node->prev;
    EndingNode* next = node->next;

    prev->next = next;
    next->prev = prev;
}

void EndingPauseNode(EndingNode* node) { node->state = ENDING_NODE_PAUSED; }

void EndingResumeNode(EndingNode* node) { node->state = ENDING_NODE_RUNNING; }

void EndingKillNode(EndingNode* node) { node->state = ENDING_NODE_DEAD; }

static EndingNode* EndingFindNodeById(s16 id) {
    EndingNode* node = g_endingNode0.next;

    while (node->next != NULL) {
        if (node->id == id) {
            return node;
        }
        node = node->next;
    }

    return NULL;
}

static void EndingSpriteMove(EndingSprite* spr) {
    VECTOR d;

    if (!(spr->flags & ENDING_SPR_MOVING)) {
        return;
    }

    if (EndingSpriteStepToward(&spr->body.obj, &spr->target, &d, spr->speed) != 0) {
        spr->flags ^= ENDING_SPR_MOVING;
    }

    spr->fixedX += d.vx;
    spr->fixedY += d.vy;
    spr->fixedZ += d.vz;

    spr->body.obj.pos.vx = spr->fixedX / 4096;
    spr->body.obj.pos.vy = spr->fixedY / 4096;
    spr->body.obj.pos.vz = spr->fixedZ / 4096;
}

static void EndingSpriteFade(EndingSprite* spr) {
    if (spr->flags & ENDING_SPR_FADING) {
        spr->r += spr->dr;
        spr->g += spr->dg;
        spr->b += spr->db;

        if (--spr->timer == 0) {
            spr->flags ^= ENDING_SPR_FADING;
            spr->r = spr->r0;
            spr->g = spr->g0;
            spr->b = spr->b0;
        }
    }
}

static void EndingSpriteAnimate(EndingSprite* spr) {
    u16 count;

    if (!(spr->flags & ENDING_SPR_ANIMATED)) {
        return;
    }

    count = *(u16*)spr->anim;

    if (spr->delay == 0) {
        spr->frame++;

        if (spr->frame >= count) {
            if (spr->flags & ENDING_SPR_LOOPING) {
                spr->frame = 0;
            } else {
                spr->frame--;
            }
        }

        SysGetSpriteFrame(spr->anim, spr->frame);
        spr->delay = g_SpriteFrameHeader[1];
    }

    spr->delay--;
}

// The original passes `unused`, but the function does not use it.
static POLY_FT4* EndingSpriteDraw(void* ot, s32 unused, POLY_FT4* prim, EndingSprite* spr) {
    u32 count;
    u32 i;
    EndingFramePart* part;
    EndingFrameHeader* hdr;
    s16 x;
    s16 y;
    s16 w;
    s16 h;

    count = SysGetSpriteFrame(spr->anim, spr->frame);
    part = (EndingFramePart*)g_SpriteFrameParts;
    hdr = (EndingFrameHeader*)g_SpriteFrameHeader;

    for (i = 0; i < count; i++) {
        x = part->x - hdr->originX + spr->body.obj.pos.vx;
        y = part->y - hdr->originY + spr->body.obj.pos.vy;
        w = part->w + 0xFFFF;
        h = part->h + 0xFFFF;

        prim->r0 = spr->r;
        prim->g0 = spr->g;
        prim->b0 = spr->b;

        prim->x0 = x;
        prim->y0 = y;
        prim->x1 = x + w;
        prim->y1 = y;
        prim->x2 = x;
        prim->y2 = y + h;
        prim->x3 = x + w;
        prim->y3 = y + h;

        prim->u0 = part->u;
        prim->v0 = part->v;
        prim->u1 = part->u + w;
        prim->v1 = part->v;
        prim->u2 = part->u;
        prim->v2 = part->v + h;
        prim->u3 = part->u + w;
        prim->v3 = part->v + h;

        prim->tpage = part->tpage;
        prim->clut = part->clut;

        SetPolyFT4(prim);

        if (spr->flags & ENDING_SPR_SEMITRANS) {
            SetSemiTrans(prim, 1);
            prim->tpage |= (spr->flags & ENDING_SPR_BLEND_MASK) >> 8;
        }

        AddPrim(ot, prim);
        prim++;
        part++;
    }

    return prim;
}

// Gives in out the step (20.12) from the object to the target; the last one
// lands on it and returns 1. Purely vertical or horizontal moves need no
// VectorNormal.
static s32 EndingSpriteStepToward(EndingObj* obj, VECTOR* target, VECTOR* out, s32 speed) {
    VECTOR d;
    s32 v;

    d.vx = target->vx - obj->pos.vx;
    d.vy = target->vy - obj->pos.vy;
    d.vz = target->vz - obj->pos.vz;
    if (d.vx == 0) {
        v = (d.vy < 0) ? -4096 : 4096;
        out->vx = 0;
        out->vy = v;
        out->vz = 0;
    } else if (d.vy == 0) {
        v = (d.vx < 0) ? -4096 : 4096;
        out->vx = v;
        out->vy = 0;
        out->vz = 0;
    } else {
        VectorNormal(&d, out);
    }
    if (d.vx >= -2 && d.vx < 2 && d.vy >= -2 && d.vy < 2 && d.vz >= -2 && d.vz < 2) {
        out->vx = d.vx << 12;
        out->vy = d.vy << 12;
        out->vz = d.vz << 12;
        return 1;
    }
    if (speed == 4096) {
        return 0;
    }
    out->vx = (out->vx * speed) / 4096;
    out->vy = (out->vy * speed) / 4096;
    out->vz = (out->vz * speed) / 4096;
    return 0;
}
