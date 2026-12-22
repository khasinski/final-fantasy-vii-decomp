/* PsyQ libc sprintf (built with MIPS cc, not gcc): main executable 0x8002EBA0..0x8002F918. */
typedef struct {
    unsigned left : 1;
    unsigned plus : 1;
    unsigned alt : 1;
    unsigned zero : 1;
    unsigned hasprec : 1;
    unsigned h : 1;
    unsigned l : 1;
    unsigned L : 1;
    signed char sign;
    int width;
    int prec;
} SPEC;

extern SPEC D_80050A18;           /* all zero */
extern signed char D_80050A24[];  /* "0123456789ABCDEF" */
extern signed char D_80050A38[];  /* "0123456789abcdef" */

extern signed char *memchr(); /* memchr */
extern int strlen();   /* strlen */
extern void *memmove(); /* memmove */

int sprintf(signed char *dst, signed char *fmt, ...) {
    int c;
    int n;
    int pad;
    int count = 0;
    unsigned val;
    signed char *p;
    signed char buf[512];
    signed char *digits;
    signed char *end;
    SPEC spec;
    int *ap;

    ap = (int *)(&fmt + 1);
    for (; (c = *fmt) != 0; fmt++) {
        if (c != '%')
            goto literal;
        spec = D_80050A18;
        for (;;) {
            c = *++fmt;
            if (c == '-')
                spec.left = 1;
            else if (c == '+')
                spec.plus = 1;
            else if (c == ' ')
                spec.sign = ' ';
            else if (c == '#')
                spec.alt = 1;
            else if (c == '0')
                spec.zero = 1;
            else
                break;
        }
        if (c == '*') {
            spec.width = *ap++;
            if (spec.width < 0) {
                spec.left = 1;
                spec.width = -spec.width;
            }
            c = *++fmt;
        } else {
            while (c >= '0' && c <= '9') {
                spec.width = spec.width * 10 + c - '0', c = *++fmt;
            }
        }
        if (c == '.') {
            c = *++fmt;
            if (c == '*') {
                spec.prec = *ap++;
                c = *++fmt;
            } else {
                while (c >= '0' && c <= '9') {
                    spec.prec = spec.prec * 10 + c - '0', c = *++fmt;
                }
            }
            if (spec.prec >= 0)
                spec.hasprec = 1;
        }
        p = buf + 512;
        if (spec.left)
            spec.zero = 0;
    again:
        switch (c) {
        case 'h':
            spec.h = 1;
            c = *++fmt;
            goto again;
        case 'l':
            spec.l = 1;
            c = *++fmt;
            goto again;
        case 'L':
            spec.L = 1;
            c = *++fmt;
            goto again;
        case 'd':
        case 'i':
            if (spec.l)
                val = *ap++;
            else
                val = *ap++;
            if (spec.h)
                val = (short)val;
            if ((int)val < 0) {
                val = -val;
                spec.sign = '-';
            } else if (spec.plus)
                spec.sign = '+';
            goto decimal;
        case 'u':
            if (spec.l)
                val = *ap++;
            else
                val = *ap++;
            if (spec.h)
                val = (unsigned short)val;
            spec.sign = 0;
        decimal:
            if (!spec.hasprec) {
                if (spec.zero) {
                    spec.prec = spec.width;
                    if (spec.sign)
                        spec.prec--;
                }
                if (spec.prec <= 0)
                    spec.prec = 1;
            }
            for (n = 0; val != 0; n++) {
                *--p = val % 10 + '0';
                val /= 10;
            }
            for (; n < spec.prec; n++)
                *--p = '0';
            if (spec.sign) {
                *--p = spec.sign;
                n++;
            }
            break;
        case 'o':
            if (spec.l)
                val = *ap++;
            else
                val = *ap++;
            if (spec.h)
                val = (unsigned short)val;
            if (!spec.hasprec) {
                if (spec.zero)
                    spec.prec = spec.width;
                if (spec.prec <= 0)
                    spec.prec = 1;
            }
            for (n = 0; val != 0; n++)
                *--p = (val & 7) + '0', val >>= 3;
            if (spec.alt && n != 0 && *p != '0') {
                *--p = '0';
                n++;
            }
            for (; n < spec.prec; n++)
                *--p = '0';
            break;
        case 'p':
            spec.l = 1;
            spec.hasprec = spec.l;
            spec.prec = 8;
        case 'X':
            digits = D_80050A24;
            goto hex;
        case 'x':
            digits = D_80050A38;
        hex:
            if (spec.l)
                val = *ap++;
            else
                val = *ap++;
            if (spec.h)
                val = (unsigned short)val;
            if (!spec.hasprec) {
                if (spec.zero) {
                    spec.prec = spec.width;
                    if (spec.alt)
                        spec.prec -= 2;
                }
                if (spec.prec <= 0)
                    spec.prec = 1;
            }
            for (n = 0; val != 0; n++)
                *--p = digits[val & 15], val >>= 4;
            for (; n < spec.prec; n++)
                *--p = '0';
            if (spec.alt) {
                *--p = c;
                *--p = '0';
                n += 2;
            }
            break;
        case 'c':
            *--p = *ap++;
            n = 1;
            break;
        case 's':
            p = (signed char *)*ap++;
            if (spec.alt) {
                n = *(unsigned char *)p++;
                if (spec.hasprec && n > spec.prec)
                    n = spec.prec;
            } else if (!spec.hasprec) {
                n = strlen(p);
            } else {
                end = memchr(p, 0, spec.prec);
                if (end != 0)
                    n = end - p;
                else
                    n = spec.prec;
            }
            break;
        case 'n':
            p = (signed char *)*ap++;
            if (spec.h)
                *(short *)p = count;
            else if (spec.l)
                *(int *)p = count;
            else
                *(int *)p = count;
            continue;
        default:
            if (c != '%')
                goto done;
        literal:
            dst[count++] = c;
            continue;
        }
        if (n < spec.width && !spec.left) {
            do {
                dst[count++] = ' ';
            } while (n < --spec.width);
        }
        memmove(dst + count, p, n);
        count += n;
        if (n < spec.width) {
            do {
                dst[count++] = ' ';
            } while (++n < spec.width);
        }
    }
done:
    dst[count] = 0;
    return count;
}
