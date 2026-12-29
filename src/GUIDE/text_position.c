//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

s32 GuideGridColumnWidth(GuideListCursor* grid) { return grid->ops->cellWidth; }

s32 GuideGridRowHeight(GuideListCursor* grid) { return grid->ops->cellHeight; }

s32 GuideGridColumn(GuideListCursor* grid) { return grid->column; }

s32 GuideGridRow(GuideListCursor* grid) { return grid->lastRow; }

s32 GuideGridFirstRow(GuideListCursor* grid) { return grid->firstRow; }
