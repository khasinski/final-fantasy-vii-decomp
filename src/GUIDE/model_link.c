//! PSYQ=4.0
#include "object.h"

#define PRIMITIVE_GRADIENT 4 // a flag: every corner has its own color

// Attaches an object of a TMD to a model and counts how many primitives of the same kind follow each other.
void GsLinkObject4(u32* objects, DisplayModel* model, s32 index) {
    TmdModel* object = (TmdModel*)objects + index;
    u32* primitive;
    u16* group;
    u32 count, i;
    s32 length = 0;
    u8 mode = 0, flags = 0;
    u8 lastMode, lastFlags;

    model->tmd = (u32*)object;
    primitive = (u32*)object->primitives;
    count = object->primitiveCount;
    group = (u16*)primitive;
    for (i = 0; i < count; i++, length++) {
        lastMode = mode;
        lastFlags = flags;
        mode = *primitive >> 24;
        flags = *primitive >> 16;
        if (lastMode != 0 && (mode != lastMode || flags != lastFlags)) {
            *group = length;
            length = 0;
            group = (u16*)primitive;
        }
        switch (mode & 0xFD) {
        case 0x20:
            if (flags & PRIMITIVE_GRADIENT) {
                primitive += 24 / 4;
            } else {
                primitive += 16 / 4;
            }
            break;
        case 0x24:
            primitive += 24 / 4;
            break;
        case 0x30:
            if (flags & PRIMITIVE_GRADIENT) {
                primitive += 28 / 4;
            } else {
                primitive += 20 / 4;
            }
            break;
        case 0x34:
            primitive += 28 / 4;
            break;
        case 0x28:
            if (flags & PRIMITIVE_GRADIENT) {
                primitive += 32 / 4;
            } else {
                primitive += 20 / 4;
            }
            break;
        case 0x2C:
            primitive += 32 / 4;
            break;
        case 0x21:
            primitive += 16 / 4;
            break;
        case 0x29:
            primitive += 16 / 4;
            break;
        case 0x3D:
            primitive += 44 / 4;
            break;
        case 0x38:
            if (flags & PRIMITIVE_GRADIENT) {
                primitive += 36 / 4;
            } else {
                primitive += 24 / 4;
            }
            break;
        case 0x3C:
            primitive += 36 / 4;
            break;
        case 0x31:
            primitive += 24 / 4;
            break;
        case 0x25:
            primitive += 28 / 4;
            break;
        case 0x35:
            primitive += 36 / 4;
            break;
        case 0x39:
            primitive += 28 / 4;
            break;
        case 0x2D:
            primitive += 32 / 4;
            break;
        default:
            printf("GPU CODE %02xH not assigned.\n", mode);
            break;
        }
    }
    *group = length;
}
