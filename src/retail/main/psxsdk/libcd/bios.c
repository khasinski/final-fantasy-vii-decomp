//! PSYQ=3.3
//! GUIDE: PSYQ=4.0
#include "libcd_private.h"
#include <libetc.h>

#define DMA_BUSY 0x01000000
#define TIMEOUT_VSYNC 960
#define TIMEOUT_POLLS 0x3C0000

// What getintr returns
#define INTR_ACKNOWLEDGE 1
#define INTR_SYNC 2
#define INTR_READY 4

typedef struct {
    u_char sync;
    u_char ready;
    u_char end;
} CdIntr;

typedef struct {
    volatile CdIntr* intr;
    u_char (*result)[8];
    u_char* com;
    int* status;
    CdlLOC* pos;
    char* version;
} CdTab;

CdlCB CD_cbsync = NULL;
CdlCB CD_cbready = NULL;
int CD_cbread = 0;
int CD_debug = 0;
int CD_status = 0;
int CD_status1 = 0;
int CD_nopen = 0;
CdlLOC CD_pos = {2, 0, 0, 0};
u_char CD_mode = 0;
u_char CD_com = 0;

char* CD_comstr[] = {
    "CdlSync",    "CdlNop",       "CdlSetloc",  "CdlPlay",  "CdlForward", "CdlBackword", "CdlReadN", "CdlStandby",
    "CdlStop",    "CdlPause",     "CdlReset",   "CdlMute",  "CdlDemute",  "CdlSetfilter", "CdlSetmode", "?",
    "CdlGetlocL", "CdlGetlocP",   "?",          "CdlGetTN", "CdlGetTD",   "CdlSeekL",    "CdlSeekP", "?",
    "?",          "?",            "?",          "CdlReadS", "?",          "?",           "?",        "?",
};
char* CD_intstr[] = {
    "NoIntr", "DataReady", "Complete", "Acknowledge", "DataEnd", "DiskError", "?", "?",
};

// Attributes of the commands
static int ComAttr[4][32] = {
    // answers a second time when it is complete
    {
        0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0,
    },
    // clears the last sector
    {
        0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0,
    },
    // the answer begins with the status
    {
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    },
    // number of parameters
    {
        0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0,
        0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    },
};
#define com_complete ComAttr[0]
#define com_clears_ready ComAttr[1]
#define com_has_status ComAttr[2]
#define com_params ComAttr[3]

static volatile u_char* reg0 = (u_char*)0x1F801800;
static volatile u_char* reg1 = (u_char*)0x1F801801;
static volatile u_char* reg2 = (u_char*)0x1F801802;
static volatile u_char* reg3 = (u_char*)0x1F801803;
static volatile u_long* com_delay = (u_long*)0x1F801020;
static volatile u_short* spu = (u_short*)0x1F801C00;
static volatile CdIntr Intr = {0, 0, 0};

static u_char Result[3][8]; // of CdSync, CdReady and the end of the data
static struct {
    int vsync; // time limit
    int count; // of polls
    char* name;
} Alarm;

static inline void copy_result(u_char* dst, volatile u_char* src) {
    int n = 8;

    if (dst) {
        while (n--) {
            *dst++ = *src++;
        }
    }
}

static inline void set_alarm(char* name) {
    Alarm.vsync = VSync(-1) + TIMEOUT_VSYNC;
    Alarm.count = 0;
    Alarm.name = name;
}

static inline int get_alarm(void) {
    if (VSync(-1) > Alarm.vsync || Alarm.count++ > TIMEOUT_POLLS) {
        puts("CD timeout: ");
        printf("%s:(%s) Sync=%s, Ready=%s\n", Alarm.name, CD_comstr[CD_com], CD_intstr[Intr.sync],
               CD_intstr[Intr.ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

static int getintr(void);

static inline void callback_all(void) {
    int index = *reg0 & 3;
    int intr;

    while ((intr = getintr()) != 0) {
        if ((intr & INTR_READY) && CD_cbready) {
            CD_cbready(Intr.ready, Result[1]);
        }
        if ((intr & INTR_SYNC) && CD_cbsync) {
            CD_cbsync(Intr.sync, Result[0]);
        }
    }
    *reg0 = index;
}

// Take the interrupt of the drive and its answer.
static int getintr(void) {
    volatile u_char intr;
    volatile u_char result[8];
    int count;
    int i;
    int error = 0;

    *reg0 = 1;
    intr = *reg3 & 7;
    if (intr == 0) {
        return 0;
    }
    while (intr != (*reg3 & 7)) {
        intr = *reg3 & 7;
    }
    for (count = 0; count < 8; count++) {
        if (!(*reg0 & 0x20)) {
            break;
        }
        result[count] = *reg1;
    }
    for (i = count; i < 8; i++) {
        result[i] = 0;
    }
    *reg0 = 1;
    *reg3 = 7;
    *reg2 = 7;

    if (intr != CdlAcknowledge || com_has_status[CD_com]) {
        if (!(CD_status & CdlStatShellOpen) && (result[0] & CdlStatShellOpen)) {
            CD_nopen++;
        }
        CD_status = result[0];
        CD_status1 = result[1];
        error = CD_status & (CdlStatShellOpen | CdlStatIdError | CdlStatSeekError | CdlStatError);
    }
#ifdef RETAIL_GUIDE // the newer library is quiet without CD_debug
    if (intr == CdlDiskError && CD_debug > 0) {
        printf("DiskError: ");
#else
    if (intr == CdlDiskError) {
        puts("DiskError: ");
#endif
        if (CD_debug > 0) {
            printf("com=%s,code=(%02x:%02x)\n", CD_comstr[CD_com], CD_status, CD_status1);
        }
    }
    switch (intr) {
    case CdlAcknowledge:
        if (error) {
            Intr.sync = CdlDiskError;
            copy_result(Result[0], result);
            return INTR_SYNC;
        }
        if (com_complete[CD_com]) {
            Intr.sync = CdlAcknowledge;
            copy_result(Result[0], result);
            return INTR_ACKNOWLEDGE;
        }
        Intr.sync = CdlComplete;
        copy_result(Result[0], result);
        return INTR_SYNC;
    case CdlComplete:
        Intr.sync = error ? CdlDiskError : CdlComplete;
        copy_result(Result[0], result);
        return INTR_SYNC;
    case CdlDataReady:
        if (error && count == 1) {
            error = 0;
        }
        Intr.ready = error ? CdlDiskError : CdlDataReady;
        copy_result(Result[1], result);
        *reg0 = 0;
        *reg3 = 0;
        return INTR_READY;
    case CdlDataEnd:
        Intr.ready = Intr.end = CdlDataEnd;
        copy_result(Result[2], result);
        copy_result(Result[1], result);
        return INTR_READY;
    case CdlDiskError:
        Intr.sync = Intr.ready = CdlDiskError;
        copy_result(Result[0], result);
        copy_result(Result[1], result);
        return INTR_SYNC | INTR_READY;
    default:
        puts("CDROM: unknown intr");
        printf("(%d)\n", intr);
#ifdef RETAIL_GUIDE
        return 0;
#else
        return -1;
#endif
    }
}

int CD_sync(int mode, u_char* result) {
    int intr;

    set_alarm("CD_sync");
    do {
        if (get_alarm()) {
            return -1;
        }
        if (CheckCallback()) {
            callback_all();
        }
        intr = Intr.sync;
        if (intr == CdlComplete || intr == CdlDiskError) {
            Intr.sync = CdlComplete;
            copy_result(result, Result[0]);
            return intr;
        }
    } while (mode == 0);
    return 0;
}

int CD_ready(int mode, u_char* result) {
    int intr;

    set_alarm("CD_ready");
    do {
        if (get_alarm()) {
            return -1;
        }
        if (CheckCallback()) {
            callback_all();
        }
        intr = Intr.end;
        if (intr) {
            Intr.end = 0;
            copy_result(result, Result[2]);
            return intr;
        }
        intr = Intr.ready;
        if (intr) {
            Intr.ready = 0;
            copy_result(result, Result[1]);
            return intr;
        }
    } while (mode == 0);
    return 0;
}

// Send a command to the drive.
int CD_cw(u_char com, u_char* param, u_char* result, s32 noWait) {
    int i;

    if (CD_debug >= 2) {
        printf("%s...\n", CD_comstr[com]);
    }
    if (com_params[com] && param == NULL) {
        if (CD_debug > 0) {
            printf("%s: no param\n", CD_comstr[com]);
        }
        return -2;
    }
    CD_sync(0, NULL);
    if (com == CdlSetloc) {
        for (i = 0; i < 4; i++) {
            ((u_char*)&CD_pos)[i] = param[i];
        }
    }
#ifdef RETAIL_GUIDE // the newer library does not wait for the answer
    if (com == CdlSetmode) {
        CD_mode = param[0];
    }
#endif
    Intr.sync = 0;
    if (com_clears_ready[com]) {
        Intr.ready = 0;
    }
    *reg0 = 0;
    for (i = 0; i < com_params[com]; i++) {
        *reg2 = param[i];
    }
    CD_com = com;
    *reg1 = com;
    if (noWait) {
        return 0;
    }

    set_alarm("CD_cw");
    while (Intr.sync == 0) {
        if (get_alarm()) {
            return -1;
        }
        if (CheckCallback()) {
            callback_all();
        }
    }
#ifndef RETAIL_GUIDE
    if (Intr.sync == CdlComplete && com == CdlSetmode) {
        CD_mode = param[0];
    }
#endif
    copy_result(result, Result[0]);
    return Intr.sync == CdlDiskError ? -1 : 0;
}

static inline void set_volume(CdlATV* vol) {
    *reg0 = 2;
    *reg2 = vol->val0;
    *reg3 = vol->val1;
    *reg0 = 3;
    *reg1 = vol->val2;
    *reg2 = vol->val3;
    *reg3 = 0x20;
}

static inline void flush(void) {
    *reg0 = 1;
    while (*reg3 & 7) {
        *reg0 = 1;
        *reg3 = 7;
        *reg2 = 7;
    }
    Intr.ready = Intr.end = 0;
    Intr.sync = CdlComplete;
    *reg0 = 0;
    *reg3 = 0;
    *com_delay = 0x1325;
}

int CD_vol(CdlATV* vol) {
    set_volume(vol);
    return 0;
}

void CD_flush(void) { flush(); }

// Turn the sound of the drive on if nobody has set the volume of the SPU.
int CD_initvol(void) {
    CdlATV vol;

    if (spu[0x1B8 / 2] == 0 && spu[0x1BA / 2] == 0) {
        spu[0x180 / 2] = 0x3FFF; // main volume
        spu[0x182 / 2] = 0x3FFF;
    }
    spu[0x1B0 / 2] = 0x3FFF; // volume of the drive
    spu[0x1B2 / 2] = 0x3FFF;
    spu[0x1AA / 2] = 0xC001; // control
    vol.val0 = vol.val2 = 0x80;
    vol.val1 = vol.val3 = 0;
    set_volume(&vol);
    return 0;
}

static void callback(void);

static inline void init_intr(void) {
    CD_cbsync = CD_cbready = NULL;
    CD_status = CD_status1 = 0;
    ResetCallback();
    InterruptCallback(2, callback);
}

void CD_initintr(void) { init_intr(); }

int CD_init(void) {
#ifdef RETAIL_GUIDE
#define VERSION "$Id: bios.c,v 1.81 1996/12/16 06:24:14 makoto Exp $"
#else
#define VERSION "$Id: bios.c,v 1.76 1996/04/03 04:34:23 suzu Exp $"
#endif
    static CdTab tab = {&Intr, Result, &CD_com, &CD_status, &CD_pos, VERSION};

    puts("CD_init:");
    printf("addr=%08x\n", &tab);
    CD_mode = CD_com = 0;
    init_intr();
    flush();
    CD_cw(CdlNop, NULL, NULL, 0);
    if (CD_status & CdlStatShellOpen) {
        CD_cw(CdlNop, NULL, NULL, 0);
    }
    if (CD_cw(CdlReset, NULL, NULL, 0)) {
        return -1;
    }
    if (CD_cw(CdlDemute, NULL, NULL, 0)) {
        return -1;
    }
    return CD_sync(0, NULL) != CdlComplete ? -1 : 0;
}

static volatile u_long* dv5_delay = (u_long*)0x1F801018;
static volatile u_long* d_pcr = (u_long*)0x1F8010F0;
static volatile u_long* d3_madr = (u_long*)0x1F8010B0;
static volatile u_long* d3_bcr = (u_long*)0x1F8010B4;
static volatile u_long* d3_chcr = (u_long*)0x1F8010B8;

int CD_datasync(int mode) {
    set_alarm("CD_datasync");
    while (1) {
        if (get_alarm()) {
            return -1;
        }
        if (*d3_chcr & DMA_BUSY) {
            if (mode) {
                return 1;
            }
        } else {
            return 0;
        }
    }
}

int CD_getsector(void* madr, int size) {
    *reg0 = 0;
    *reg3 = 0x80;
    *dv5_delay = 0x20943;
    *com_delay = 0x1323;
    *d_pcr |= 0x8000;
    *d3_madr = (u_long)madr;
    *d3_bcr = size | 0x10000;
    while (!(*reg0 & 0x40)) {
    }
    *d3_chcr = 0x11000000;
    while (*d3_chcr & DMA_BUSY) {
    }
    *com_delay = 0x1325;
    return 0;
}

void CD_set_test_parmnum(int num) { com_params[0x19] = num; }

static void callback(void) { callback_all(); }
