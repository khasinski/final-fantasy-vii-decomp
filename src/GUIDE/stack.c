//! PSYQ=3.5 O=1 G=8 COMM=true
#include "window.h"

// Calls resume on the next line, but keep the caller's text cursor and frame.
void GuidePushWindow(GuideWindow* window, s32 flags) {
    window->stack[window->stackDepth].list = window->list;
    window->stack[window->stackDepth].script = window->script;
    window->stack[window->stackDepth].lineCount = window->lineCount;
    window->stack[window->stackDepth].nextLine = window->line + 1;
    window->stack[window->stackDepth].flags = flags;
    window->stack[window->stackDepth].result = window->result;
    window->stack[window->stackDepth].previousResult = window->previousResult;
    window->stack[window->stackDepth].data = window->data;
    window->stack[window->stackDepth].frame = window->frame;
    window->stack[window->stackDepth].textOffset = window->textOffset;
    window->stackDepth++;
}

void GuidePopWindow(GuideWindow* window) {
    window->stackDepth--;
    window->list = window->stack[window->stackDepth].list;
    window->script = window->stack[window->stackDepth].script;
    window->lineCount = window->stack[window->stackDepth].lineCount;
    window->line = window->stack[window->stackDepth].nextLine;
    window->result = window->stack[window->stackDepth].result;
    window->previousResult = window->stack[window->stackDepth].previousResult;
    window->data = window->stack[window->stackDepth].data;
    window->frame = window->stack[window->stackDepth].frame;
    window->textOffset = window->stack[window->stackDepth].textOffset;
}
