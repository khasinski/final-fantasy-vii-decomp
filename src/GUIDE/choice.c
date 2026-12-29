//! PSYQ=3.5 O=1 G=8 COMM=true
#include "window.h"
#include <libetc.h>

typedef struct GuideChoice GuideChoice;

struct GuideChoice {
    char* label;
    char* inactive;
    s32 column, row;
    s32 flags;
    GuideList* child;
    s32 (*focus)(GuideList*, GuideChoice*, s32, s32);
    s32 (*accept)(GuideList*, GuideChoice*, s32);
};

#define CHOICE(i) (((GuideChoice*)window->data)[i])

s32 GuideChoose(GuideWindow* window, s32 initial, s32 vertical, u32 confirm, u32 cancel, s32 frame,
                s32 close) {
    GuideList* list = window->list;
    s32 i;
    s32 direction;
    u32 pressed;
    // Original quirk: s6 is read before assignment on leading inactive rows.
    // Once set, it stays set for the rest of the redraw loop.
    s32 redraw;
    char* label;
    s32 result;

    if (!frame) {
        window->result = initial;
        window->previousResult = !initial;
        pressed = 0;
    } else {
        pressed = window->pressed;
    }
    window->pressed = 0;
    if (window->result != -1) {
        if (vertical) {
            if ((pressed & PADLup) && window->result) {
                window->result--;
            }
            if ((pressed & PADLdown) && window->result != window->length - 1) {
                window->result++;
            }
        } else {
            if ((pressed & PADLleft) && window->result) {
                window->result--;
            }
            if ((pressed & PADLright) && window->result != window->length - 1) {
                window->result++;
            }
        }
        if (CHOICE(window->result).focus) {
            if (!frame) {
                direction = 1;
            } else {
                direction = window->previousResult <= window->result ? 1 : -1;
            }
            for (i = 0; i < window->length; i++) {
                if (!CHOICE(window->result).focus ||
                    CHOICE(window->result).focus(list, &CHOICE(window->result), window->result,
                                                 window->result == window->previousResult)) {
                    break;
                }
                if (!frame) {
                    window->result = (window->result + window->length + direction) % window->length;
                } else {
                    window->result += direction;
                    if (window->result < 0 || window->result >= window->length) {
                        window->result = window->previousResult;
                        break;
                    }
                }
            }
            if (i == window->length) {
                window->result = -1;
            }
        }
    }
    if (window->result != window->previousResult) {
        if (CHOICE(window->previousResult).focus) {
            CHOICE(window->previousResult).focus(list, &CHOICE(window->previousResult),
                                                 window->previousResult, -1);
        }
    }
    if (window->result != window->previousResult || !frame) {
        list->ops->beginChoices(&list->cursor);
        for (i = 0; i < window->length; i++) {
            list->ops->move(&list->cursor, CHOICE(i).column, CHOICE(i).row);
            if (i == window->result) {
                redraw = 1;
                if (frame) {
                    list->sound(window, 0);
                }
                list->ops->setColors(&list->cursor, list->selectedFg, list->selectedBg);
                list->ops->setStyle(&list->cursor, list->selectedStyle);
                label = CHOICE(i).label;
            } else {
                list->ops->setColors(&list->cursor, list->inactiveFg, list->inactiveBg);
                list->ops->setStyle(&list->cursor, list->inactiveStyle);
                if (i == window->previousResult) {
                    redraw = 1;
                }
                label = CHOICE(i).inactive;
                if (!label) {
                    label = CHOICE(i).label;
                }
            }
            if (redraw || !frame) {
                GuidePrintLabel(window, label);
            }
        }
        list->ops->endChoices(&list->cursor);
        window->previousResult = window->result;
    }
    result = SCRIPT_WAIT;
    if (window->result == window->previousResult && ((pressed & confirm) || (pressed & cancel))) {
        list->ops->setColors(&list->cursor, list->foreground, list->background);
        list->ops->setStyle(&list->cursor, list->style);
        result = SCRIPT_NEXT;
        if (pressed & confirm) {
            if (window->result != -1) {
                if (CHOICE(window->result).accept) {
                    result = !CHOICE(window->result).accept(list, &CHOICE(window->result), window->result);
                    if (list != window->list) {
                        if (frame) {
                            list->sound(window, 1);
                        }
                        return SCRIPT_NEXT;
                    }
                }
                if (!result) {
                    if (frame) {
                        list->sound(window, 1);
                    }
                    if (CHOICE(window->result).child) {
                        GuidePushWindow(window, CHOICE(window->result).flags);
                        GuideOpenList(window, CHOICE(window->result).child);
                        result = SCRIPT_JUMP;
                    } else if (close) {
                        window->list = NULL;
                    }
                }
            } else {
                result = SCRIPT_WAIT;
            }
        } else {
            window->result = -1;
            list->sound(window, 2);
            if (close) {
                if (window->stackDepth) {
                    GuidePopWindow(window);
                } else {
                    window->list = NULL;
                }
            }
        }
    }
    return result;
}

s32 GuideChoiceCommand(GuideWindow* window, GuideArgument* args, s32 frame) {
    s32 initial = args[0](window);
    s32 vertical = args[1](window);
    s32 confirm = args[2](window);
    s32 cancel = args[3](window);

    return GuideChoose(window, initial, vertical, confirm, cancel, frame, 0);
}
