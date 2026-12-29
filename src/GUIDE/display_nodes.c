//! PSYQ=4.0
#include "display.h"
#include "guide.h"

// The nodes from the evaluated one up to its root.
extern DisplayNode* g_NodePath[];

enum { NODE_PATH_NONE = 100 };

s32 GuideViewExtent(GuideView* view);
s32 GuideBitLength(s32 value);

// Drops low bits so that the squares taken in GuideSetView fit in 32 bits.
void GuideScaleView(GuideView* view, GuideView* scaled) {
    s32 shift = GuideBitLength(GuideViewExtent(view));

    if (shift > 15) {
        shift -= 15;
        scaled->eyeX = view->eyeX >> shift;
        scaled->eyeY = view->eyeY >> shift;
        scaled->eyeZ = view->eyeZ >> shift;
        scaled->targetX = view->targetX >> shift;
        scaled->targetY = view->targetY >> shift;
        scaled->targetZ = view->targetZ >> shift;
    } else {
        scaled->eyeX = view->eyeX;
        scaled->eyeY = view->eyeY;
        scaled->eyeZ = view->eyeZ;
        scaled->targetX = view->targetX;
        scaled->targetY = view->targetY;
        scaled->targetZ = view->targetZ;
    }
}

// The largest absolute coordinate of the eye and the target.
s32 GuideViewExtent(GuideView* view) {
    s32 extent = abs(view->eyeX);
    s32 value = abs(view->eyeY);

    if (extent < value) {
        extent = value;
    }
    value = abs(view->eyeZ);
    if (extent < value) {
        extent = value;
    }
    value = abs(view->targetX);
    if (extent < value) {
        extent = value;
    }
    value = abs(view->targetY);
    if (extent < value) {
        extent = value;
    }
    value = abs(view->targetZ);
    if (extent < value) {
        extent = value;
    }
    return extent;
}

s32 GuideBitLength(s32 value) {
    s32 bits;

    for (bits = 0; value > 0; bits++) {
        value >>= 1;
    }
    return bits;
}

// The angle has 4096 units per degree.
void GuideRotateRoll(MATRIX* matrix, s32 angle) {
    MATRIX turn;
    s16 cosine = rcos(angle / 360);
    s16 sine = rsin(angle / 360);

    if (angle) {
        turn.m[0][0] = cosine;
        turn.m[0][1] = -sine;
        turn.m[0][2] = 0;
        turn.m[1][0] = sine;
        turn.m[1][1] = cosine;
        turn.m[1][2] = 0;
        turn.m[2][0] = 0;
        turn.m[2][1] = 0;
        turn.m[2][2] = 4096;
        turn.t[0] = 0;
        turn.t[1] = 0;
        turn.t[2] = 0;
        MulMatrix(matrix, &turn);
    }
}

void GuideAxisMatrix(MATRIX* matrix, s16 sine, s16 cosine, u8 axis) {
    *matrix = g_IdentityMatrix;
    switch (axis) {
    case 'x':
    case 'X':
        matrix->m[1][1] = cosine;
        matrix->m[2][2] = cosine;
        matrix->m[1][2] = -sine;
        matrix->m[2][1] = sine;
        break;
    case 'y':
    case 'Y':
        matrix->m[0][0] = cosine;
        matrix->m[2][2] = cosine;
        matrix->m[0][2] = sine;
        matrix->m[2][0] = -sine;
        break;
    case 'z':
    case 'Z':
        matrix->m[0][0] = cosine;
        matrix->m[1][1] = cosine;
        matrix->m[0][1] = -sine;
        matrix->m[1][0] = sine;
        break;
    }
}

// Combines the matrices from the root to the node. Results are kept in the nodes, and only the part
// below the last node that asks for a new evaluation is calculated again.
void GuideNodeToWorld(DisplayNode* first, MATRIX* matrix) {
    DisplayNode* node = first;
    s32 depth = 0;
    s32 changed = NODE_PATH_NONE;

    for (;;) {
        g_NodePath[depth] = node;
        if (node->parent == NULL) {
            if (node->updated == g_FrameNumber || node->updated == 0) {
                node->world = node->local;
                *matrix = node->world;
                node->updated = g_FrameNumber;
            } else if (changed == NODE_PATH_NONE) {
                *matrix = g_NodePath[0]->world;
                depth = 0;
            } else {
                depth = changed + 1;
                *matrix = g_NodePath[depth]->world;
            }
            break;
        }
        if (node->updated == g_FrameNumber) {
            *matrix = node->world;
            break;
        }
        if (node->updated == 0) {
            changed = depth;
        }
        node = node->parent;
        depth++;
    }
    for (; depth > 0; depth--) {
        GsMulCoord3(matrix, &g_NodePath[depth - 1]->local);
        g_NodePath[depth - 1]->world = *matrix;
        g_NodePath[depth - 1]->updated = g_FrameNumber;
    }
}

// The same up to the screen.
void GsGetLs(DisplayNode* first, MATRIX* matrix) {
    DisplayNode* node = first;
    s32 depth = 0;
    s32 changed = NODE_PATH_NONE;

    for (;;) {
        g_NodePath[depth] = node;
        if (node->parent == NULL) {
            if (node->updated == g_FrameNumber || node->updated == 0) {
                node->world = node->local;
                *matrix = node->world;
                node->updated = g_FrameNumber;
            } else if (changed == NODE_PATH_NONE) {
                *matrix = g_NodePath[0]->world;
                depth = 0;
            } else {
                depth = changed + 1;
                *matrix = g_NodePath[depth]->world;
            }
            break;
        }
        if (node->updated == g_FrameNumber) {
            *matrix = node->world;
            break;
        }
        if (node->updated == 0) {
            changed = depth;
        }
        node = node->parent;
        depth++;
    }
    for (; depth > 0; depth--) {
        GsMulCoord3(matrix, &g_NodePath[depth - 1]->local);
        g_NodePath[depth - 1]->world = *matrix;
        g_NodePath[depth - 1]->updated = g_FrameNumber;
    }
    GsMulCoord2(&g_ViewMatrix, matrix);
}
