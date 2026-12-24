//! PSYQ=3.3
// Provenance: psyz (decomp/src/libgpu/sys.c), see docs/sdk-sources.md.

#include <common.h>
#include <libetc.h>
#include <libgte.h>
#include <libgpu.h>

typedef struct {
    const char* ver;
    int (*addque)(int (*exec)(u_long p1, u_long p2), u_long p1, u_long p2);
    int (*addque2)(int (*exec)(u_long p1, u_long p2), u_long p1, int len, u_long p2);
    int (*clr)(RECT* rect, u32 color);
    void (*ctl)(unsigned int);
    int (*cwb)(u32* data, s32 n);
    void (*cwc)(u_long* packets);
    int (*drs)(RECT* rect, u_long* data);
    int (*dws)(RECT* rect, u_long* data);
    int (*exeque)(void);
    int (*getctl)(int);
    int (*otc)(u_long* ot, s32 n);
    int (*param)(int);
    int (*reset)(int);
    u_long (*status)(void);
    int (*sync)(int mode);
} GpuVtable;

/*
 * SYS.OBJ mixes 2-insn (lui+load) and 3-insn (lui+addiu+load) accesses to the
 * same fields of info (e.g. info.w in checkRECT vs SetDrawEnv/get_cs/_clr, and
 * info.version in GetGraphType/PutDispEnv vs get_mode/get_cs); only pending is
 * always 3-insn, so the remaining mixed fields keep explicit volatile reads.
 */
struct Debug {
    u_char version;
    u_char que_enable;
    u_char level;
    u_char reverse;
    short w;
    short h;
    volatile int pending;
    void (*drawSyncCb)();
    DRAWENV draw;
    DISPENV disp;
};

typedef struct {
    u_long tag;
    u_long code[2];
} DR_PRIO;

typedef struct {
    int (*cb)(u_long, u_long);
    u_long arg;
    u_long tag;
    u_long params[21];
} GpuQueEntry;

typedef struct {
    int (*cb)(u_long, u_long);
    u_long arg;
    u_long tag;
} GpuLastCb;

static DR_ENV g_GpuClearEnv;
static u_char ctlbuf[0x100];
/* COMMON symbol in SYS.OBJ (0x8009ad40 in USA); -fno-common would place a definition in .bss. */
extern volatile GpuQueEntry _que[64];

int printf();
#undef memcpy
void* memcpy(void* dst, const void* src, int n);
int SetIntrMask(int);
void GPU_cw(u_long*);
int get_alarm(void);
void set_alarm(void);

void SetDrawEnv(DR_ENV* dr_env, DRAWENV* env);
static void gpu_memset(u_char* ptr, int value, int num);

int _addque(int (*exec)(u_long p1, u_long p2), u_long p1, u_long p2);
int _addque2(int (*exec)(u_long p1, u_long p2), u_long p1, int len, u_long p2);
int _clr(RECT* rect, u32 color);
void _ctl(unsigned int);
int _cwb(u32* data, s32 n);
void _cwc(u_long* packets);
int _drs(RECT* rect, u_long* data);
int _dws(RECT* rect, u_long* data);
int _exeque(void);
int _getctl(int);
int _otc(u_long* ot, s32 n);
int _param(int);
int _reset(int);
u_long _status(void);
int _sync(int mode);
int _version(int mode);

u_long get_cs(short x, short y);
u_long get_ce(short x, short y);
u_long get_ofs(short x, short y);
u_long get_mode(int dfe, int dtd, u_short tpage);
u_long get_tw(RECT* rect);
u_long get_dx(DISPENV* env);

static GpuVtable _gpucb = {
    "$Id: sys.c,v 1.115 1995/11/29 08:50:18 suzu Exp $",
    _addque,
    _addque2,
    _clr,
    _ctl,
    _cwb,
    _cwc,
    _drs,
    _dws,
    _exeque,
    _getctl,
    _otc,
    _param,
    _reset,
    _status,
    _sync,
};
static GpuVtable* gpu = &_gpucb;
int (*GPU_printf)() = printf;
static struct Debug info = {0};
static int g_GpuMaxW[5] = {1024, 1024, 1024, 1024, 1024};
static int g_GpuMaxH[5] = {512, 1024, 1024, 512, 1024};
static u_long move_image[5] = {0x04FFFFFF, 0x80000000, 0, 0, 0};
static u_long g_GpuOtTerm[5] = {0x04FFFFFF, 0, 0, 0, 0};

static volatile u_long* GPU_DATA = (volatile u_long*)0x1F801810;
static volatile u_long* GPU_STATUS = (volatile u_long*)0x1F801814;
static volatile u_long* DMA2_MADR = (volatile u_long*)0x1F8010A0;
static volatile u_long* DMA2_BCR = (volatile u_long*)0x1F8010A4;
static volatile u_long* DMA2_CHCR = (volatile u_long*)0x1F8010A8;
static volatile u_long** DMA6_MADR = (volatile u_long**)0x1F8010E0;
static volatile u_long* DMA6_BCR = (volatile u_long*)0x1F8010E4;
static volatile u_long* DMA6_CHCR = (volatile u_long*)0x1F8010E8;
static volatile u_long* DPCR = (volatile u_long*)0x1F8010F0;
static volatile GpuLastCb g_GpuLastCb = {0};
static int g_GpuReserved = 0;
static volatile int _qin = 0;
static volatile int _qout = 0;
static int g_GpuAddQueIntr = 0;
static int g_GpuExeQueIntr = 0;
static int g_GpuSavedIntr = 0;
static int g_GpuAlarmEnd = 0;
static int g_GpuAlarmCount = 0;

#define GPU_PSX_PTR(x) (u_long*)((u_long)(x) & 0xFFFFFF)

#ifndef CLAMP
#define CLAMP(value, low, high) ((value) < (low) ? (low) : ((value) > (high) ? (high) : (value)))
#endif

#define CMD_CLEAR_CACHE 0x01000000
#define CMD_FILL_RECTANGLE_IN_VRAM(color) (((color) & 0xFFFFFF) | 0x02000000)
#define CMD_MONOCHROME_RECTANGLE(color) (((color) & 0xFFFFFF) | 0x60000000)
#define CMD_COPY_VRAM_TO_CPU 0xC0000000
#define CMD_COPY_CPU_TO_VRAM 0xA0000000

#define STATUS_READY_TO_RECEIVE_CMD (1 << 26)
#define STATUS_READY_TO_SEND_VRAM_TO_CPU (1 << 27)


int ResetGraph(int mode) {
    if ((mode & 7) == 0) {
        u_char* graphState = &info.version;
        printf("ResetGraph:jtb=%08x,env=%08x\n", &_gpucb, graphState);
        gpu_memset(graphState, 0, sizeof(info));
        ResetCallback();
        GPU_cw(GPU_PSX_PTR(gpu));
        *graphState = _reset(mode);
        info.que_enable = 1;
        info.w = g_GpuMaxW[*graphState];
        info.h = g_GpuMaxH[*graphState];
        gpu_memset((u_char*)&info.draw, -1, sizeof(DRAWENV));
        gpu_memset((u_char*)&info.disp, -1, sizeof(DISPENV));
        return *graphState;
    }
    if (info.level >= 2) {
        GPU_printf("ResetGraph(%d)...\n", mode);
    }
    return gpu->reset(1);
}

int SetGraphReverse(int mode) {
    u_char prev = info.reverse;
    if (info.level >= 2) {
        GPU_printf("SetGraphReverse(%d)...\n", mode);
    }
    info.reverse = mode;
    gpu->ctl(gpu->getctl(8) | (info.reverse ? 0x08000080 : 0x08000000));
    if (info.version == 2) {
        gpu->ctl(info.reverse ? 0x20000501 : 0x20000504);
    }
    return prev;
}

int SetGraphDebug(int level) {
    u_char* ptr = &info.level;
    u_char prev = *ptr;
    *ptr = level;
    if ((u_char)level != 0) {
        GPU_printf("SetGraphDebug:level:%d,type:%d reverse:%d\n", *ptr, info.version, info.reverse);
    }
    return prev;
}

int SetGraphQueue(int mode) {
    u_char prev = info.que_enable;
    if (info.level >= 2) {
        GPU_printf("SetGrapQue(%d)...\n", mode);
    }
    if (mode != info.que_enable) {
        gpu->reset(1);
        info.que_enable = mode;
        DMACallback(2, NULL);
    }
    return prev;
}

int GetGraphType(void) {
    return info.version;
}

int GetGraphDebug(void) {
    return info.level;
}

u_long DrawSyncCallback(void (*func)()) {
    void (*prev)();
    if (info.level >= 2) {
        GPU_printf("DrawSyncCallback(%08x)...\n", func);
    }
    prev = info.drawSyncCb;
    info.drawSyncCb = func;
    return (u_long)prev;
}

void SetDispMask(int mask) {
    if (info.level >= 2) {
        GPU_printf("SetDispMask(%d)...\n", mask);
    }
    if (mask == 0) {
        gpu_memset((u_char*)&info.disp, -1, sizeof(DISPENV));
    }
    gpu->ctl(mask ? 0x03000000 : 0x03000001);
}

int DrawSync(int mode) {
    if (info.level >= 2) {
        GPU_printf("DrawSync(%d)...\n", mode);
    }
    return gpu->sync(mode);
}

void checkRECT(const char* log, RECT* r) {
    switch (info.level) {
    case 1:
        if (r->w > info.w || r->w + r->x > info.w || r->y > info.h || r->y + r->h > info.h || r->w <= 0 ||
            r->x < 0 || r->y < 0 || r->h <= 0) {
            GPU_printf("%s:bad RECT", log);
            GPU_printf("(%d,%d)-(%d,%d)\n", r->x, r->y, r->w, r->h);
        }
        break;
    case 2:
        GPU_printf("%s:", log);
        GPU_printf("(%d,%d)-(%d,%d)\n", r->x, r->y, r->w, r->h);
        break;
    }
}

int ClearImage(RECT* rect, u8 r, u8 g, u8 b) {
    checkRECT("ClearImage", rect);
    return gpu->addque2((int (*)(u_long, u_long))gpu->clr, (u_long)rect, sizeof(RECT), (b << 0x10) | (g << 8) | r);
}

int LoadImage(RECT* rect, u_long* p) {
    checkRECT("LoadImage", rect);
    return gpu->addque2((int (*)(u_long, u_long))gpu->dws, (u_long)rect, sizeof(RECT), (u_long)p);
}

int StoreImage(RECT* rect, u_long* p) {
    checkRECT("StoreImage", rect);
    return gpu->addque2((int (*)(u_long, u_long))gpu->drs, (u_long)rect, sizeof(RECT), (u_long)p);
}

int MoveImage(RECT* rect, int x, int y) {
    checkRECT("MoveImage", rect);
    if (!rect->w || !rect->h) {
        return -1;
    }
    move_image[2] = *(int*)&rect->x;
    move_image[3] = y << 0x10 | (u16)x;
    move_image[4] = *(int*)&rect->w;
    return gpu->addque2((int (*)(u_long, u_long))gpu->cwc, (u_long)move_image, 20, 0);
}

u_long* ClearOTag(u_long* ot, int n) {
    if (info.level >= 2) {
        GPU_printf("ClearOTag(%08x,%d)...\n", ot, n);
    }

    while (--n) {
        setlen(ot, 0);
        setaddr(ot, ot + 1);
        ot++;
    }
    *ot = (u_long)g_GpuOtTerm & 0xFFFFFF;
    return ot;
}

u_long* ClearOTagR(u_long* ot, int n) {
    if (info.level >= 2) {
        GPU_printf("ClearOTagR(%08x,%d)...\n", ot, n);
    }

    gpu->otc(ot, n);
    *ot = (u_long)g_GpuOtTerm & 0xFFFFFF;
    return ot;
}

void DrawPrim(void* p) {
    int len = getlen(p);
    gpu->sync(0);
    gpu->cwb((u32*)&((P_TAG*)p)->r0, len);
}

void DrawOTag(u_long* p) {
    if (info.level >= 2) {
        GPU_printf("DrawOTag(%08x)...\n", p);
    }
    gpu->addque2((int (*)(u_long, u_long))gpu->cwc, (u_long)p, 0, 0);
}

DRAWENV* PutDrawEnv(DRAWENV* env) {
    if (info.level >= 2) {
        GPU_printf("PutDrawEnv(%08x)...\n", env);
    }

    SetDrawEnv(&env->dr_env, env);
    termPrim(&env->dr_env);
    gpu->addque2((int (*)(u_long, u_long))gpu->cwc, (u_long)&env->dr_env, sizeof(DR_ENV), 0);
    memcpy(&info.draw, env, sizeof(DRAWENV));
    return env;
}

DRAWENV* GetDrawEnv(DRAWENV* env) {
    memcpy(env, &info.draw, sizeof(DRAWENV));
    return env;
}

DISPENV* PutDispEnv(DISPENV* env) {
    long flags;
    u_long cmd;

    flags = 0x8000000;

    if (*(volatile u_char*)&info.level >= 2) {
        GPU_printf("PutDispEnv(%08x)...\n", env);
    }

    if ((u_long)(info.version - 1) < 2) {
        long dx = get_dx(env);
        cmd = (((u_short)env->disp.y & 0xfff) << 12 | (dx & 0xfff)) | 0x5000000;
    } else {
        cmd = (((u_short)env->disp.y & 0x3ff) << 10 | ((u_short)env->disp.x & 0x3ff)) | 0x5000000;
    }
    gpu->ctl(cmd);

    if (*(u_long*)&info.disp.screen.x != *(u_long*)&env->screen.x ||
        *(u_long*)&info.disp.screen.w != *(u_long*)&env->screen.w) {
        long left;
        long right;
        long top;
        long bottom;
        long screenY;

        env->pad0 = GetVideoMode();
        left = env->screen.x * 10 + 608;
        screenY = env->screen.y;
        if (env->pad0) {
            top = screenY + 19;
        } else {
            top = screenY + 16;
        }
        right = env->screen.w != 0 ? left + env->screen.w * 10 : left + 2560;
        if (env->screen.h == 0) {
            bottom = top + 240;
        } else {
            bottom = top + env->screen.h;
        }
        left = left < 500 ? 500 : (left > 3290 ? 3290 : left);
        right = right < left + 80 ? left + 80 : (right > 3290 ? 3290 : right);
        top = top < 0 ? 0 : (top > (env->pad0 ? 310 : 254) ? (env->pad0 ? 310 : 254) : top);
        bottom = bottom < top + 1 ? top + 1 : (bottom > (env->pad0 ? 312 : 256) ? (env->pad0 ? 312 : 256) : bottom);
        gpu->ctl(((right & 0xfff) << 12) | 0x6000000 | (left & 0xfff));
        gpu->ctl(((bottom & 0x3ff) << 10) | 0x7000000 | (top & 0x3ff));
    }

    if (*(u_long*)&info.disp.isinter != *(u_long*)&env->isinter ||
        *(u_long*)&info.disp.disp.x != *(u_long*)&env->disp.x ||
        *(u_long*)&info.disp.disp.w != *(u_long*)&env->disp.w) {
        env->pad0 = GetVideoMode();
        if (env->pad0 == 1) {
            flags |= 8;
        }
        if (env->isrgb24 != 0) {
            flags |= 0x10;
        }
        if (env->isinter != 0) {
            flags |= 0x20;
        }
        if (*(volatile u_char*)&info.reverse != 0) {
            flags |= 0x80;
        }
        if (env->disp.w >= 281) {
            if (env->disp.w < 353) {
                flags |= 1;
            } else if (env->disp.w < 401) {
                flags |= 0x40;
            } else if (env->disp.w < 561) {
                flags |= 2;
            } else {
                flags |= 3;
            }
        }
        {
            long height = env->disp.h;
            long fits = env->pad0 ? height < 289 : height < 257;
            if (!fits) {
                flags |= 0x24;
            }
        }
        gpu->ctl(flags);
    }

    memcpy((u_char*)&info.disp, (u_char*)env, 0x14);
    return env;
}


DISPENV* GetDispEnv(DISPENV* env) {
    memcpy(env, &info.disp, sizeof(DISPENV));
    return env;
}

int GetODE(void) {
    return gpu->status() >> 0x1F;
}

void SetTexWindow(DR_TWIN* p, RECT* tw) {
    setlen(p, 2);
    p->code[0] = get_tw(tw);
    p->code[1] = 0;
}

void SetDrawArea(DR_AREA* p, RECT* r) {
    setlen(p, 2);
    p->code[0] = get_cs(r->x, r->y);
    p->code[1] = get_ce(r->x + r->w - 1, r->y + r->h - 1);
}

void SetDrawOffset(DR_OFFSET* p, u_short* ofs) {
    setlen(p, 2);
    p->code[0] = get_ofs(ofs[0], ofs[1]);
    p->code[1] = 0;
}

void SetPriority(DR_PRIO* p, int pbc, int pbw) {
    int data;
    setlen(p, 2);
    data = 0xE6000000;
    if (pbc) {
        data = 0xE6000002;
    }
    p->code[0] = data | (pbw != 0);
    p->code[1] = 0;
}

void SetDrawMode(DR_MODE* p, int dfe, int dtd, int tpage, RECT* tw) {
    setlen(p, 2);
    p->code[0] = get_mode(dfe, dtd, tpage);
    p->code[1] = get_tw(tw);
}

static __inline__ long Min(long value, long limit) {
    return value > limit ? limit : value;
}

void SetDrawEnv(DR_ENV* dr_env, DRAWENV* env) {
    u_long* packet = (u_long*)dr_env;
    long count;
    RECT clear;

    packet[1] = get_cs(env->clip.x, env->clip.y);
    packet[2] = get_ce(env->clip.w + env->clip.x - 1, env->clip.y + env->clip.h - 1);
    packet[3] = get_ofs(env->ofs[0], env->ofs[1]);
    packet[4] = get_mode(env->dfe, env->dtd, env->tpage);
    packet[5] = get_tw(&env->tw);
    packet[6] = 0xE6000000;
    count = 7;
    if (env->isbg != 0) {
        clear.x = env->clip.x;
        clear.y = env->clip.y;
        clear.w = env->clip.w;
        clear.h = env->clip.h;
        clear.w = clear.w < 0 ? 0 : Min(clear.w, *(volatile short*)&info.w - 1);
        clear.h = clear.h < 0 ? 0 : Min(clear.h, *(volatile short*)&info.h - 1);
        if ((clear.x & 0x3F) != 0 || (clear.w & 0x3F) != 0) {
            clear.x -= env->ofs[0];
            clear.y -= env->ofs[1];
            packet[count++] = 0x60000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            packet[count++] = *(u_long*)&clear.x;
            packet[count++] = *(u_long*)&clear.w;
            clear.x += env->ofs[0];
            clear.y += env->ofs[1];
        } else {
            packet[count++] = 0x02000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            packet[count++] = *(u_long*)&clear.x;
            packet[count++] = *(u_long*)&clear.w;
        }
    }
    ((u_char*)packet)[3] = count - 1;
}

u_long get_mode(int dfe, int dtd, u_short tpage) {
    u_long version = *(volatile u_char*)&info.version;
    if ((u_long)(version - 1) < 2) {
        return (dtd ? 0xE1000800 : 0xE1000000) | (dfe ? 0x1000 : 0) | (tpage & 0x27FF);
    } else {
        return (dtd ? 0xE1000200 : 0xE1000000) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
    }
}

u_long get_cs(short x, short y) {
    x = x < 0 ? 0 : Min(x, *(volatile short*)&info.w - 1);
    y = y < 0 ? 0 : Min(y, *(volatile short*)&info.h - 1);
    if ((u_long)(*(volatile u_char*)&info.version - 1) < 2) {
        return 0xE3000000 | ((y & 0xFFF) << 12) | (x & 0xFFF);
    }
    return 0xE3000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
}

u_long get_ce(short x, short y) {
    x = x < 0 ? 0 : Min(x, *(volatile short*)&info.w - 1);
    y = y < 0 ? 0 : Min(y, *(volatile short*)&info.h - 1);
    if ((u_long)(*(volatile u_char*)&info.version - 1) < 2) {
        return 0xE4000000 | ((y & 0xFFF) << 12) | (x & 0xFFF);
    }
    return 0xE4000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
}



u_long get_ofs(short x, short y) {
    if ((u_long)(*(volatile u_char*)&info.version - 1) < 2) {
        return 0xE5000000 | ((y & 0xFFF) << 12) | (x & 0xFFF);
    } else {
        return 0xE5000000 | ((y & 0x7FF) << 11) | (x & 0x7FF);
    }
}

u_long get_tw(RECT* rect) {
    u_long code[4];
    if (rect) {
        code[0] = (rect->x & 0xFF) >> 3;
        code[2] = (-rect->w & 0xFF) >> 3;
        code[1] = (rect->y & 0xFF) >> 3;
        code[3] = (-rect->h & 0xFF) >> 3;
        return 0xE2000000 | (code[1] << 15) | (code[0] << 10) | (code[3] << 5) | code[2];
    }
    return 0;
}

u_long get_dx(DISPENV* env) {
    switch (*(volatile u_char*)&info.version) {
    case 1:
        return info.reverse ? 0x400 - env->disp.x - env->disp.w : env->disp.x;
    case 2:
        return info.reverse ? 0x400 - env->disp.x - (env->disp.w / 2) : env->disp.x / 2;
    default:
        return env->disp.x;
    }
}

u_long _status(void) {
    return *GPU_STATUS;
}

int _otc(u_long* ot, int n) {
    *DPCR |= 0x08000000;
    *DMA6_CHCR = 0;
    *DMA6_MADR = ot - 1 + n;
    *DMA6_BCR = n;
    *DMA6_CHCR = 0x11000002;
    set_alarm();
    while (*DMA6_CHCR & 0x01000000) {
        if (get_alarm()) {
            return -1;
        }
    }
    return n;
}


int _clr(RECT* rect, u32 color) {
    rect->w = rect->w < 0 ? 0 : Min(rect->w, *(volatile short*)&info.w - 1);
    rect->h = rect->h < 0 ? 0 : Min(rect->h, *(volatile short*)&info.h - 1);
    if ((rect->x & 0x3F) != 0 || (rect->w & 0x3F) != 0) {
        u_long* restore = &g_GpuClearEnv.code[7];
        g_GpuClearEnv.tag = ((u_long)restore & 0xFFFFFF) | 0x07000000;
        g_GpuClearEnv.code[0] = 0xE3000000;
        g_GpuClearEnv.code[1] = 0xE4FFFFFF;
        g_GpuClearEnv.code[2] = 0xE5000000;
        g_GpuClearEnv.code[3] = 0xE6000000;
        g_GpuClearEnv.code[4] = 0x60000000 | (color & 0xFFFFFF);
        g_GpuClearEnv.code[5] = *(u_long*)&rect->x;
        g_GpuClearEnv.code[6] = *(u_long*)&rect->w;
        *restore = 0x03FFFFFF;
        g_GpuClearEnv.code[8] = 0xE3000000 | _param(3);
        g_GpuClearEnv.code[9] = 0xE4000000 | _param(4);
        g_GpuClearEnv.code[10] = 0xE5000000 | _param(5);
    } else {
        g_GpuClearEnv.tag = 0x04FFFFFF;
        g_GpuClearEnv.code[0] = 0xE6000000;
        g_GpuClearEnv.code[1] = 0x02000000 | (color & 0xFFFFFF);
        g_GpuClearEnv.code[2] = *(u_long*)&rect->x;
        g_GpuClearEnv.code[3] = *(u_long*)&rect->w;
    }
    _cwc((u_long*)&g_GpuClearEnv);
    return 0;
}

int _dws(RECT* rect, u_long* data) {
    int to_write;
    int size;
    int rem;
    int useAltCmd;

    useAltCmd = 0;
    set_alarm();
    rect->w = rect->w < 0 ? 0 : (*(volatile short*)&info.w < rect->w ? *(volatile short*)&info.w : rect->w);
    rect->h = rect->h < 0 ? 0 : (*(volatile short*)&info.h < rect->h ? *(volatile short*)&info.h : rect->h);
    to_write = (rect->w * rect->h + 1) / 2;
    if (to_write <= 0) {
        return -1;
    }
    rem = to_write % 16;
    size = to_write / 16;
    while (!(*GPU_STATUS & STATUS_READY_TO_RECEIVE_CMD)) {
        if (get_alarm()) {
            return -1;
        }
    }

    *GPU_STATUS = STATUS_READY_TO_RECEIVE_CMD;
    *GPU_DATA = CMD_CLEAR_CACHE;
    *GPU_DATA = useAltCmd ? 0xB0000000 : CMD_COPY_CPU_TO_VRAM;
    *GPU_DATA = *(s32*)&rect->x;
    *GPU_DATA = *(s32*)&rect->w;

    for (rem--; rem != -1; rem--) {
        *GPU_DATA = *data++;
    }
    if (size) {
        *GPU_STATUS = 0x04000002;
        *DMA2_MADR = (u_long)data;
        *DMA2_BCR = size << 16 | 0x10;
        *DMA2_CHCR = 0x01000201;
    }
    return 0;
}

int _drs(RECT* rect, u_long* data) {
    int to_read;
    int size;
    int rem;

    set_alarm();
    rect->w = rect->w < 0 ? 0 : (*(volatile short*)&info.w < rect->w ? *(volatile short*)&info.w : rect->w);
    rect->h = rect->h < 0 ? 0 : (*(volatile short*)&info.h < rect->h ? *(volatile short*)&info.h : rect->h);
    to_read = (rect->w * rect->h + 1) / 2;
    if (to_read <= 0) {
        return -1;
    }
    rem = to_read % 16;
    size = to_read / 16;
    while (!(*GPU_STATUS & STATUS_READY_TO_RECEIVE_CMD)) {
        if (get_alarm()) {
            return -1;
        }
    }

    *GPU_STATUS = STATUS_READY_TO_RECEIVE_CMD;
    *GPU_DATA = CMD_CLEAR_CACHE;
    *GPU_DATA = CMD_COPY_VRAM_TO_CPU;
    *GPU_DATA = *(s32*)&rect->x;
    *GPU_DATA = *(s32*)&rect->w;

    while (!(*GPU_STATUS & STATUS_READY_TO_SEND_VRAM_TO_CPU)) {
        if (get_alarm()) {
            return -1;
        }
    }

    for (rem--; rem != -1; rem--) {
        *data++ = *GPU_DATA;
    }

    if (size != 0) {
        *GPU_STATUS = 0x04000003;
        *DMA2_MADR = (u_long)data;
        *DMA2_BCR = (size << 0x10) | 0x10;
        *DMA2_CHCR = 0x01000200;
    }

    return 0;
}

void _ctl(unsigned int status) {
    *GPU_STATUS = status;
    ctlbuf[status >> 0x18] = status & 0xFFFFFF;
}

int _getctl(int n) {
    return ctlbuf[n];
}

int _cwb(u32* data, s32 n) {
    int i;

    *GPU_STATUS = 0x04000000;
    for (i = n - 1; i != -1; i--) {
        *GPU_DATA = *data++;
    }
    return 0;
}

void _cwc(u_long* packets) {
    *GPU_STATUS = 0x04000002;
    *DMA2_MADR = (u_long)packets;
    *DMA2_BCR = 0;
    *DMA2_CHCR = 0x01000401;
}

int _param(int x) {
    *GPU_STATUS = x | 0x10000000;
    return *GPU_DATA & 0xFFFFFF;
}

int _addque(int (*exec)(u_long p1, u_long p2), u_long p1, u_long p2) {
    return _addque2(exec, p1, 0, p2);
}

int _addque2(int (*cb)(u_long, u_long), u_long arg, int size, u_long tag) {
    int i;
    u_long* src;
    int ret;

    set_alarm();
    while (((_qin + 1) & 0x3F) == _qout) {
        if (get_alarm() != 0) {
            return -1;
        }
        _exeque();
    }

    ret = SetIntrMask(0);
    info.pending = 1;
    g_GpuAddQueIntr = ret;

    if (*(volatile u_char*)&info.que_enable == 0 ||
        (_qin == _qout && (*DMA2_CHCR & 0x01000000) == 0 && info.drawSyncCb == 0)) {
        do {
        } while ((*GPU_STATUS & 0x04000000) == 0);

        cb(arg, tag);
        g_GpuLastCb.cb = cb;
        g_GpuLastCb.arg = arg;
        g_GpuLastCb.tag = tag;
        SetIntrMask(g_GpuAddQueIntr);
        return 0;
    }

    DMACallback(2, (void*)_exeque);

    if (size != 0) {
        volatile u_long* pbase = (volatile u_long*)((u_char*)_que + 12);
        i = 0;
        src = (u_long*)arg;
        while (i < size / 4) {
            *(volatile u_long*)((u_char*)pbase + _qin * 96 + i * 4) = *src;
            src++;
            i++;
        }
        _que[_qin].arg = (u_long)_que[_qin].params;
    } else {
        _que[_qin].arg = arg;
    }

    _que[_qin].tag = tag;
    _que[_qin].cb = cb;

    _qin = (_qin + 1) & 0x3F;
    SetIntrMask(g_GpuAddQueIntr);
    _exeque();
    return (_qin - _qout) & 0x3F;
}

int _exeque(void) {
    if (*DMA2_CHCR & 0x01000000) {
        return 1;
    }

    g_GpuExeQueIntr = SetIntrMask(0);

    if (_qin != _qout) {
        while ((*DMA2_CHCR & 0x01000000) == 0) {
            if ((((_qout + 1) & 0x3F) == _qin) && (*(volatile u_long*)&info.drawSyncCb == 0)) {
                DMACallback(2, 0);
            }

            while ((*GPU_STATUS & 0x04000000) == 0) {
                ;
            }

            _que[_qout].cb(_que[_qout].arg, _que[_qout].tag);
            g_GpuLastCb.cb = _que[_qout].cb;
            g_GpuLastCb.arg = _que[_qout].arg;
            g_GpuLastCb.tag = _que[_qout].tag;

            _qout = (_qout + 1) & 0x3F;
            if (_qin == _qout) {
                break;
            }
        }
    }

    SetIntrMask(g_GpuExeQueIntr);

    if ((_qin == _qout) && ((*DMA2_CHCR & 0x01000000) == 0) && (info.pending != 0) &&
        (info.drawSyncCb != 0)) {
        info.pending = 0;
        (*(void (* volatile*)())&info.drawSyncCb)();
    }

    return (_qin - _qout) & 0x3F;
}

int _reset(int mode) {
    g_GpuSavedIntr = SetIntrMask(0);
    _qout = 0;
    _qin = _qout;
    switch ((u_long)mode % 8) {
    case 0:
        *DMA2_CHCR = 0x401;
        *DPCR |= 0x800;
        *GPU_STATUS = 0;
        gpu_memset(ctlbuf, 0, sizeof(ctlbuf));
        gpu_memset((u_char*)_que, 0, sizeof(_que));
        break;
    case 1:
        *DMA2_CHCR = 0x401;
        *DPCR |= 0x800;
        *GPU_STATUS = 0x02000000;
        *GPU_STATUS = 0x01000000;
        break;
    }
    SetIntrMask(g_GpuSavedIntr);
    return ((u_long)mode % 8) == 0 ? _version(mode) : 0;
}




int _sync(int mode) {
    int queued;
    if (mode == 0) {
        set_alarm();
        while (_qin != _qout) {
            _exeque();
            if (get_alarm()) {
                return -1;
            }
        }
        while (*DMA2_CHCR & 0x01000000 || !(*GPU_STATUS & 0x04000000)) {
            if (get_alarm()) {
                return -1;
            }
        }
        return 0;
    }
    queued = ((u_long)_qin - (u_long)_qout) & 0x3F;
    if (queued) {
        _exeque();
    }
    if (*DMA2_CHCR & 0x01000000 || !(*GPU_STATUS & 0x04000000)) {
        if (!queued) {
            return 1;
        }
        return queued;
    }
    return queued;
}

void set_alarm(void) {
    g_GpuAlarmEnd = VSync(-1) + 0xF0;
    g_GpuAlarmCount = 0;
}

int get_alarm(void) {
    if (g_GpuAlarmEnd < VSync(-1) || g_GpuAlarmCount++ > 0xF0000) {
        *GPU_STATUS;
        printf("GPU timeout:que=%d,stat=%08x,chcr=%08x,madr=%08x,", (_qin - _qout) & 0x3F, *GPU_STATUS, *DMA2_CHCR,
               *DMA2_MADR);
        printf("func=(%08x)(%08x,%08x)\n", g_GpuLastCb.cb, g_GpuLastCb.arg, g_GpuLastCb.tag);

        g_GpuSavedIntr = SetIntrMask(0);
        _qin = _qout = 0;
        *DMA2_CHCR = 0x401;
        *DPCR |= 0x800;
        *GPU_STATUS = 0x02000000;
        *GPU_STATUS = 0x01000000;
        SetIntrMask(g_GpuSavedIntr);
        return -1;
    }
    return 0;
}

int _version(int mode) {
    *GPU_STATUS = 0x10000007;
    if ((*GPU_DATA & 0xFFFFFF) != 2) {
        *GPU_DATA = 0xE1001000 | (*GPU_STATUS & 0x3FFF);
        *GPU_DATA;
        if (!(*GPU_STATUS & 0x1000)) {
            return 0;
        }
        if (!(mode & 8)) {
            return 1;
        }
        *GPU_STATUS = 0x20000504;
        return 2;
    } else if (!(mode & 8)) {
        return 3;
    } else {
        *GPU_STATUS = 0x09000001;
        return 4;
    }
}

static void gpu_memset(u_char* ptr, int value, int num) {
    int i;
    for (i = num - 1; i != -1; i--) {
        *ptr++ = value;
    }
}
