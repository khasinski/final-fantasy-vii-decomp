#ifndef FIELD_GTE_H
#define FIELD_GTE_H

// GTE macros of the older SDK: one statement per instruction, the arguments go through $12 to $14.

// clang-format off
#define GTE_OP(op)          __asm__ volatile(op : : : "$12", "$13", "$14", "$15", "memory")
#define GTE_OP_ARG(op, r0)  __asm__ volatile(op : : "r"(r0) : "$12", "$13", "$14", "$15", "memory")

#define gte_ldv0(r0) {                                      \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("lwc2 $0,0($12)");                               \
    GTE_OP("lwc2 $1,4($12)");                               \
}

#define gte_ldlv0(r0) {                                     \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("lhu $14,4($12)");                               \
    GTE_OP("lhu $13,0($12)");                               \
    GTE_OP("sll $14,$14,16");                               \
    GTE_OP("or $13,$13,$14");                               \
    GTE_OP("mtc2 $13,$0");                                  \
    GTE_OP("lwc2 $1,8($12)");                               \
}

#define gte_ldrgb(r0) {                                     \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("lwc2 $6,0($12)");                               \
}

#define gte_strgb(r0) {                                     \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("swc2 $22,0($12)");                              \
}

#define gte_stlvnl(r0) {                                    \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("swc2 $25,0($12)");                              \
    GTE_OP("swc2 $26,4($12)");                              \
    GTE_OP("swc2 $27,8($12)");                              \
}

#define gte_stlvl(r0) {                                     \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("swc2 $9,0($12)");                               \
    GTE_OP("swc2 $10,4($12)");                              \
    GTE_OP("swc2 $11,8($12)");                              \
}

#define gte_ldclmv(r0) {                                    \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("lhu $13,0($12)");                               \
    GTE_OP("lhu $14,6($12)");                               \
    GTE_OP("lhu $15,12($12)");                              \
    GTE_OP("mtc2 $13,$9");                                  \
    GTE_OP("mtc2 $14,$10");                                 \
    GTE_OP("mtc2 $15,$11");                                 \
}

#define gte_stclmv(r0) {                                    \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("mfc2 $13,$9");                                  \
    GTE_OP("mfc2 $14,$10");                                 \
    GTE_OP("mfc2 $15,$11");                                 \
    GTE_OP("sh $13,0($12)");                                \
    GTE_OP("sh $14,6($12)");                                \
    GTE_OP("sh $15,12($12)");                               \
}

#define gte_SetRotMatrix(r0) {                              \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("lw $13,0($12)");                                \
    GTE_OP("lw $14,4($12)");                                \
    GTE_OP("ctc2 $13,$0");                                  \
    GTE_OP("ctc2 $14,$1");                                  \
    GTE_OP("lw $13,8($12)");                                \
    GTE_OP("lw $14,12($12)");                               \
    GTE_OP("lw $15,16($12)");                               \
    GTE_OP("ctc2 $13,$2");                                  \
    GTE_OP("ctc2 $14,$3");                                  \
    GTE_OP("ctc2 $15,$4");                                  \
}

#define gte_SetLightMatrix(r0) {                            \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("lw $13,0($12)");                                \
    GTE_OP("lw $14,4($12)");                                \
    GTE_OP("ctc2 $13,$8");                                  \
    GTE_OP("ctc2 $14,$9");                                  \
    GTE_OP("lw $13,8($12)");                                \
    GTE_OP("lw $14,12($12)");                               \
    GTE_OP("lw $15,16($12)");                               \
    GTE_OP("ctc2 $13,$10");                                 \
    GTE_OP("ctc2 $14,$11");                                 \
    GTE_OP("ctc2 $15,$12");                                 \
}

#define gte_SetColorMatrix(r0) {                            \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("lw $13,0($12)");                                \
    GTE_OP("lw $14,4($12)");                                \
    GTE_OP("ctc2 $13,$16");                                 \
    GTE_OP("ctc2 $14,$17");                                 \
    GTE_OP("lw $13,8($12)");                                \
    GTE_OP("lw $14,12($12)");                               \
    GTE_OP("lw $15,16($12)");                               \
    GTE_OP("ctc2 $13,$18");                                 \
    GTE_OP("ctc2 $14,$19");                                 \
    GTE_OP("ctc2 $15,$20");                                 \
}

#define gte_SetTransMatrix(r0) {                            \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP("lw $13,20($12)");                               \
    GTE_OP("lw $14,24($12)");                               \
    GTE_OP("ctc2 $13,$5");                                  \
    GTE_OP("lw $15,28($12)");                               \
    GTE_OP("ctc2 $14,$6");                                  \
    GTE_OP("ctc2 $15,$7");                                  \
}

#define gte_SetBackColor(r0, r1, r2) {                      \
    GTE_OP_ARG("move $12,%0", r0);                          \
    GTE_OP_ARG("move $13,%0", r1);                          \
    GTE_OP_ARG("move $14,%0", r2);                          \
    GTE_OP("sll $12,$12,4");                                \
    GTE_OP("sll $13,$13,4");                                \
    GTE_OP("sll $14,$14,4");                                \
    GTE_OP("ctc2 $12,$13");                                 \
    GTE_OP("ctc2 $13,$14");                                 \
    GTE_OP("ctc2 $14,$15");                                 \
}

#define gte_rt() {                                          \
    GTE_OP("nop");                                          \
    GTE_OP("nop");                                          \
    GTE_OP(".word 0x4A480012");                             \
}

#define gte_rtir() {                                        \
    GTE_OP("nop");                                          \
    GTE_OP("nop");                                          \
    GTE_OP(".word 0x4A49E012");                             \
}

#define gte_nccs() {                                        \
    GTE_OP("nop");                                          \
    GTE_OP("nop");                                          \
    GTE_OP(".word 0x4B08041B");                             \
}

// r2 = r0 * r1
#define gte_CompMatrix(r0, r1, r2) {                        \
    gte_SetRotMatrix(r0);                                   \
    gte_ldclmv(r1);                                         \
    gte_rtir();                                             \
    gte_stclmv(r2);                                         \
    gte_ldclmv((u8*)(r1) + 2);                              \
    gte_rtir();                                             \
    gte_stclmv((u8*)(r2) + 2);                              \
    gte_ldclmv((u8*)(r1) + 4);                              \
    gte_rtir();                                             \
    gte_stclmv((u8*)(r2) + 4);                              \
    gte_SetTransMatrix(r0);                                 \
    gte_ldlv0((u8*)(r1) + 20);                              \
    gte_rt();                                               \
    gte_stlvl((u8*)(r2) + 20);                              \
}
// clang-format on

#endif
