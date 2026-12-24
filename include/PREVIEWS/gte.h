#ifndef GTE_H
#define GTE_H

#include <gte_ext.h>

// clang-format off

// Register moves (shared definitions live in include/gte_ext.h).
#define gte_ldMAC1(src)         gte_mtc2(src, 25)
#define gte_ldMAC2(src)         gte_mtc2(src, 26)
#define gte_ldMAC3(src)         gte_mtc2(src, 27)
#define gte_rdOTZ(dst)          gte_readotz(dst)
#define gte_rdMAC0(dst)         gte_readopz(dst)
#define gte_rdMAC1(dst)         gte_mfc2_n(dst, 25)
#define gte_rdMAC2(dst)         gte_mfc2_n(dst, 26)
#define gte_rdMAC3(dst)         gte_mfc2_n(dst, 27)

// Direct stores from GTE FIFO/MAC registers (inline_c.h has no single-register swc2 for RGB0/RGB1 or offset MAC2/3).
#define gte_stRGB0(dst)         __asm__ volatile("swc2 $20, 0(%0)" : : "r"(dst) : "memory")
#define gte_stRGB1(dst)         __asm__ volatile("swc2 $21, 0(%0)" : : "r"(dst) : "memory")
#define gte_stMAC2(dst, offs)   __asm__ volatile("swc2 $26, %1(%0)" : : "r"(dst), "i"(offs) : "memory")
#define gte_stMAC3(dst, offs)   __asm__ volatile("swc2 $27, %1(%0)" : : "r"(dst), "i"(offs) : "memory")

// Writes 24-bit RGB color to GTE registers IR1-3 using $12 as scratch (matches Kawai lighting codegen).
#define gte_LoadPackedColor(color) {                                \
    __asm__ volatile("andi $12, %0, 0xFF" : : "r"(color) : "$12");  \
    __asm__ volatile("mtc2 $12, $9" : : : "$12");                   \
    __asm__ volatile("srl $12, %0, 8" : : "r"(color) : "$12");      \
    __asm__ volatile("andi $12, $12, 0xFF" : : : "$12");            \
    __asm__ volatile("mtc2 $12, $10" : : : "$12");                  \
    __asm__ volatile("srl $12, %0, 16" : : "r"(color) : "$12");     \
    __asm__ volatile("andi $12, $12, 0xFF" : : : "$12");            \
    __asm__ volatile("mtc2 $12, $11" : : : "$12");                  \
}

#define gte_LoadMAC(r0, r1, r2) {   \
    gte_ldMAC1(r0);                 \
    gte_ldMAC2(r1);                 \
    gte_ldMAC3(r2);                 \
}
// clang-format on
#endif
