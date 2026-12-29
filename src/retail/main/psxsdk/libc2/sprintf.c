//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
#include "common.h"

// libc2 sprintf. The gotos (literal/again/decimal/hex/done) share specifier tails
// and length-modifier re-dispatch inside the single format switch to match the original jump table.

typedef u8* va_list;
#define va_start(ap, last) ((ap) = (u8*)&(last) + 4)
#define va_arg(ap, type) (*(*(type**)&(ap))++)

typedef struct {
    u32 left : 1;
    u32 plus : 1;
    u32 alt : 1;
    u32 zero : 1;
    u32 hasPrec : 1;
    u32 isShort : 1;
    u32 isLong : 1;
    u32 isLongDouble : 1;
    u8 sign;
    s32 width;
    s32 prec;
} FormatSpec;

extern FormatSpec LIBC2_SPRINTF_default_fmt;

s32 strlen(u8* s);
u8* memchr(u8* s, s32 c, s32 n);
void* memmove(u8* d, u8* s, s32 n);

s32 sprintf(u8* dst, u8* fmt, ...) {
    u8 buf[512];
    FormatSpec f;
    va_list ap;
    s32 c;
    u8* p;
    u8* digits;
    s32 total;
    s32 len;
    u32 n;

    va_start(ap, fmt);
    total = 0;
    for (c = *fmt; c; c = *++fmt) {
        if (c != '%') {
            goto literal;
        }
        f = LIBC2_SPRINTF_default_fmt;
        for (;;) {
            c = *++fmt;
            if (c == '-') {
                f.left = 1;
            } else if (c == '+') {
                f.plus = 1;
            } else if (c == ' ') {
                f.sign = c;
            } else if (c == '#') {
                f.alt = 1;
            } else if (c == '0') {
                f.zero = 1;
            } else {
                break;
            }
        }
        if (c == '*') {
            f.width = va_arg(ap, s32);
            if (f.width < 0) {
                f.width = -f.width;
                f.left = 1;
            }
            c = *++fmt;
        } else {
            while (c >= '0' && c <= '9') {
                f.width = f.width * 10 + (c - '0');
                c = *++fmt;
            }
        }
        if (c == '.') {
            c = *++fmt;
            if (c == '*') {
                f.prec = va_arg(ap, s32);
                c = *++fmt;
            } else {
                while (c >= '0' && c <= '9') {
                    f.prec = f.prec * 10 + (c - '0');
                    c = *++fmt;
                }
            }
            if (f.prec >= 0) {
                f.hasPrec = 1;
            }
        }
        p = &buf[512];
        if (f.left) {
            f.zero = 0;
        }
    again:
        switch (c) {
        case 'h':
            f.isShort = 1;
            c = *++fmt;
            goto again;
        case 'l':
            f.isLong = 1;
            c = *++fmt;
            goto again;
        case 'L':
            f.isLongDouble = 1;
            c = *++fmt;
            goto again;
        case 'd':
        case 'i':
            if (f.isLong) {
                n = va_arg(ap, long);
            } else {
                n = va_arg(ap, int);
            }
            if (f.isShort) {
                n = (s16)n;
            }
            if ((s32)n < 0) {
                n = -n;
                f.sign = '-';
            } else if (f.plus) {
                f.sign = '+';
            }
            goto decimal;
        case 'u':
            if (f.isLong) {
                n = va_arg(ap, long);
            } else {
                n = va_arg(ap, int);
            }
            if (f.isShort) {
                n = (u16)n;
            }
            f.sign = 0;
        decimal:
            if (!f.hasPrec) {
                if (f.zero) {
                    f.prec = f.width;
                    if (f.sign) {
                        f.prec--;
                    }
                }
                if (f.prec <= 0) {
                    f.prec = 1;
                }
            }
            for (len = 0; n; len++) {
                *--p = n % 10 + '0';
                n /= 10;
            }
            for (; len < f.prec; len++) {
                *--p = '0';
            }
            if (f.sign) {
                *--p = f.sign;
                len++;
            }
            break;
        case 'o':
            if (f.isLong) {
                n = va_arg(ap, long);
            } else {
                n = va_arg(ap, int);
            }
            if (f.isShort) {
                n = (u16)n;
            }
            if (!f.hasPrec) {
                if (f.zero) {
                    f.prec = f.width;
                }
                if (f.prec <= 0) {
                    f.prec = 1;
                }
            }
            for (len = 0; n; len++) {
                *--p = (n & 7) + '0';
                n >>= 3;
            }
            if (f.alt && len && *p != '0') {
                *--p = '0';
                len++;
            }
            for (; len < f.prec; len++) {
                *--p = '0';
            }
            break;
        case 'p':
            f.prec = 8;
            f.isLong = 1;
            f.hasPrec = 1;
        case 'X':
            digits = "0123456789ABCDEF";
            goto hex;
        case 'x':
            digits = "0123456789abcdef";
        hex:
            if (f.isLong) {
                n = va_arg(ap, long);
            } else {
                n = va_arg(ap, int);
            }
            if (f.isShort) {
                n = (u16)n;
            }
            if (!f.hasPrec) {
                if (f.zero) {
                    f.prec = f.width;
                    if (f.alt) {
                        f.prec -= 2;
                    }
                }
                if (f.prec <= 0) {
                    f.prec = 1;
                }
            }
            for (len = 0; n; len++) {
                *--p = digits[n & 0xF];
                n >>= 4;
            }
            for (; len < f.prec; len++) {
                *--p = '0';
            }
            if (f.alt) {
                *--p = c;
                *--p = '0';
                len += 2;
            }
            break;
        case 'c':
            *--p = va_arg(ap, s32);
            len = 1;
            break;
        case 's':
            p = va_arg(ap, u8*);
            if (f.alt) {
                len = *p++;
                if (f.hasPrec && f.prec < len) {
                    len = f.prec;
                }
            } else if (!f.hasPrec) {
                len = strlen(p);
            } else {
                u8* q = memchr(p, 0, f.prec);
                len = q ? q - p : f.prec;
            }
            break;
        case 'n':
            p = va_arg(ap, u8*);
            if (f.isShort) {
                *(s16*)p = total;
            } else if (f.isLong) {
                *(s32*)p = total;
            } else {
                *(s32*)p = total;
            }
            continue;
        default:
            if (c != '%') {
                goto done;
            }
        literal:
            dst[total++] = c;
            continue;
        }
        if (len < f.width && !f.left) {
            do {
                dst[total++] = ' ';
            } while (len < --f.width);
        }
        memmove(&dst[total], p, len);
        total += len;
        while (len < f.width) {
            dst[total++] = ' ';
            len++;
        }
    }
done:
    dst[total] = 0;
    return total;
}
