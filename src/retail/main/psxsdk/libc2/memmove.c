//! PSYQ=3.3
// Provenance: written here from the disassembly, see docs/sdk-sources.md.

unsigned char* memmove(unsigned char* dest, unsigned char* src, int n) {
    if (dest >= src) {
        while (n-- > 0) {
            dest[n] = src[n];
        }
    } else {
        while (n-- > 0) {
            *dest++ = *src++;
        }
    }
    return dest;
}
