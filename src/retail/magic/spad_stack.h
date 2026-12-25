#ifndef RETAIL_MAGIC_SPAD_STACK_H
#define RETAIL_MAGIC_SPAD_STACK_H

// Runs what is between the two macros with its stack in the scratchpad, as in the samples
// of the SDK. The caller's stack pointer is kept in the word at the address, and the stack
// grows down from there. This stays assembly: C has no way to set $sp.
#define SPAD_STACK 0x1F8003FC // the last word of the scratchpad

#define SetSpadStack(address)                                                                                          \
    {                                                                                                                  \
        __asm__ volatile("move $8,%0" : : "r"(address) : "$8", "memory");                                              \
        __asm__ volatile("sw $sp,0($8)");                                                                              \
        __asm__ volatile("addiu $8,$8,-4");                                                                            \
        __asm__ volatile("move $sp,$8");                                                                               \
    }

#define ResetSpadStack()                                                                                               \
    {                                                                                                                  \
        __asm__ volatile("addiu $sp,$sp,4");                                                                           \
        __asm__ volatile("lw $sp,0($sp)");                                                                             \
    }

#endif
