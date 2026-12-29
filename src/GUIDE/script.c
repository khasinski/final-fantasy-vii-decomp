//! PSYQ=3.5 G=8 COMM=true O=1
#include "window.h"

enum { BLOCK_OPEN = 1, BLOCK_CLOSE = 2 };

s32 GuideFindBlockStart(GuideWindow* window, s32 line, GuideOpcode* opcodes, s32 count) {
    GuideLine* script = window->script;
    s32 depth = 0;
    s32 i;

    for (;;) {
        if (depth == 0) {
            for (i = 0; i < count; i++) {
                if (script[line].opcode == opcodes[i]) {
                    goto found;
                }
            }
        }
        if (line == 0) {
            line = -2;
            break;
        }
        if (script[line].nesting == BLOCK_OPEN) {
            if (--depth < 0) {
                line = -1;
                break;
            }
        } else if (script[line].nesting == BLOCK_CLOSE) {
            depth++;
        }
        line--;
    }
found:
    return line;
}

s32 GuideFindBlockEnd(GuideWindow* window, s32 line) {
    GuideLine* script = window->script;
    s32 depth = 0;

    for (;;) {
        if (depth == 0 && script[line].nesting == BLOCK_CLOSE) {
            goto end;
        }
        if (line == window->lineCount - 1) {
            line = -2;
            break;
        }
        if (script[line].nesting == BLOCK_OPEN) {
            depth++;
        } else if (script[line].nesting == BLOCK_CLOSE) {
            if (--depth < 0) {
                line = -1;
                break;
            }
        }
        line++;
    }
end:
    return line;
}

s32 GuideClearWindow(GuideWindow* window, void* args, s32 frame) {
    s32 i;

    if (window->listCommand) {
        for (i = 0; i < window->list->count; i++) {
            window->list->items[i].row = -1;
        }
    }
    window->list->ops->clear(&window->list->cursor);
    return 0;
}

typedef struct {
    void* (*data)(GuideWindow*);
    GuideArgument length;
} GuideWindowData;

s32 GuideSelectWindowData(GuideWindow* window, GuideWindowData* args) {
    if (args->data) {
        window->data = args->data(window);
        window->length = args->length(window);
    } else {
        window->data = window->buffer;
        window->length = 0;
    }
    return 0;
}

s32 GuideMoveCursor(GuideWindow* window, GuideArgument* args) {
    s32 x = args[0](window);
    s32 y = args[1](window);

    window->list->ops->move(&window->list->cursor, x, y);
    return 0;
}

s32 GuideWaitForInput(GuideWindow* window, GuideArgument* args, s32 frame) {
    s32 timeout = args[0](window);
    s32 pressed = args[1](window);
    s32 held = args[2](window);

    if (held & window->held) {
        return 0;
    }
    if ((timeout != 0 && frame >= timeout) || (pressed & window->pressed)) {
        window->pressed = 0;
        return 0;
    }
    return 1;
}

void GuideResetWindow(GuideWindow* window) { GuideClearWindow(window, NULL, 0); }

s32 GuideWindowResult(GuideWindow* window) { return window->result; }

void GuideRefreshWindow(GuideWindow* window) {
    s32 i;

    if (window->list) {
        window->list->ops->refresh(&window->list->cursor);
        for (i = window->stackDepth - 1; i >= 0; i--) {
            GuideList* list = window->stack[i].list;
            list->ops->refresh(&list->cursor);
        }
    }
}

typedef struct {
    GuideLine* script;
    s32 interval;
    u32 skipMask, fastMask;
    s32 spacing;
} GuideScript;

void GuideLoadScript(GuideWindow* window, GuideScript* config) {
    GuideList* list = window->list;
    s32 count;

    window->script = config->script;
    count = 0;
    while ((u8)config->script[count].nesting != 0xFF) {
        count++;
    }
    window->lineCount = count;
    // Reuse the line counter for the last layout argument.
    count = !(list->flags & 0x40);
    if (config->spacing >= 0) {
        list->ops->layout(&list->cursor, config->spacing, 0, count);
    } else {
        list->ops->layout(&list->cursor, 1, -config->spacing, count);
    }
    window->interval = config->interval;
    window->skipMask = config->skipMask;
    window->fastMask = config->fastMask;
}

extern u16 g_Input1, g_Pad1;

enum {
    SCRIPT_CLOSE = -3,
    SCRIPT_HALT,
    SCRIPT_JUMP,
    SCRIPT_NEXT,
    SCRIPT_WAIT
};

void GuideRunScript(GuideWindow* window) {
    GuideLine* line;
    s32 result;

    window->pressed = g_Input1;
    window->held = g_Pad1;
    if (!window->script || window->halted) {
        return;
    }
    line = &window->script[window->line];
    if (window->line < window->lineCount && line->opcode) {
        do {
            result = line->opcode(window, line->args, window->frame);
            switch (result) {
            case SCRIPT_NEXT:
                window->frame = 0;
                window->line++;
                break;
            case SCRIPT_WAIT:
                window->frame++;
                break;
            case SCRIPT_JUMP:
                window->frame = 0;
                break;
            case SCRIPT_HALT:
                window->halted = 1;
                break;
            case SCRIPT_CLOSE:
                window->script = NULL;
                window->list = NULL;
                break;
            }
            if (window->script) {
                line = &window->script[window->line];
            }
        } while (result != SCRIPT_WAIT && result != SCRIPT_HALT && line->opcode);
    } else {
        window->script = NULL;
        window->list = NULL;
    }
}

void GuideScriptNoOp(void) {}
