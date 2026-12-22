/* PsyQ SIO console driver ("siocons"): main executable 0x80034CB8..0x80036220. */
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;

typedef struct {
    u_char data; u_char pad[3];
    u_short stat; u_short pad6;
    u_short mode; u_short ctrl;
    u_short padC; u_short baud;
} SIO;
typedef struct { int flag; int f4; char *buf; int count; int f10; int f14; int err; } IOB;

extern SIO *D_80050BE0;
extern int D_80050BE4[];
extern int *D_80050BF4;
extern int D_80050BFC[];
extern char D_80050C20[];
extern int D_80050C38[];
extern char D_80050C98[];
extern int D_80050E38, D_80050E3C, D_80050E40;
extern char *D_80050E44, *D_80050E48;
extern int D_80050E4C, D_80050E50, D_80050E54, D_80050E58, D_80050E5C;

#define DELAY() { volatile int i = 1500; i -= 1; while (i > 0) i -= 1; }

int func_80034CB8() {
    D_80050E5C = 8;
    D_80050BE0->ctrl = 0x50;
    DELAY();
    D_80050BE0->baud = 0xD8;
    D_80050E58 = 0xD8;
    D_80050BE0->mode = 0xCE;
    D_80050E38 = 0xCE;
    D_80050E3C = D_80050BE0->ctrl = D_80050BFC[D_80050E5C];
    D_80050E40 = 3;
    SysEnqIntRP(3, D_80050BE4);
    D_80050BF4[1] |= 0x100;
    D_80050E48 = 0;
    D_80050E44 = 0;
    D_80050E50 = 0;
    D_80050E4C = 0;
    D_80050E54 = 0;
}

int func_80034DF8(baud)
register int baud;
{
    DELAY();
    baud = D_80050BE0->baud = 0x1FA400 / baud;
    DELAY();
    D_80050BE0->ctrl |= 0x10;
    DELAY();
}

int func_80034F38(a)
int a;
{
    D_80050BE0->ctrl |= 0x10;
    DELAY();
    D_80050BE0->mode = D_80050E38;
    DELAY();
    D_80050BE0->ctrl = D_80050E3C;
    DELAY();
    return 0;
}

int func_80035060(file, op)
IOB *file; int op;
{
    register IOB *f = file;

    if (op == 1) {
        if (f->flag & 0x8000) {
            if (D_80050E48 == 0) {
                if (f->count != 0) {
                    D_80050E48 = f->buf;
                    D_80050E50 = f->count;
                    if (D_80050BE0->stat & 0x38) {
                        D_80050BE0->ctrl |= 0x10;
                        f->err = 5;
                        return -1;
                    }
                    D_80050E3C |= 0x826;
                    if (D_80050E54 == 0) {
                        D_80050BE0->ctrl = D_80050E3C;
                        DELAY();
                    }
                }
                return 0;
            }
            f->err = 16;
            return -1;
        }
        if (D_80050E48 != 0) {
            f->err = 16;
            return -1;
        }
        if (f->count != 0) {
            D_80050E48 = f->buf;
            D_80050E50 = f->count;
            D_80050BE0->ctrl |= 4;
            while (D_80050E50 != 0) {
                while (!(D_80050BE0->stat & 2)) {
                    if (D_80050BE0->stat & 0x38) {
                        f->err = 5;
                        D_80050BE0->ctrl |= 0x10;
                        goto rdone;
                    }
                }
                *D_80050E48++ = D_80050BE0->data;
                D_80050E50--;
            }
        rdone:
            D_80050BE0->ctrl &= ~4;
            DeliverEvent(0xF000000B, 0x400);
        }
        D_80050E48 = 0;
        return f->count - D_80050E50;
    } else if (op == 2 && (f->flag & 2)) {
        if (f->flag & 0x8000) {
            if (D_80050E44 == 0) {
                if (f->count != 0) {
                    D_80050E44 = f->buf;
                    D_80050E4C = f->count;
                    D_80050E3C |= 0x1001;
                    if (D_80050E54 == 0) {
                        D_80050BE0->ctrl = 0x10;
                        D_80050BE0->ctrl = D_80050E3C;
                    }
                }
                return 0;
            }
            f->err = 16;
            return -1;
        }
        if (D_80050E44 != 0) {
            f->err = 16;
            return -1;
        }
        if (f->count != 0) {
            D_80050E44 = f->buf;
            D_80050E4C = f->count;
            D_80050BE0->ctrl |= 1;
            while (D_80050E4C != 0) {
                while (!(D_80050BE0->stat & 1)) {
                    if (!(D_80050BE0->stat & 0x180)) {
                        f->err = 32;
                        goto wdone;
                    }
                    if (D_80050BE0->stat & 0x38) {
                        f->err = 5;
                        D_80050BE0->ctrl |= 0x10;
                        goto wdone;
                    }
                }
                D_80050BE0->data = *D_80050E44++;
                D_80050E4C--;
            }
        wdone:
            D_80050BE0->ctrl &= ~1;
            DeliverEvent(0xF000000B, 0x800);
        }
        D_80050E44 = 0;
        return f->count - D_80050E4C;
    }
    _ioabort(D_80050C20);
}

int func_800355B4(file)
IOB *file;
{
    register IOB *f = file;

    if (f->flag & 2) {
        D_80050E44 = 0;
        D_80050E4C = 0;
    }
    if (f->flag & 1) {
        D_80050E48 = 0;
        D_80050E50 = 0;
    }
}

int func_80035604() {
}

int func_8003560C() {
    if ((D_80050BF4[0] & D_80050BF4[1] & 0x100) != 0x100)
        return 0;
    D_80050E54 = 1;
    D_80050BE0->ctrl &= 0xFFDD;
    return 1;
}

int func_80035668() {
    if (D_80050E40 & 1)
        D_80050BF4[0] = ~0x100;
    if (!(D_80050BE0->stat & 0x38)) {
        func_80035774();
        D_80050BE0->ctrl |= 0x10;
        DELAY();
    } else {
        DeliverEvent(0xF000000B, 0x8000);
    }
    D_80050BE0->ctrl = D_80050E3C;
    D_80050E54 = 0;
    if (D_80050E40 & 2)
        ReturnFromException();
}

int func_80035774() {
    while (D_80050E48 != 0 && (D_80050BE0->stat & 2)) {
        *D_80050E48++ = D_80050BE0->data;
        if (--D_80050E50 == 0) {
            D_80050BE0->ctrl = D_80050E3C &= ~0x826;
            DELAY();
            D_80050E48 = 0;
            DeliverEvent(0xF000000B, 0x400);
            break;
        }
    }
}

int func_800358B8(mode)
int mode;
{
    D_80050E40 = mode;
}

int AddSIO() {
    AddDrv(D_80050C38);
    FlushCache();
}

int DelSIO() {
    DelDrv(D_80050C98);
    FlushCache();
}

int func_8003591C(cmd, arg, val)
u_int cmd, arg, val;
{
    int ret = 0;

    switch (cmd) {
    case 0:
        switch (arg) {
        case 0: ret = D_80050BE0->stat; break;
        case 1: ret = D_80050BE0->ctrl; break;
        case 2: ret = D_80050BE0->mode; break;
        case 3: ret = D_80050BE0->baud; break;
        case 4: ret = D_80050BE0->data; break;
        default: ret = -1; break;
        }
        break;
    case 1:
        switch (arg) {
        case 0: D_80050BE0->stat = val & 0xFF; break;
        case 1: D_80050BE0->ctrl = val & 0xFF; break;
        case 2: D_80050BE0->mode = val & 0xFF; break;
        case 3: D_80050BE0->baud = val & 0xFF; break;
        case 4: D_80050BE0->data = val; break;
        default: ret = -1; break;
        }
        break;
    case 2:
        switch (arg) {
        case 0:
            D_80050BE0->ctrl |= 0x40;
            DELAY();
            D_80050BE0->mode = D_80050E38;
            DELAY();
            D_80050BE0->ctrl = D_80050E3C;
            DELAY();
            D_80050BE0->baud = D_80050E58;
            DELAY();
            break;
        case 1:
            D_80050BE0->ctrl |= 0x10;
            DELAY();
            break;
        case 2:
            while (D_80050BE0->stat & 2) {
                volatile u_char c[4];
                c[0] = D_80050BE0->data;
            }
            break;
        default:
            ret = -1;
            break;
        }
        break;
    case 3:
        ret = 0x1FA400 / arg;
        break;
    default:
        ret = -1;
        break;
    }
    return ret;
}

#ifndef NO_80035D44 /* 2 words differ */
int func_80035D44(cmd, arg, val)
u_int cmd, arg, val;
{
    int ret = 0;

    switch (cmd) {
    case 0:
        switch (arg) {
        case 0:
            ret = func_8003591C(cmd, arg, val);
            break;
        case 1:
            val = func_8003591C(cmd, arg, val);
            ret = ((val & 2) ? 1 : 0) | ((val & 0x20) ? 2 : 0);
            break;
        case 2:
            break;
        case 3:
            ret = 0x1FA400 / func_8003591C(cmd, arg, val);
            break;
        case 4:
            ret = D_80050E5C;
            break;
        case 5:
            if (val == 0)
                ret = D_80050E4C;
            else if (val == 1)
                ret = D_80050E50;
            else
                ret = -1;
            break;
        }
        break;
    case 1:
        switch (arg) {
        case 1:
            D_80050E3C &= ~0x22;
            D_80050E3C |= (val & 1) ? 2 : 0;
            D_80050E3C |= (val & 2) ? 0x20 : 0;
            func_8003591C(cmd, arg, D_80050E3C);
            break;
        case 2:
            ret = func_8003591C(cmd, arg, D_80050E38 = val);
            break;
        case 3:
            D_80050E58 = func_8003591C(3, val, 0);
            ret = func_8003591C(cmd, arg, D_80050E58);
            break;
        case 4:
            D_80050E5C = arg;
            D_80050E3C &= ~0x300;
            func_8003591C(1, 2, D_80050E3C |= D_80050BFC[D_80050E5C]);
            break;
        default:
            ret = -1;
            break;
        }
        break;
    case 2:
        switch (arg) {
        case 0:
        case 1:
            ret = func_8003591C(cmd, arg, val);
            break;
        case 2:
            D_80050E44 = 0;
            D_80050E4C = 0;
            D_80050BE0->ctrl = D_80050E3C &= ~0x1001;
            DELAY();
            break;
        case 3:
            D_80050E48 = 0;
            D_80050E50 = 0;
            D_80050BE0->ctrl = D_80050E3C &= ~0x826;
            DELAY();
            break;
        default:
            ret = -1;
            break;
        }
        break;
    case 3:
        ret = (func_8003591C(0, 0, 0) & 0x180) == 0x180;
        break;
    default:
        ret = -1;
        break;
    }
    return ret;
}
#endif
