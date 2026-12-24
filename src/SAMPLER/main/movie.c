//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include <game.h>
#include <akao.h>
#include <libcd.h>
#include <libpress.h>

#include "main/cd.h"
#include "disc_files.h"

typedef struct {
    s32 sector;
    u32 frames;
    s32 rgb24;
    s32 x;
    s32 y;
} MovieInfo;

typedef struct {
    u_long* buffers[2]; // run-length data, one decoded while the other is filled
    u_long* images[2];  // decoded slices, one loaded while the other is filled
    s32 bufferIndex;
    s32 imageIndex;
    s32 frameDrawn;
    s32 width;
    s32 height;
    s32 finished;
    u32 frames;
    s32 rgb24;
    s32 x;
    s32 y;
    RECT slice; // next strip to load into VRAM
    RECT rect;
} MovieState;

// Every streamed frame starts with the field camera to use for it.
typedef union {
    u32 words[10];
    FieldCamera camera;
} MovieCameraData;

// Index in g_MovieInfo, by the file
typedef enum {
    MOVIE_OPENING,
    MOVIE_MD1_ANIM,
    MOVIE_FFT_DEMO,
    MOVIE_BUSIDO,
    MOVIE_SAGADEMO,
    MOVIE_DEMO_END,
    NUM_MOVIES,
} MovieId;

#define VLC_SIZE 0x1B300
#define SLICE_SIZE (24 * 240 * 2)
#define RING_SECTORS 30
#define MOVIE_TIMEOUT 0x800000 // polls before giving up on the decoder or the disc
#define MOVIE_READ_MODE (CdlModeStream | CdlModeSpeed | CdlModeRT)

MovieFrameHeader* g_MovieFrameHeader;
FieldCamera* g_MovieCamera;

DISPENV* g_CurrentDispEnv;
DRAWENV* g_CurrentDrawEnv;

MovieCameraData g_MovieCameraData;
MovieState g_Movie;
s32 g_MovieRgb24; // g_Movie.rgb24 by itself

extern s32 StCdIntrFlag;

void StCdInterrupt(void);
static void MovieStartStream(void);
static u_long* MovieGetNextFrame(void);
static void MovieDecodeNextFrame(void);
static void MovieStreamSliceCallback(void);
static void MovieWaitFrameDrawn(void);

MovieInfo g_MovieInfo[NUM_MOVIES] = {
    {LBA_MORIYA_OPENING_MOV, 1790, 1, 0, 0},
    {LBA_MORIYA_MD1_ANIM_STR, 133, 0, 0, 0},
    {LBA_MORIYA_FFT_DEMO_MOV, 1185, 1, 0, 0},
    {LBA_MORIYA_BUSIDO_MOV, 1497, 1, 0, 0},
    {LBA_MORIYA_SAGADEMO_MOV, 1275, 1, 0, 0},
    {LBA_MORIYA_DEMO_END_MOV, 250, 0, 0, 0},
};

static CdlATV s_CdVolume;
static s32 s_MovieRgb24;         // depth of the frame on screen
static s32 s_MovieRgb24Changed;  // the next frame decoded has the other depth
static s32 s_MovieRgb24Switched; // the change at depthFrame is done
// not used
static s32 s_MovieWork0;
static s32 s_MovieWork1;
static s32 s_MovieWork2;

static inline void MovieSetRgb24(MovieState* movie, s32 rgb24) { movie->rgb24 = rgb24; }

static inline void MovieSetDispRgb24(DISPENV* env, s32 rgb24) { env->isrgb24 = rgb24; }

static inline void MovieSwapBuffers(MovieState* movie) { movie->bufferIndex = !movie->bufferIndex; }

// Starts movie number `movie` with its buffers at `buffer`. Returns the step of the request in progress, if any
s32 SysMoviePlay(u8* buffer, s32 movie) {
    MovieInfo* info;

    if (g_CdRequest.op) {
        return g_CdRequest.op;
    }
    info = &g_MovieInfo[movie];
    g_Movie.width = 0;
    g_Movie.height = 0;
    g_Movie.finished = 0;
    g_Movie.bufferIndex = 0;
    g_Movie.imageIndex = 0;
    g_Movie.frameDrawn = 0;
    g_Movie.rgb24 = 0;
    s_MovieRgb24Changed = info->rgb24;
    g_Movie.x = info->x;
    g_Movie.y = info->y;
    g_Movie.frames = info->frames;
    DecDCTReset(0);
    DecDCToutCallback(MovieStreamSliceCallback);
    StSetRing((u_long*)buffer, RING_SECTORS);
    buffer += RING_SECTORS * 2048;
    g_Movie.images[0] = (u_long*)buffer;
    buffer += SLICE_SIZE;
    g_Movie.images[1] = (u_long*)buffer;
    buffer += SLICE_SIZE;
    g_Movie.buffers[0] = (u_long*)buffer;
    buffer += VLC_SIZE;
    g_Movie.buffers[1] = (u_long*)buffer;
    StSetStream(1, 0, -1, NULL, NULL);
    SysCdromStartSeek(info->sector, MovieStartStream);
    g_MovieCamera = &g_MovieCameraData.camera;
    g_MovieFrameHeader->frameCount = 0; // @bug still a null pointer at the first movie
    g_AkaoCmd.opcode = AKAO_SET_CD_VOL;
    switch (movie) {
    case MOVIE_MD1_ANIM:
    case MOVIE_BUSIDO:
        g_AkaoCmd.params[0] = 0x4FFF;
        s_CdVolume.val2 = 190;
        s_CdVolume.val0 = 190;
        s_CdVolume.val3 = 0;
        s_CdVolume.val1 = 0;
        break;
    case MOVIE_OPENING:
    case MOVIE_SAGADEMO:
        g_AkaoCmd.params[0] = 0x5FFF;
        s_CdVolume.val2 = 190;
        s_CdVolume.val0 = 190;
        s_CdVolume.val3 = 0;
        s_CdVolume.val1 = 0;
        break;
    case MOVIE_FFT_DEMO:
        g_AkaoCmd.params[0] = 0x3FFF;
        s_CdVolume.val2 = 190;
        s_CdVolume.val0 = 190;
        s_CdVolume.val3 = 0;
        s_CdVolume.val1 = 0;
        break;
    case MOVIE_DEMO_END:
        g_AkaoCmd.params[0] = 0x7FFF;
        s_CdVolume.val2 = 255;
        s_CdVolume.val0 = 255;
        s_CdVolume.val3 = 0;
        s_CdVolume.val1 = 0;
        break;
    }
    CdMix(&s_CdVolume);
    AkaoExec();
    return 0;
}

// The drive reached the movie
static void MovieStartStream(void) {
    while (!CdRead2(MOVIE_READ_MODE)) {
        while (!CdControl(CdlSetloc, (u_char*)&g_CdRequest.loc, NULL)) {
        }
    }
    g_CdRequest.op = CDOP_MOVIE_BUFFER;
}

// Decodes the first frame
void CdOpMovieBuffer(void) {
    u32 i = MOVIE_TIMEOUT;
    u_long* data;
    u32* camera;

    while (!(data = MovieGetNextFrame())) {
        if (!--i) {
            return;
        }
    }
    for (i = 0, camera = g_MovieCameraData.words; i < LEN(g_MovieCameraData.words); i++) {
        *camera++ = *data++;
    }
    g_CdRequest.op = CDOP_MOVIE_READY;
    MovieSetRgb24(&g_Movie, 0);
    g_CurrentDispEnv->isrgb24 = 0;
    s_MovieRgb24 = s_MovieRgb24Changed;
    DecDCTvlc(data, g_Movie.buffers[g_Movie.bufferIndex]);
    StFreeRing(data);
}

// Lets the movie go on once its first frame is there; returns the CD step, CDOP_MOVIE_PLAY when playing.
s32 SysMovieStartPlay(void) {
    if (g_CdRequest.op == CDOP_MOVIE_READY) {
        g_CdRequest.op = CDOP_MOVIE_PLAY;
        s_MovieRgb24Switched = 0;
    }
    return g_CdRequest.op;
}

void CdOpMoviePlay(void) {
    u16 x;
    u16 y;
    s32 movieX;
    s32 movieY;
    s32* bufferIndex;

    MovieSetDispRgb24(g_CurrentDispEnv, s_MovieRgb24);
    x = g_CurrentDrawEnv->clip.x;
    g_Movie.rect.x = x;
    y = g_CurrentDrawEnv->clip.y;
    g_Movie.rect.h = 224;
    movieX = g_Movie.x;
    g_Movie.slice.x = x + movieX;
    g_Movie.rect.y = y;
    movieY = g_Movie.y;
    g_Movie.slice.y = y + movieY;
    if (!g_Movie.rgb24) {
        g_Movie.slice.w = 16;
        g_Movie.rect.w = 320;
    } else {
        g_Movie.slice.w = 24;
        g_Movie.rect.w = 480;
    }
    bufferIndex = &g_Movie.bufferIndex;
    DecDCTin(g_Movie.buffers[*bufferIndex], g_Movie.rgb24);
    DecDCTout(g_Movie.images[g_Movie.imageIndex], g_Movie.slice.w * g_Movie.slice.h / 2);
    MovieDecodeNextFrame();
    MovieWaitFrameDrawn();
    DrawSync(0);
    if (g_Movie.finished == 1) {
        SysMovieAbortPlay();
    }
}

static inline void MovieSetSize(s32 width, s32 height) {
    g_Movie.rect.w = width;
    g_Movie.rect.h = height;
    g_Movie.slice.h = height;
}

static u_long* MovieGetNextFrame(void) {
    u_long* data;
    u32 i = MOVIE_TIMEOUT;
    s32* rgb24;

    while (StGetNext(&data, (u_long**)&g_MovieFrameHeader)) {
        if (!--i) {
            return NULL;
        }
    }
    if (g_MovieFrameHeader->frameCount >= g_Movie.frames) {
        g_Movie.finished = 1;
    }
    if (g_Movie.width != g_MovieFrameHeader->width || g_Movie.height != g_MovieFrameHeader->height) {
        g_Movie.width = g_MovieFrameHeader->width;
        g_Movie.height = g_MovieFrameHeader->height;
        do { // prevents cc1 from hoisting rgb24 = &g_MovieRgb24 out of the if/else
            rgb24 = &g_MovieRgb24;
        } while (0);
    } else {
        rgb24 = &g_MovieRgb24;
    }
    if (!*rgb24) {
        MovieSetSize(g_Movie.width, rgb24[-3]); // g_Movie.height
    } else {
        MovieSetSize(g_Movie.width * 3 / 2, g_Movie.height);
    }
    return data;
}

static void MovieDecodeNextFrame(void) {
    u32 i = MOVIE_TIMEOUT;
    u_long* data;
    u32* camera;

    while (!(data = MovieGetNextFrame())) {
        if (!--i) {
            return;
        }
    }
    for (i = 0, camera = g_MovieCameraData.words; i < LEN(g_MovieCameraData.words); i++) {
        *camera++ = *data++;
    }
    if (s_MovieRgb24Changed) {
        s_MovieRgb24Changed = 0;
        MovieSetRgb24(&g_Movie, g_Movie.rgb24 ^ 1);
    }
    if (!s_MovieRgb24Switched && g_MovieFrameHeader->frameCount >= g_MovieCameraData.camera.depthFrame) {
        s_MovieRgb24Changed = 1;
        s_MovieRgb24Switched = 1;
        s_MovieRgb24 = g_Movie.rgb24 ^ 1;
    }
    MovieSwapBuffers(&g_Movie);
    DecDCTvlc(data, g_Movie.buffers[g_Movie.bufferIndex]);
    StFreeRing(data);
}

// A slice is decoded: loads it and starts the next one
static void MovieStreamSliceCallback(void) {
    s32 x;
    s32 y;

    if (StCdIntrFlag) {
        StCdInterrupt();
        StCdIntrFlag = 0;
    }
    LoadImage(&g_Movie.slice, g_Movie.images[g_Movie.imageIndex]);
    g_Movie.imageIndex = !g_Movie.imageIndex;
    g_Movie.slice.x += g_Movie.slice.w;
    if (g_Movie.slice.x < g_Movie.rect.w) {
        DecDCTout(g_Movie.images[g_Movie.imageIndex], g_Movie.slice.w * g_Movie.slice.h / 2);
    } else {
        g_Movie.frameDrawn = 1;
        x = g_Movie.x;
        g_Movie.slice.x = g_Movie.rect.x + x;
        y = g_Movie.y;
        g_Movie.slice.y = g_Movie.rect.y + y;
    }
}

static void MovieWaitFrameDrawn(void) {
    MovieState* movie;
    s32 retries = MOVIE_TIMEOUT;
    s32 x;
    s32 y;

    if (!g_Movie.frameDrawn) {
        movie = &g_Movie;
        do {
            if (--retries == 0) {
                movie->frameDrawn = 1;
                x = movie->x;
                movie->slice.x = movie->rect.x + x;
                y = movie->y;
                movie->slice.y = movie->rect.y + y;
            }
        } while (!g_Movie.frameDrawn);
    }
    g_Movie.frameDrawn = 0;
}

void SysMovieAbortPlay(void) {
    if (g_CdRequest.op != CDOP_IDLE) {
        g_AkaoCmd.opcode = AKAO_SET_CD_VOL;
        g_AkaoCmd.params[0] = 0;
        AkaoExec();
        g_CdRequest.op = CDOP_IDLE;
        DecDCToutCallback(NULL);
        StUnSetRing();
        CdControlB(CdlPause, NULL, NULL);
    }
}
