#include "common.h"

// NON-MATCHING: 2 of 168 words differ (frame size 0x40 here, 0x3C in the demo).
// Same behaviour in emulation.
// Previews field FieldModelPrepareRender - loads the GTE matrix of every model
// part (composed with the parent model's matrix when there is one) and queues
// the part's packets with FieldModelAddToRender. Newer version of the Sampler's
// FieldModelPrepareRender. The macros are PsyQ inline_c.h style, one GTE step each.
#define FMPrep_CLOB "$13", "$14", "$15", "memory"
#define FMPrep_SetMatrix(m) { \
        __asm__ volatile("lw $13,0(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("lw $14,4(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("ctc2 $13,$0" : : : FMPrep_CLOB); \
        __asm__ volatile("ctc2 $14,$1" : : : FMPrep_CLOB); \
        __asm__ volatile("lw $13,8(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("lw $14,12(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("lw $15,16(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("ctc2 $13,$2" : : : FMPrep_CLOB); \
        __asm__ volatile("ctc2 $14,$3" : : : FMPrep_CLOB); \
        __asm__ volatile("ctc2 $15,$4" : : : FMPrep_CLOB); \
        __asm__ volatile("lw $13,20(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("lw $14,24(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("ctc2 $13,$5" : : : FMPrep_CLOB); \
        __asm__ volatile("lw $15,28(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("ctc2 $14,$6" : : : FMPrep_CLOB); \
        __asm__ volatile("ctc2 $15,$7" : : : FMPrep_CLOB); }
#define FMPrep_ldclmv(p, o0, o1, o2) { \
        __asm__ volatile("lhu $13," #o0 "(%0)" : : "r"(p) : FMPrep_CLOB); \
        __asm__ volatile("lhu $14," #o1 "(%0)" : : "r"(p) : FMPrep_CLOB); \
        __asm__ volatile("lhu $15," #o2 "(%0)" : : "r"(p) : FMPrep_CLOB); \
        __asm__ volatile("mtc2 $13,$9" : : : FMPrep_CLOB); \
        __asm__ volatile("mtc2 $14,$10" : : : FMPrep_CLOB); \
        __asm__ volatile("mtc2 $15,$11" : : : FMPrep_CLOB); }
#define FMPrep_mfir(a, b, c) { \
        __asm__ volatile("mfc2 %0,$9" : "=r"(a)); \
        __asm__ volatile("mfc2 %0,$10" : "=r"(b)); \
        __asm__ volatile("mfc2 %0,$11" : "=r"(c)); }
#define FMPrep_ldlv0(p, o0, o1, o2) { \
        __asm__ volatile("lhu $14," #o1 "(%0)" : : "r"(p) : FMPrep_CLOB); \
        __asm__ volatile("lhu $13," #o0 "(%0)" : : "r"(p) : FMPrep_CLOB); \
        __asm__ volatile("sll $14,$14,16" : : : FMPrep_CLOB); \
        __asm__ volatile("or $13,$13,$14" : : : FMPrep_CLOB); \
        __asm__ volatile("mtc2 $13,$0" : : : FMPrep_CLOB); \
        __asm__ volatile("lwc2 $1," #o2 "(%0)" : : "r"(p) : FMPrep_CLOB); }
#define FMPrep_sttr(m) { \
        __asm__ volatile("swc2 $9,20(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("swc2 $10,24(%0)" : : "r"(m) : FMPrep_CLOB); \
        __asm__ volatile("swc2 $11,28(%0)" : : "r"(m) : FMPrep_CLOB); }
#define FMPrep_nop2() { __asm__ volatile("nop"); __asm__ volatile("nop"); }
#define FMPrep_rtir() { FMPrep_nop2(); __asm__ volatile(".word 0x4A49E012" : : : "memory"); }
#define FMPrep_rt() { FMPrep_nop2(); __asm__ volatile(".word 0x4A480012" : : : "memory"); }
// Empty statements: HIDE keeps gcc from folding x into the next expression,
// BARRIER from moving instructions across it.
#define FMPrep_BARRIER() __asm__ volatile("")
#define FMPrep_HIDE(x) __asm__("" : "=r"(x) : "0"(x))
typedef struct { s16 m[3][3]; s32 t[3]; } FMPrep_Matrix;
typedef struct { u32 info; u8 pad4[0x1C]; } FMPrep_Part;   // info: visible, bone, vertexCount, ..
typedef struct {
    u32 info;               // active, parentId (s8), boneCount, partCount
    u8 pad4[0x14];
    u16 partsOffset;
    u16 animationOffset;
    u8* modelData;
    FMPrep_Matrix* matrices;
} FMPrep_Model;
extern void FMPrep_AddToRender(FMPrep_Part* part) __asm__("FieldModelAddToRender");
void FMPrep_c(FMPrep_Model* model) __asm__("FieldModelPrepareRender");
void FMPrep_c(FMPrep_Model* model) {
    s32 unused[2];
    register u32 info __asm__("$21") = model->info;
    register u32 partInfo __asm__("$22");
    register FMPrep_Matrix* scr __asm__("$20");
    register FMPrep_Matrix* matrices __asm__("$17");
    register FMPrep_Part* part __asm__("$16");
    register FMPrep_Part* parts __asm__("$4");
    register u32 i __asm__("$19");

    if (info & 0xFF) {
        register u32 count __asm__("$2");
        register u32 offset __asm__("$2") = model->partsOffset;
        register u32 data __asm__("$3") = (u32)model->modelData;
        parts = (FMPrep_Part*)(offset + data);
        FMPrep_BARRIER();
        count = info >> 24;
        matrices = model->matrices;
        i = 0;
        if (count) {
            scr = (FMPrep_Matrix*)0x1F800000;
            part = parts;
            do {
                partInfo = part->info;
                if (partInfo & 0xFF) {
                    register s32 none __asm__("$2") = -1;
                    register s32 parentId __asm__("$3") = (s32)(info << 16) >> 24;
                    if (parentId != none) {
                        register u8* bone __asm__("$12");
                        register s32 a __asm__("$2");
                        register s32 b __asm__("$5");
                        register s32 c __asm__("$23");
                        register u32 o __asm__("$2");
                        FMPrep_SetMatrix(matrices);
                        o = partInfo << 16;
                        FMPrep_HIDE(o);
                        o >>= 19;  // bone * 32
                        bone = (u8*)matrices + o;
                        FMPrep_ldclmv(bone, 0, 6, 12);
                        FMPrep_rtir();
                        FMPrep_mfir(a, b, c);
                        FMPrep_ldclmv(bone, 2, 8, 14);
                        FMPrep_rtir();
                        scr->m[0][0] = a;
                        scr->m[1][0] = b;
                        scr->m[2][0] = c;
                        FMPrep_mfir(a, b, c);
                        FMPrep_ldclmv(bone, 4, 10, 16);
                        FMPrep_rtir();
                        scr->m[0][1] = a;
                        scr->m[1][1] = b;
                        scr->m[2][1] = c;
                        FMPrep_mfir(a, b, c);
                        FMPrep_ldlv0(bone, 20, 24, 28);
                        FMPrep_rt();
                        scr->m[0][2] = a;
                        scr->m[1][2] = b;
                        scr->m[2][2] = c;
                        FMPrep_sttr(scr);
                        FMPrep_SetMatrix(scr);
                    } else {
                        register u32 o __asm__("$2");
                        FMPrep_Matrix* m;
                        FMPrep_BARRIER();
                        o = partInfo & 0xFF00;
                        FMPrep_HIDE(o);
                        o <<= 16;
                        FMPrep_HIDE(o);
                        o >>= 19;
                        m = (FMPrep_Matrix*)((u8*)matrices + o);
                        FMPrep_SetMatrix(m);
                    }
                    FMPrep_AddToRender(part);
                }
                count = info >> 24;
                i++;
                part++;
            } while (i < count);
        }
        __asm__("" : : "r"(model));
    }
}
