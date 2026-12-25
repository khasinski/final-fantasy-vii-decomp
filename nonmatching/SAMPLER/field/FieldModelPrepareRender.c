#include "common.h"

// NON-MATCHING: 2 of 174 words differ (frame size 0x38 here, 0x3C in the demo).
// Same behaviour in emulation.
// Sampler field FieldModelPrepareRender: the demo's FieldModelPrepareRender - loads the
// GTE matrix of every model part (composed with the parent model's matrix when
// there is one) and queues the part's packets with FieldModelAddToRender.
// The macros are PsyQ inline_c.h style, one GTE step each.
#define func_800A6880_CLOB "$13", "$14", "$15", "memory"
#define func_800A6880_SetMatrix(m) { \
        __asm__ volatile("lw $13,0(%0)" : : "r"(m) : func_800A6880_CLOB); \
        __asm__ volatile("lw $14,4(%0)" : : "r"(m) : func_800A6880_CLOB); \
        __asm__ volatile("ctc2 $13,$0" : : : func_800A6880_CLOB); \
        __asm__ volatile("ctc2 $14,$1" : : : func_800A6880_CLOB); \
        __asm__ volatile("lw $13,8(%0)" : : "r"(m) : func_800A6880_CLOB); \
        __asm__ volatile("lw $14,12(%0)" : : "r"(m) : func_800A6880_CLOB); \
        __asm__ volatile("lw $15,16(%0)" : : "r"(m) : func_800A6880_CLOB); \
        __asm__ volatile("ctc2 $13,$2" : : : func_800A6880_CLOB); \
        __asm__ volatile("ctc2 $14,$3" : : : func_800A6880_CLOB); \
        __asm__ volatile("ctc2 $15,$4" : : : func_800A6880_CLOB); \
        __asm__ volatile("lw $13,20(%0)" : : "r"(m) : func_800A6880_CLOB); \
        __asm__ volatile("lw $14,24(%0)" : : "r"(m) : func_800A6880_CLOB); \
        __asm__ volatile("lw $15,28(%0)" : : "r"(m) : func_800A6880_CLOB); \
        __asm__ volatile("ctc2 $13,$5" : : : func_800A6880_CLOB); \
        __asm__ volatile("ctc2 $14,$6" : : : func_800A6880_CLOB); \
        __asm__ volatile("ctc2 $15,$7" : : : func_800A6880_CLOB); }
#define func_800A6880_move(d, s) __asm__ volatile("move %0,%1" : "=r"(d) : "r"(s))
#define func_800A6880_ldclmv(p) { \
        __asm__ volatile("lhu $13,0(%0)" : : "r"(p) : func_800A6880_CLOB); \
        __asm__ volatile("lhu $14,6(%0)" : : "r"(p) : func_800A6880_CLOB); \
        __asm__ volatile("lhu $15,12(%0)" : : "r"(p) : func_800A6880_CLOB); \
        __asm__ volatile("mtc2 $13,$9" : : : func_800A6880_CLOB); \
        __asm__ volatile("mtc2 $14,$10" : : : func_800A6880_CLOB); \
        __asm__ volatile("mtc2 $15,$11" : : : func_800A6880_CLOB); }
#define func_800A6880_stclmv(p) { \
        __asm__ volatile("mfc2 $13,$9" : : : func_800A6880_CLOB); \
        __asm__ volatile("mfc2 $14,$10" : : : func_800A6880_CLOB); \
        __asm__ volatile("mfc2 $15,$11" : : : func_800A6880_CLOB); \
        __asm__ volatile("sh $13,0(%0)" : : "r"(p) : func_800A6880_CLOB); \
        __asm__ volatile("sh $14,6(%0)" : : "r"(p) : func_800A6880_CLOB); \
        __asm__ volatile("sh $15,12(%0)" : : "r"(p) : func_800A6880_CLOB); }
#define func_800A6880_ldlv0(p) { \
        __asm__ volatile("lhu $14,4(%0)" : : "r"(p) : func_800A6880_CLOB); \
        __asm__ volatile("lhu $13,0(%0)" : : "r"(p) : func_800A6880_CLOB); \
        __asm__ volatile("sll $14,$14,16" : : : func_800A6880_CLOB); \
        __asm__ volatile("or $13,$14,$13" : : : func_800A6880_CLOB); \
        __asm__ volatile("mtc2 $13,$0" : : : func_800A6880_CLOB); \
        __asm__ volatile("lwc2 $1,8(%0)" : : "r"(p) : func_800A6880_CLOB); }
#define func_800A6880_stlvnl(p) { \
        __asm__ volatile("swc2 $9,0(%0)" : : "r"(p) : func_800A6880_CLOB); \
        __asm__ volatile("swc2 $10,4(%0)" : : "r"(p) : func_800A6880_CLOB); \
        __asm__ volatile("swc2 $11,8(%0)" : : "r"(p) : func_800A6880_CLOB); }
#define func_800A6880_nop2() { \
        __asm__ volatile("nop" : : : func_800A6880_CLOB); \
        __asm__ volatile("nop" : : : func_800A6880_CLOB); }
#define func_800A6880_rtir() { func_800A6880_nop2(); \
        __asm__ volatile(".word 0x4A49E012" : : : func_800A6880_CLOB); }
#define func_800A6880_rt() { func_800A6880_nop2(); \
        __asm__ volatile(".word 0x4A480012" : : : func_800A6880_CLOB); }
typedef struct { s16 m[3][3]; s32 t[3]; } func_800A6880_Matrix;
typedef struct { u8 pad0[0x12]; s16 bone; u16 visible; u8 pad16[0x2E]; } func_800A6880_Part;
typedef struct {
    u16 active; s16 parentId; u16 numParts; u8 pad6[0x1A];
    func_800A6880_Part* parts;
    func_800A6880_Matrix* matrices;
} func_800A6880_Model;
extern void func_800A6880_AddToRender(func_800A6880_Part* part) __asm__("FieldModelAddToRender");
void func_800A6880_c(func_800A6880_Model* model) __asm__("FieldModelPrepareRender");
void func_800A6880_c(func_800A6880_Model* model) {
    func_800A6880_Matrix* scr = (func_800A6880_Matrix*)0x1F800000;
    u32 i;
    u32 n;

    if (model->active) {
        n = model->numParts;
        for (i = 0; i < n; i++) {
            register func_800A6880_Part* parts __asm__("$2") = model->parts;
            func_800A6880_Part* part = &model->parts[i];
            register s32 k __asm__("$20");
            k = part->visible;
            if (k) {
                register func_800A6880_Matrix* m __asm__("$12");
                k = -1;
                if (model->parentId != k) {
                    register func_800A6880_Matrix* parent __asm__("$5") = model->matrices;
                    register u8* src __asm__("$20");
                    register s32 bone __asm__("$2");
                    register u8* dst __asm__("$21");
                    func_800A6880_move(m, parent);
                    func_800A6880_SetMatrix(m);
                    __asm__("" : "=r"(parts) : "0"(parts));
                    bone = parts[i].bone * 32;
                    src = (u8*)(bone + (u32)parent);
                    func_800A6880_ldclmv(src);
                    func_800A6880_rtir();
                    src += 2;
                    func_800A6880_stclmv(scr);
                    func_800A6880_ldclmv(src);
                    func_800A6880_rtir();
                    dst = (u8*)&scr->m[0][1];
                    src += 2;
                    func_800A6880_stclmv(dst);
                    func_800A6880_ldclmv(src);
                    func_800A6880_rtir();
                    dst = (u8*)&scr->m[0][2];
                    src += 0x10;
                    func_800A6880_stclmv(dst);
                    func_800A6880_ldlv0(src);
                    func_800A6880_rt();
                    dst = (u8*)scr->t;
                    m = scr;
                    func_800A6880_stlvnl(dst);
                    func_800A6880_SetMatrix(m);
                } else {
                    register s32 bone __asm__("$2") = part->bone * 32;
                    register u32 base __asm__("$3") = (u32)model->matrices;
                    m = (func_800A6880_Matrix*)(bone + base);
                    func_800A6880_SetMatrix(m);
                }
                func_800A6880_AddToRender(&model->parts[i]);
            }
        }
    }
}
