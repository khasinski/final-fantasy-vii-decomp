#ifndef GTE_EXT_H
#define GTE_EXT_H

#include <inline_c.h>

// Shared GTE helpers used across demos and retail where PsyQ's inline_c.h
// either lacks a register-to-register move or only provides the waiting (nop; nop;) form.

// Register moves between CPU and GTE (inline_c.h transfers most registers only through memory).
#define gte_mtc2(value, reg) __asm__ volatile("mtc2 %z0,$" #reg : : "rJ"(value))
#define gte_ctc2(value, reg) __asm__ volatile("ctc2 %z0,$" #reg : : "rJ"(value))
#define gte_mfc2(value, reg) __asm__ volatile("mfc2 %0,$" #reg : "=r"(value))
// Variant with a load-delay nop when the next instruction reads the result immediately.
#define gte_mfc2_n(value, reg) __asm__ volatile("mfc2 %0,$" #reg "; nop" : "=r"(value))

// A data register from or to memory, at a constant offset from a pointer.
#define gte_lwc2(reg, base, offset) __asm__ volatile("lwc2 $" #reg ",%1(%0)" : : "r"(base), "i"(offset))
#define gte_swc2(reg, base, offset)                                                                \
    __asm__ volatile("swc2 $" #reg ",%1(%0)" : : "r"(base), "i"(offset) : "memory")

#define gte_readotz(value) gte_mfc2_n(value, 7)
#define gte_readopz(value) gte_mfc2_n(value, 24)

// Bare (_b) GTE commands without the two leading nops of inline_c.h, used when
// the input GTE registers were already loaded earlier.
#define gte_rt_b() __asm__ volatile(".word 0x4A480012")
#define gte_rtps_b() __asm__ volatile(".word 0x4A180001")
#define gte_avsz4_b() __asm__ volatile(".word 0x4B68002E")
#define gte_sqr0_b() __asm__ volatile(".word 0x4AA00428")

// Waiting forms built on the bare SDK macros of inline_c.h.
#define gte_gpf0()                                                                                 \
    gte_nop();                                                                                     \
    gte_nop();                                                                                     \
    gte_gpf0_b()
#define gte_llv1()                                                                                 \
    gte_nop();                                                                                     \
    gte_nop();                                                                                     \
    gte_llv1_b()

#endif
