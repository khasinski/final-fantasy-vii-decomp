/* PsyQ libc memmove (built with MIPS cc, not gcc): main executable 0x8002F940..0x8002F9C8. */
typedef unsigned char u_char;

void *memmove(dst, src, len)
u_char *dst, *src;
int len;
{
    register u_char *d = dst;
    register u_char *s = src;
    register int n = len;

    if (d >= s) {
        while (n-- > 0)
            d[n] = s[n];
    } else {
        while (n-- > 0)
            *d++ = *s++;
    }
    return d;
}
