//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include "main/cd.h"
#include <libgpu.h>
#include <libcd.h>
#include <psxsdk/inline_o.h>
#ifndef RETAIL_ENDING_FILES
#include "disc_files.h"
#endif

#ifndef RETAIL_ENDING
#define FILE_BUFFER 0x80100000
#define TIM_BUFFER 0x800E0000
#define MOVIE_BUFFER 0x80180000
#define ROLL_X 24
#define ROLL_TOP -200
#endif
#define PRIM_BUFFER 0x801F0000

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define SPRITE_TASK_ID 4
#define SPRITE_TASK_PRIO 0x80

// The staff roll scrolls between two black bars.
#define ROLL_BAR_HEIGHT 40
#define ROLL_BOTTOM 200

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
    ENDING_SPR_ADD = 0x2000,
    ENDING_SPR_SUBTRACT = 0x4000,
    ENDING_SPR_BLEND_MASK = ENDING_SPR_ADD | ENDING_SPR_SUBTRACT,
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
    struct EndingObj* child;
    MATRIX mtx;
    VECTOR scale;
    SVECTOR rot;
    SVECTOR pos;
} EndingObj;

typedef struct {
    EndingObj obj;
    s32 pad;
} EndingBody;

// Followed by the frame headers and the part lists (see SysGetSpriteFrame)
typedef struct {
    u16 numFrames;
    u16 numPartLists;
    s32 partLists[1]; // offsets from the start of the animation
} EndingAnim;

typedef struct {
    u16 flags;
    s16 timer; // frames until the end of the fade
    s16 speed; // 4096 is a pixel per frame
    u16 delay;
    u16 frame;
    u16 pad0;
    EndingAnim* anim;
    u8 r;
    u8 g;
    u8 b;
    u8 pad1;
    u8 dr;
    u8 dg;
    u8 db;
    u8 pad2;
    u8 targetR;
    u8 targetG;
    u8 targetB;
    u8 pad3;
    EndingBody body;
    VECTOR fixedPos; // 20.12
    VECTOR target;
} EndingSprite;

typedef struct {
    u8 pad0;
    u8 delay;
    u16 partList;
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
s32 EndingOpWaitMovieEnd(void);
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
s32 EndingOpWaitMoviePlaying(void);
s32 EndingOpAkaoCommand(void);
s32 EndingOpWaitMovieFrame(void);
#ifdef RETAIL_ENDING
s32 EndingOpInitStarfield(void);
s32 EndingOpDrawStarfield(void);
#endif
static void EndingLoadTim(void* addr, s16* tpage, s16* clut);
static s32 EndingSpriteStepToward(EndingObj* obj, VECTOR* target, VECTOR* out, s32 speed);
static void EndingInsertNode(EndingNode* newNode, s16 id, u8 prio, void (*fn)(EndingNode*));
static void EndingTaskFixedSprites(EndingNode* node);
void SetGameResolution(s32 w, s32 h, s32 dist, u8 r, u8 g, u8 b);
s32 StartFrame(s32 sync);
static void EndingInitNodes(void);
static void EndingInitScriptPc(s16* script);
static void EndingExecuteScript(void);
static void EndingRunNodes(void);
static void EndingSpriteMove(EndingSprite* spr);
static void EndingSpriteFade(EndingSprite* spr);
static POLY_FT4* EndingSpriteDraw(OT_TYPE* ot, s32 unused, POLY_FT4* prim, EndingSprite* spr);
static void EndingTaskStaffRoll(EndingNode* node);
static void EndingSpriteAnimate(EndingSprite* spr);
static void EndingRemoveNodeFromList(EndingNode* node);
static EndingNode* EndingFindNodeById(s16 id);

#include "script.h"

s16 script_intro_credits[] = {
#include "script_intro.inc"
};
#ifdef RETAIL_ENDING
#include "../../../retail/ending/credits.inc"
#else
s16 script_ending_credits[] = {
#include "script_credits.inc"
};
#endif
s32 g_endingOpcodeFirstRun = 1;
s32 g_endingScriptContinue = 0;
#ifndef ENDING_FILE
#define ENDING_FILE(name) DISC_FILE(name)
#endif
s32 g_endingFiles[6] = {
    ENDING_FILE(MOVIE_STAFF),
    ENDING_FILE(MOVIE_STAFF2),
    ENDING_FILE(MOVIE_OPENING),
};
s32 g_endingWaitFrames = 0;
#ifdef RETAIL_ENDING
#include "../../../retail/ending/star_data.inc"
#endif
s32 (*g_endingOpcodeHandlers[])(void) = {
    EndingOpHalt,
    EndingOpLoadFile,
    EndingOpLoadFileLzsAsync,
    EndingOpWaitCdIdle,
    EndingOpLoadTim,
    EndingOpLoadTimLzs,
    EndingOpPlayMovie,
    EndingOpWaitMovieEnd,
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
    EndingOpWaitMoviePlaying,
    EndingOpAkaoCommand,
    EndingOpWaitMovieFrame,
#ifdef RETAIL_ENDING
    EndingOpInitStarfield,
    EndingOpDrawStarfield,
#endif
};
OT_TYPE g_endingFadeOutOT[2];
TILE g_endingFadeOutTile[2];
DR_MODE g_endingFadeOutDrMode[2];
u8 g_endingUnused[80]; // never used, only takes up space
void* g_endingMovieBuffer;
s16* g_endingScriptPc;
EndingSprite g_endingSprites[32];
EndingNode g_endingNode4;
TILE g_endingRollBarTop[2];
TILE g_endingRollBarBottom[2];
DRAWENV g_endingDrawEnvs[2];
DISPENV g_endingDispEnvs[2];
u32 g_endingPad0KeysUp;
u32 g_endingPad1KeysUp;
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

void ENDING_Loop(s32 isEndCredits) {
    u8 unused[0x100];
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
            if (SystemCdromReadChain() == CDOP_MOVIE_READY) {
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
                    goto fade_out; // exits both outer and inner loops on button press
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
        if (SystemCdromReadChain() == CDOP_MOVIE_READY) {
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

static void EndingTaskFixedSprites(EndingNode* node) {
    u8 unused[0x100];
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
    g_endingSprites[id].targetR = target;
    g_endingSprites[id].targetG = target;
    g_endingSprites[id].targetB = target;
    g_endingSprites[id].flags |= ENDING_SPR_FADING;
    g_endingSprites[id].dr = dr;
    g_endingSprites[id].dg = dg;
    g_endingSprites[id].db = db;
    g_endingScriptContinue = 1;
    return 1;
}

static void EndingTaskStaffRoll(EndingNode* node) {
    s32 i;

    AddPrim(g_endingCurOT, &g_endingRollBarTop[g_endingDbIndex]);
    AddPrim(g_endingCurOT, &g_endingRollBarBottom[g_endingDbIndex]);
    for (i = 0; i < LEN(g_endingSprites); i++) {
        if (g_endingSprites[i].flags & ENDING_SPR_ACTIVE) {
            EndingSprite* e = &g_endingSprites[i];

            g_endingSprites[i].body.obj.pos.vy--;
#ifdef ROLL_REMOVES_FIRST
            if (g_endingSprites[i].body.obj.pos.vy == ROLL_TOP) {
                g_endingSprites[i].flags = 0;
            }
#endif
            EndingSpriteAnimate(e);
            EndingSpriteFade(e);
            g_endingNextPrim = EndingSpriteDraw(g_endingCurOT, 0, g_endingNextPrim, e);
#ifndef ROLL_REMOVES_FIRST
            if (g_endingSprites[i].body.obj.pos.vy == ROLL_TOP) {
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
    for (k = 0; k < LEN(g_endingRollBarTop); k++) {
        SetTile(&g_endingRollBarTop[k]);
        SetTile(&g_endingRollBarBottom[k]);
        g_endingRollBarTop[k].x0 = 0;
        g_endingRollBarTop[k].y0 = 0;
        g_endingRollBarTop[k].w = w;
        g_endingRollBarTop[k].h = h;
        g_endingRollBarBottom[k].x0 = 0;
        g_endingRollBarBottom[k].y0 = ROLL_BOTTOM;
        g_endingRollBarBottom[k].w = w;
        g_endingRollBarBottom[k].h = h;
        g_endingRollBarTop[k].r0 = 0;
        g_endingRollBarTop[k].g0 = 0;
        g_endingRollBarTop[k].b0 = 0;
        g_endingRollBarBottom[k].r0 = 0;
        g_endingRollBarBottom[k].g0 = 0;
        g_endingRollBarBottom[k].b0 = 0;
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
        g_endingSprites[i].body.obj.pos.vx = ROLL_X;
        g_endingSprites[i].body.obj.pos.vy = ROLL_BOTTOM;
        g_endingSprites[i].body.obj.pos.vz = 0;
        g_endingSprites[i].r = c;
        g_endingSprites[i].g = c;
        g_endingSprites[i].b = c;
        return 1;
    }
    return 0;
}

static void EndingTaskMovingSprites(EndingNode* node) {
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
        g_endingSprites[i].fixedPos.vx = 0;
        g_endingSprites[i].fixedPos.vy = 0;
        g_endingSprites[i].fixedPos.vz = 0;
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
    g_endingSprites[id].body.obj.pos.vx = g_endingSprites[id].fixedPos.vx = *g_endingScriptPc++;
    g_endingSprites[id].body.obj.pos.vy = g_endingSprites[id].fixedPos.vy = *g_endingScriptPc++;
    g_endingSprites[id].body.obj.pos.vz = g_endingSprites[id].fixedPos.vz = *g_endingScriptPc++;
    g_endingSprites[id].r = (u8)*g_endingScriptPc++;
    g_endingSprites[id].g = (u8)*g_endingScriptPc++;
    g_endingSprites[id].b = (u8)*g_endingScriptPc++;
    g_endingSprites[id].fixedPos.vx <<= 12;
    g_endingSprites[id].fixedPos.vy <<= 12;
    g_endingSprites[id].fixedPos.vz <<= 12;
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

#ifdef RETAIL_ENDING
#include "../../../retail/ending/stars.inc"
#endif

static void EndingExecuteScript(void) {
    s16* pc;

    do {
        pc = g_endingScriptPc++;
        g_endingScriptContinue = 0;
        if (g_endingOpcodeHandlers[*pc]() == 0) {
            g_endingScriptPc = pc;
            g_endingOpcodeFirstRun = 0;
        } else {
            g_endingOpcodeFirstRun = 1;
        }
    } while (g_endingScriptContinue != 0);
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

s32 EndingOpWaitCdIdle(void) { return SysCdromGetOp() == CDOP_IDLE; }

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

s32 EndingOpWaitMovieEnd(void) { return SysCdromGetOp() == CDOP_IDLE; }

s32 EndingOpSetResolution(void) {
    u8 unused[8];
    s32 w = *g_endingScriptPc++;
    s32 h = *g_endingScriptPc++;
    s32 dist = *g_endingScriptPc++;
    s32 r = (u8)*g_endingScriptPc++;
    s32 g = (u8)*g_endingScriptPc++;

    SetGameResolution(w, h, dist, r, g, (u8)*g_endingScriptPc++);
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

s32 EndingOpWaitMoviePlaying(void) { return SysCdromGetOp() == CDOP_MOVIE_PLAY; }

s32 EndingOpWaitMovieFrame(void) {
    if (g_MovieFrameHeader->frameCount >= *g_endingScriptPc++) {
        return 1;
    }
    return 0;
}

// Unused in the original.
static void EndingResetSystem(void) {
    StopCallback();
    ResetCallback();
    ResetGraph(0);
    PadInit(0);
    InitGeom();
    SpuInit();
    SysCdromInit();
}

inline void EndingStopDrawing(void) {
    s32 res;
    while ((res = BreakDraw()) == -1) {
        VSync(0);
    }
    if (res != 0) {
        do {
        } while (IsIdleGPU(1) != 0);
    }
}

void SetGameResolution(s32 w, s32 h, s32 dist, u8 r, u8 g, u8 b) {
    RECT rect;
    s32 y;

    y = (h != 480) ? 240 : 0;

    EndingStopDrawing();
    ResetGraph(1);
    SetDispMask(0);
#ifdef RETAIL_ENDING
    SetGraphDebug(0);
    SetGeomOffset(w / 2, h / 2);
    SetGeomScreen(dist);
#endif
    SetDefDrawEnv(&g_endingDrawEnvs[0], 0, 0, w, h);
    SetDefDispEnv(&g_endingDispEnvs[0], 0, y, w, h);
    SetDefDrawEnv(&g_endingDrawEnvs[1], 0, y, w, h);
    SetDefDispEnv(&g_endingDispEnvs[1], 0, 0, w, h);
#ifdef ENDING_SCREEN_Y
    g_endingDispEnvs[1].screen.y = ENDING_SCREEN_Y;
    g_endingDispEnvs[0].screen.y = ENDING_SCREEN_Y;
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

s32 StartFrame(s32 sync) {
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
    old1 = g_endingPad0KeysUp;
    old2 = g_endingPad1KeysUp;
    pad1 = pad0 >> 16;

    g_endingPad0Keys = pad0;
    g_endingPad1Keys = pad1;
    g_endingPad0KeysUp = ~pad0;
    g_endingPad1KeysUp = ~pad1;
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

#ifdef RETAIL_ENDING
#include "../../../retail/ending/objects.inc"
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

    // The same for a place before the last node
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

void EndingPauseNode(EndingNode* node) { node->state = ENDING_NODE_PAUSED; } // unused in the original

void EndingResumeNode(EndingNode* node) { node->state = ENDING_NODE_RUNNING; } // unused in the original

void EndingKillNode(EndingNode* node) { node->state = ENDING_NODE_DEAD; } // unused in the original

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

    spr->fixedPos.vx += d.vx;
    spr->fixedPos.vy += d.vy;
    spr->fixedPos.vz += d.vz;

    spr->body.obj.pos.vx = spr->fixedPos.vx / 4096;
    spr->body.obj.pos.vy = spr->fixedPos.vy / 4096;
    spr->body.obj.pos.vz = spr->fixedPos.vz / 4096;
}

static void EndingSpriteFade(EndingSprite* spr) {
    if (spr->flags & ENDING_SPR_FADING) {
        spr->r += spr->dr;
        spr->g += spr->dg;
        spr->b += spr->db;

        if (--spr->timer == 0) {
            spr->flags ^= ENDING_SPR_FADING;
            spr->r = spr->targetR;
            spr->g = spr->targetG;
            spr->b = spr->targetB;
        }
    }
}

static void EndingSpriteAnimate(EndingSprite* spr) {
    u16 count;

    if (!(spr->flags & ENDING_SPR_ANIMATED)) {
        return;
    }

    count = spr->anim->numFrames;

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
        spr->delay = ((EndingFrameHeader*)g_SpriteFrameHeader)->delay;
    }

    spr->delay--;
}

static POLY_FT4* EndingSpriteDraw(OT_TYPE* ot, s32 unused, POLY_FT4* prim, EndingSprite* spr) {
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
        w = part->w - 1;
        h = part->h - 1;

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
