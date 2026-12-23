#ifndef RETAIL_MAGIC_PAGE_TASK_H
#define RETAIL_MAGIC_PAGE_TASK_H

#include <common.h>

// The task that picks the page of primitives for every frame (select.c). It lies in g_BattleEffectSlots, whose entries
// are different in every effect. Only its first word counts here, which ends it.
extern s32* g_MagicPageTask;

void MagicSelectPage(void);

#endif
