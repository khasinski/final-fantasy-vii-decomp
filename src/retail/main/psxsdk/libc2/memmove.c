//! PSYQ=3.3
// Provenance: rage-racer-decomp (src/main/PAL/lib/libc/memmove.c), see docs/sdk-sources.md.

void* memmove(unsigned char* dest, const unsigned char* src, int count) {
    if (dest >= src) {
        while (count-- > 0) {
            dest[count] = src[count];
        }
    } else {
        while (count-- > 0) {
            *dest++ = *src++;
        }
    }

    return dest;
}
