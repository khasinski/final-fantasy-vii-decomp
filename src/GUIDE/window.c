//! PSYQ=3.5 G=8 COMM=true O=1
#include "window.h"

extern GuideOpcode g_LoopOpcodes[];

void GuideSetWindowCallback(GuideWindow* window) { window->listCommand = GuideListCommand; }

void GuideClearScript(GuideWindow* window) {
    window->script = NULL;
    window->lineCount = 0;
}

void GuideWindowNoOp(void) {}

void GuideInitWindow(GuideWindow* window) {
    window->list = NULL;
    window->halted = 0;
    window->interval = 1;
    window->skipMask = 0;
    window->fastMask = 0;
    window->buffer = window->storage;
    window->stack = window->saved;
    window->workspace = window->scratch;
    window->tail = window->extra;
    window->listCommand = NULL;
}

s32 GuideCheckLoop(GuideWindow* window, GuideArgument* args) {
    if (args[0](window)) {
        return 0;
    } else {
        window->line = GuideFindBlockEnd(window, window->line + 1) + 1;
        return -1;
    }
}

s32 GuideRepeatLoop(GuideWindow* window) {
    s32 start = GuideFindBlockStart(window, window->line - 1, g_LoopOpcodes, 1);
    char message[56];

    if (start < 0) {
        GuideClearWindow(window, NULL, 0);
        GuideFormat(message, "Line%d:runtime error!", window->line);
        GuidePrintLabel(window, message);
        return -2;
    }
    window->line = start;
    return -1;
}
