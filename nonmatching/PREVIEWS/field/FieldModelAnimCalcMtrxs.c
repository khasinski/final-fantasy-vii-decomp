//! PSYQ=3.3 COMM=true

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"

// Builds the bone matrices of one animation frame in the scratchpad and copies those of the bones that carry a
// part into the model. The GTE multiplies the rotations (gpf/gpl), and the C between its commands fills the slots
// where the CPU would wait for it, so the statements are in the order of the instructions and most variables hold
// several values one after another. In front of the matrices the scratchpad holds the options (+0, 1: move the bones,
// 2: turn the model), the values of the translation tracks (+0xC) and the constant translations (+0x10).
#define MTC2(v, n) __asm__ volatile("mtc2 %z0,$" #n : : "rJ"(v))
#define MFC2(v, n) __asm__ volatile("mfc2 %0,$" #n : "=r"(v))
#define CTC2(v, n) __asm__ volatile("ctc2 %0,$" #n : : "r"(v))
#define LWC2(n, o, p) __asm__ volatile("lwc2 $" #n "," #o "(%0)" : : "r"(p))
#define SWC2(n, o, p) __asm__ volatile("swc2 $" #n "," #o "(%0)" : : "r"(p) : "memory")
#define NOP() __asm__ volatile("nop")
#define GPF12() __asm__ volatile(".word 0x4B98003D")
#define GPF0() __asm__ volatile(".word 0x4B90003D")
#define GPL0() __asm__ volatile(".word 0x4BA0003E")
#define RTIR() __asm__ volatile(".word 0x4A49E012")
#define RT() __asm__ volatile(".word 0x4A480012")
#define LOAD_IR(a, b, c)                                                                                               \
    {                                                                                                                  \
        MTC2(a, 9);                                                                                                    \
        MTC2(b, 10);                                                                                                   \
        MTC2(c, 11);                                                                                                   \
    }
#define READ_IR(a, b, c)                                                                                               \
    {                                                                                                                  \
        MFC2(a, 9);                                                                                                    \
        MFC2(b, 10);                                                                                                   \
        MFC2(c, 11);                                                                                                   \
    }
#define SET_ROTATION(m)                                                                                                \
    {                                                                                                                  \
        t5 = ((s32*)(m))[0];                                                                                           \
        t6 = ((s32*)(m))[1];                                                                                           \
        CTC2(t5, 0);                                                                                                   \
        CTC2(t6, 1);                                                                                                   \
        t5 = ((s32*)(m))[2];                                                                                           \
        t6 = ((s32*)(m))[3];                                                                                           \
        t7 = ((s32*)(m))[4];                                                                                           \
        CTC2(t5, 2);                                                                                                   \
        CTC2(t6, 3);                                                                                                   \
        CTC2(t7, 4);                                                                                                   \
    }
#define SET_TRANSLATION(m)                                                                                             \
    {                                                                                                                  \
        t5 = (m)->t[0];                                                                                                \
        t6 = (m)->t[1];                                                                                                \
        CTC2(t5, 5);                                                                                                   \
        t7 = (m)->t[2];                                                                                                \
        CTC2(t6, 6);                                                                                                   \
        CTC2(t7, 7);                                                                                                   \
    }
// Empty statements: HIDE keeps gcc from folding x into the next expression,
// BARRIER from moving instructions across it, USE keeps x alive.
#define HIDE(x) __asm__("" : "=r"(x) : "0"(x))
#define BARRIER() __asm__ volatile("")
#define USE(x) __asm__ volatile("" : : "r"(x))

void FieldModelAnimCalcMtrxs(FieldModel* modelArg, MATRIX* camera, s32 animationIdArg, s32 frameArg) {
    s32 unused[18];
    register FieldModel* model __asm__("$23") = modelArg;
    register s32 animationId __asm__("$11") = animationIdArg;
    register s32 frame __asm__("$8") = frameArg;
    register s32 v0 __asm__("$2");
    register s32 v1 __asm__("$3");
    register s32 a0 __asm__("$4");
    register s32 a1 __asm__("$5");
    register s32 a2 __asm__("$6");
    register s32 a3 __asm__("$7");
    register s32 t1 __asm__("$9");
    register s32 t2 __asm__("$10");
    register s32 t4 __asm__("$12");
    register s32 t5 __asm__("$13");
    register s32 t6 __asm__("$14");
    register s32 t7 __asm__("$15");
    register s32 s0 __asm__("$16");
    register s32 s1 __asm__("$17");
    register s32 s2 __asm__("$18");
    register s32 i __asm__("$19");
    register s32 frameCount __asm__("$22");
    register u32* track __asm__("$21");
    register u8* rots __asm__("$24");
    register s32* trig __asm__("$25");
    u8* scratch;

    HIDE(model);
    HIDE(frame);
    if (model->visible) {
        {
            register MATRIX* m __asm__("$12");
            __asm__ volatile("move %0,%1" : "=r"(m) : "r"(camera));
            SET_ROTATION(m);
            __asm__ volatile("move %0,%1" : "=r"(m) : "r"(camera));
            SET_TRANSLATION(m);
        }
        scratch = (u8*)getScratchAddr(0);
        v0 = *(s32*)scratch;
        trig = (s32*)g_FieldSinCosTable;
        v0 &= 2;
        HIDE(scratch);
        scratch = (u8*)((u32)scratch | 0x20);
        if (v0) {
            // The camera and the rotation of the model.
            register u8* p __asm__("$20");
            t6 = *(u16*)&model->translationY;
            t5 = *(u16*)&model->translationX;
            t6 <<= 16;
            t5 |= t6;
            MTC2(t5, 0);
            LWC2(1, 16, model);
            NOP();
            NOP();
            RT();
            t4 = *(s32*)&model->animationCount; // and the rotation
            HIDE(t4);
            v0 = (u32)(t4 << 16) >> 24;
            SWC2(9, 20, scratch);
            SWC2(10, 24, scratch);
            SWC2(11, 28, scratch);
            v0 <<= 2;
            v1 = t4 << 8;
            HIDE(v1);
            v1 = (u32)v1 >> 24;
            v0 += (s32)trig;
            HIDE(v1);
            v1 <<= 2;
            v1 += (s32)trig;
            HIDE(v0);
            t1 = *(s32*)v0;
            v0 = (u32)t4 >> 24;
            HIDE(v1);
            a2 = *(s32*)v1;
            BARRIER();
            v0 <<= 2;
            v0 += (s32)trig;
            a1 = *(s32*)v0;
            BARRIER();
            v0 = (u32)t1 >> 16;
            HIDE(v0);
            s0 = v0;
            BARRIER();
            t2 = t1;
            HIDE(t2);
            a3 = (u32)a2 >> 16;
            BARRIER();
            v1 = a2;
            v0 = t1 >> 16;
            v0 = -v0;
            s2 = (u32)a1 >> 16;
            BARRIER();
            s1 = a1;
            HIDE(s1);
            MTC2(v0, 8);
            v1 &= 0xFFFF;
            MTC2(v1, 9);
            HIDE(a3);
            a3 &= 0xFFFF;
            MTC2(a3, 10);
            p = (u8*)0x1F80;
            HIDE(p);
            p = (u8*)((u32)p << 16);
            GPF12();
            MFC2(t5, 25);
            NOP();
            t5 &= 0xFFFF;
            MTC2(t5, 9);
            t6 = t2 & 0xFFFF;
            MTC2(t6, 10);
            MFC2(t7, 26);
            NOP();
            t7 &= 0xFFFF;
            MTC2(t7, 11);
            p = (u8*)((u32)p | 0x22);
            NOP();
            RTIR();
            READ_IR(t5, t6, t7);
            MTC2(t2, 8);
            MTC2(v1, 9);
            MTC2(a3, 10);
            *(s16*)p = t5;
            *(s16*)(p + 6) = t6;
            GPF12();
            *(s16*)(p + 12) = t7;
            MFC2(t1, 25);
            NOP();
            t1 &= 0xFFFF;
            MFC2(t2, 26);
            NOP();
            t2 &= 0xFFFF;
            MTC2(s1, 8);
            LOAD_IR(t1, s0, t2);
            a0 = -a2;
            t7 = a0 & 0xFFFF;
            HIDE(a0);
            GPF0();
            MTC2(s2, 8);
            LOAD_IR(a3, 0, t7);
            NOP();
            NOP();
            GPL0();
            MFC2(t5, 25);
            MFC2(t6, 26);
            MFC2(t7, 27);
            t5 >>= 12;
            t5 &= 0xFFFF;
            MTC2(t5, 9);
            t6 >>= 12;
            t6 &= 0xFFFF;
            MTC2(t6, 10);
            t7 >>= 12;
            t7 &= 0xFFFF;
            MTC2(t7, 11);
            NOP();
            NOP();
            RTIR();
            READ_IR(t5, t6, t7);
            MTC2(s2, 8);
            LOAD_IR(t1, s0, t2);
            *(s16*)scratch = t5;
            *(s16*)(scratch + 6) = t6;
            GPF0();
            *(s16*)(scratch + 12) = t7;
            BARRIER();
            v0 = (s16)a1;
            v0 = -v0;
            MTC2(v0, 8);
            MTC2(a3, 9);
            MTC2(0, 10);
            t7 = a0 & 0xFFFF;
            MTC2(t7, 11);
            NOP();
            NOP();
            GPL0();
            MFC2(t5, 25);
            MFC2(t6, 26);
            MFC2(t7, 27);
            t5 >>= 12;
            t5 &= 0xFFFF;
            MTC2(t5, 9);
            t6 >>= 12;
            t6 &= 0xFFFF;
            MTC2(t6, 10);
            t7 >>= 12;
            t7 &= 0xFFFF;
            MTC2(t7, 11);
            NOP();
            NOP();
            RTIR();
            READ_IR(t5, t6, t7);
            *(s16*)(scratch + 4) = t5;
            *(s16*)(scratch + 10) = t6;
            *(s16*)(scratch + 16) = t7;
            BARRIER();
        } else {
            s32* src = (s32*)camera;
            s32* dst = (s32*)scratch;
            v0 = src[0];
            a0 = src[1];
            dst[0] = v0;
            dst[1] = a0;
            v0 = src[2];
            a0 = src[3];
            dst[2] = v0;
            dst[3] = a0;
            v0 = src[4];
            a0 = src[5];
            dst[4] = v0;
            dst[5] = a0;
            v0 = src[6];
            a0 = src[7];
            dst[6] = v0;
            dst[7] = a0;
        }
        {
            register FieldModelAnimation* anim __asm__("$4");
            register s32 count __asm__("$20");
            register MATRIX* m __asm__("$8");
            register MATRIX* out __asm__("$11");

            a0 = model->animationOffset;
            v0 = (s32)model->modelData;
            i = 0;
            a0 += v0;
            v0 = animationId << 4;
            a0 += v0;
            anim = (FieldModelAnimation*)a0;
            a1 = (s32)anim->data;
            v0 = anim->translationOffset;
            v1 = frame << 1;
            v0 += a1;
            v0 += v1;
            *(s32*)(scratch - 0x14) = v0;
            v1 = *(s32*)&anim->staticTranslationsOffset; // and rotationOffset
            BARRIER();
            v0 = (u32)v1 >> 16;
            v1 &= 0xFFFF;
            v1 += a1;
            v0 += a1;
            rots = (u8*)(v0 + frame);
            BARRIER();
            *(s32*)(scratch - 0x10) = v1;
            count = model->boneCount;
            frameCount = anim->frameCount;
            a2 = a1 + 4;
            if (count) {
                track = (u32*)a2;
                do {
                    // The bone: its length, parent and whether it has a part.
                    v0 = i << 2;
                    v1 = (s32)model->modelData;
                    t1 = i << 5;
                    a2 = v0 + v1;
                    HIDE(a2);
                    v1 = t1 + 0x20;
                    t4 = *(s32*)a2;
                    m = (MATRIX*)(scratch + v1);
                    v0 = t4 << 8 >> 24;
                    v1 = t4 >> 24;
                    v0 <<= 5;
                    v0 += 0x20;
                    t2 = (s32)(scratch + v0);
                    if (v1) {
                        v0 = (s32)model->partMatrices;
                        out = (MATRIX*)(t1 + v0);
                    } else {
                        HIDE(v1);
                        out = 0;
                    }
                    v0 = t4 << 16 >> 16;
                    m->t[2] = v0;
                    SET_ROTATION((MATRIX*)t2);
                    SET_TRANSLATION((MATRIX*)t2);
                    // The track of the bone: a flag for every rotation that changes with the frame, then the values.
                    a0 = track[0];
                    BARRIER();
                    HIDE(a0);
                    a2 = (u32)(a0 << 16) >> 24;
                    v1 = (u32)(a0 << 8) >> 24;
                    t2 = (u32)a0 >> 24;
                    HIDE(v1);
                    v0 = v1 & 0xFF;
                    MTC2(frameCount, 8);
                    LOAD_IR(a2, v0, t2);
                    NOP();
                    NOP();
                    GPF0();
                    if (a0 & 1) {
                        MFC2(v0, 25);
                        NOP();
                        v0 = (s32)(rots + v0);
                        a2 = *(u8*)v0;
                    }
                    if (a0 & 2) {
                        MFC2(v0, 26);
                        NOP();
                        v0 = (s32)(rots + v0);
                        v1 = *(u8*)v0;
                    }
                    if (a0 & 4) {
                        MFC2(v0, 27);
                        NOP();
                        v0 = (s32)(rots + v0);
                        t2 = *(u8*)v0;
                    }
                    v0 = a2 << 2;
                    v0 += (s32)trig;
                    HIDE(v0);
                    t1 = *(s32*)v0;
                    v0 = v1 << 2;
                    v0 += (s32)trig;
                    HIDE(v0);
                    a2 = *(s32*)v0;
                    v0 = t2 << 2;
                    v0 += (s32)trig;
                    HIDE(v0);
                    a1 = *(s32*)v0;
                    s0 = (u32)t1 >> 16;
                    t2 = t1;
                    HIDE(t2);
                    a3 = (u32)a2 >> 16;
                    v1 = a2;
                    s2 = (u32)a1 >> 16;
                    // third column: (cx * sy, -sx, cx * cy)
                    MTC2(s0, 8);
                    t5 = v1 & 0xFFFF;
                    HIDE(v1);
                    MTC2(t5, 9);
                    MTC2(a3, 10);
                    s1 = a1;
                    v0 = -t1;
                    GPF12();
                    MFC2(t5, 25);
                    NOP();
                    t5 &= 0xFFFF;
                    MTC2(t5, 9);
                    t6 = v0 & 0xFFFF;
                    MTC2(t6, 10);
                    MFC2(t7, 26);
                    NOP();
                    t7 &= 0xFFFF;
                    MTC2(t7, 11);
                    NOP();
                    NOP();
                    RTIR();
                    m->t[0] = 0;
                    m->t[1] = 0;
                    READ_IR(t5, t6, t7);
                    MTC2(t2, 8);
                    t4 = v1 & 0xFFFF;
                    HIDE(v1);
                    MTC2(t4, 9);
                    MTC2(a3, 10);
                    m->m[0][2] = t5;
                    m->m[1][2] = t6;
                    GPF12(); // sx * sy, sx * cy
                    m->m[2][2] = t7;
                    if (out) {
                        out->m[0][2] = t5;
                    }
                    MFC2(t1, 25);
                    NOP();
                    t1 &= 0xFFFF;
                    MFC2(t2, 26);
                    NOP();
                    t2 &= 0xFFFF;
                    // first column
                    MTC2(s1, 8);
                    LOAD_IR(t1, s0, t2);
                    NOP();
                    NOP();
                    GPF0();
                    if (out) {
                        NOP();
                        out->m[1][2] = t6;
                    }
                    MTC2(s2, 8);
                    MTC2(a3, 9);
                    MTC2(0, 10);
                    v0 = -a2;
                    v0 &= 0xFFFF;
                    MTC2(v0, 11);
                    NOP();
                    NOP();
                    GPL0();
                    if (out) {
                        NOP();
                        out->m[2][2] = t7;
                    }
                    MFC2(t5, 25);
                    NOP();
                    t5 >>= 12;
                    t5 &= 0xFFFF;
                    MTC2(t5, 9);
                    MFC2(t6, 26);
                    NOP();
                    t6 >>= 12;
                    t6 &= 0xFFFF;
                    MTC2(t6, 10);
                    MFC2(t7, 27);
                    NOP();
                    t7 >>= 12;
                    t7 &= 0xFFFF;
                    MTC2(t7, 11);
                    NOP();
                    NOP();
                    RTIR();
                    READ_IR(t5, t6, t7);
                    // second column
                    MTC2(s2, 8);
                    LOAD_IR(t1, s0, t2);
                    m->m[0][0] = t5;
                    m->m[1][0] = t6;
                    GPF0();
                    m->m[2][0] = t7;
                    BARRIER();
                    if (out) {
                        NOP();
                        out->m[0][0] = t5;
                    }
                    MTC2(s1, 8);
                    a3 = a3 << 16 >> 16;
                    __asm__("neg %0,%1" : "=r"(v0) : "r"(a3));
                    v0 &= 0xFFFF;
                    MTC2(v0, 9);
                    MTC2(0, 10);
                    t4 = v1 & 0xFFFF;
                    HIDE(v1);
                    MTC2(t4, 11);
                    NOP();
                    NOP();
                    GPL0();
                    v1 = (s32)&m->m[0][1];
                    if (out) {
                        out->m[1][0] = t6;
                    }
                    USE(v1);
                    MFC2(t5, 25);
                    NOP();
                    t5 >>= 12;
                    t5 &= 0xFFFF;
                    MTC2(t5, 9);
                    MFC2(t6, 26);
                    NOP();
                    t6 >>= 12;
                    t6 &= 0xFFFF;
                    MTC2(t6, 10);
                    MFC2(t4, 27);
                    NOP();
                    t4 >>= 12;
                    t4 &= 0xFFFF;
                    MTC2(t4, 11);
                    NOP();
                    NOP();
                    RTIR();
                    if (out) {
                        NOP();
                        out->m[2][0] = t7;
                    }
                    READ_IR(t5, t6, t7);
                    if (*(s32*)(scratch - 0x20) & 1) { // translate the bones too
                        v0 = a0 & 0x40;
                        MTC2(frameCount, 8);
                        a2 = track[1];
                        t4 = 0xFF0000;
                        v1 = a2 & t4;
                        if (v0) {
                            v0 = (u32)v1 >> 16;
                            MTC2(v0, 9);
                            v1 = m->t[2];
                            NOP();
                            GPF0();
                            t4 = *(s32*)(scratch - 0x14);
                            MFC2(v0, 25);
                            v0 <<= 1;
                            v0 += t4;
                            v0 = *(s16*)v0;
                            v0 += v1;
                            m->t[2] = v0;
                        } else if (v1 != t4) {
                            v0 = (u32)v1 >> 15;
                            t4 = *(s32*)(scratch - 0x10);
                            v1 = m->t[2];
                            v0 += t4;
                            v0 = *(s16*)v0;
                            v0 += v1;
                            m->t[2] = v0;
                        }
                        v0 = a0 & 0x10;
                        v1 = a2 & 0xFF;
                        if (v0) {
                            MTC2(v1, 9);
                            t4 = *(s32*)(scratch - 0x14);
                            NOP();
                            GPF0();
                            MFC2(v0, 25);
                            v0 <<= 1;
                            v0 += t4;
                            v0 = *(s16*)v0;
                            m->t[0] = v0;
                        } else {
                            v0 = 0xFF;
                            if (v1 != v0) {
                                v0 = v1 << 1;
                                t4 = *(s32*)(scratch - 0x10);
                                v0 += t4;
                                v0 = *(s16*)v0;
                                m->t[0] = v0;
                            }
                        }
                        v0 = a0 & 0x20;
                        v1 = a2 & 0xFF00;
                        if (v0) {
                            v0 = (u32)v1 >> 8;
                            MTC2(v0, 9);
                            t4 = *(s32*)(scratch - 0x14);
                            NOP();
                            GPF0();
                            MFC2(v0, 25);
                            v0 <<= 1;
                            v0 += t4;
                            v0 = *(s16*)v0;
                            m->t[1] = v0;
                        } else {
                            v0 = 0xFF00;
                            if (v1 != v0) {
                                v0 = (u32)v1 >> 7;
                                t4 = *(s32*)(scratch - 0x10);
                                v0 += t4;
                                v0 = *(s16*)v0;
                                m->t[1] = v0;
                            }
                        }
                    }
                    t4 = *(u16*)&m->t[1];
                    v1 = *(u16*)&m->t[0];
                    t4 <<= 16;
                    v1 |= t4;
                    MTC2(v1, 0);
                    LWC2(1, 28, m);
                    m->m[0][1] = t5;
                    m->m[1][1] = t6;
                    RT();
                    m->m[2][1] = t7;
                    BARRIER();
                    if (out) {
                        NOP();
                        out->m[0][1] = t5;
                        out->m[1][1] = t6;
                        out->m[2][1] = t7;
                    }
                    SWC2(9, 20, m);
                    SWC2(10, 24, m);
                    SWC2(11, 28, m);
                    i++;
                    if (out) {
                        SWC2(9, 20, out);
                        SWC2(10, 24, out);
                        SWC2(11, 28, out);
                    }
                    track += 2;
                } while (i < count);
            }
        }
    }
}
