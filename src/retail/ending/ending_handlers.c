//! PSYQ=3.3 CC1=2.6.3
// The commands of the ending scripts. The demos do not have the two for the stars.
#include <game.h>

s32 EndingOpHalt(void);
s32 EndingOpLoadFile(void);
s32 EndingOpLoadFileLzsAsync(void);
s32 EndingOpWaitCdIdle(void);
s32 EndingOpLoadTim(void);
s32 EndingOpLoadTimLzs(void);
s32 EndingOpPlayMovie(void);
s32 EndingOpWaitCdIdle2(void);
s32 EndingOpSetResolution(void);
s32 EndingOpSetDispMask(void);
s32 EndingOpWaitFrames(void);
s32 EndingOpStartFixedSprites(void);
s32 EndingOpStopSpriteTask(void);
s32 EndingOpSetLoopingSprite(void);
s32 EndingOpJumpBack(void);
s32 EndingOpFadeSprite(void);
s32 EndingOpSetVSyncMode(void);
s32 EndingOpStartStaffRoll(void);
s32 EndingOpAddStaffRollLine(void);
s32 EndingOpEnd(void);
s32 EndingOpStartMovingSprites(void);
s32 EndingOpSetSprite(void);
s32 EndingOpHideSprite(void);
s32 EndingOpMoveSprite(void);
s32 EndingOpPlayMusic(void);
s32 EndingOpWaitCdState8(void);
s32 EndingOpAkaoCommand(void);
s32 EndingOpWaitMovieFrame(void);
s32 EndingOpInitStarfield(void);
s32 EndingOpDrawStarfield(void);

s32 (*g_endingOpcodeHandlers[])(void) = {
    EndingOpHalt,
    EndingOpLoadFile,
    EndingOpLoadFileLzsAsync,
    EndingOpWaitCdIdle,
    EndingOpLoadTim,
    EndingOpLoadTimLzs,
    EndingOpPlayMovie,
    EndingOpWaitCdIdle2,
    EndingOpSetResolution,
    EndingOpSetDispMask,
    EndingOpWaitFrames,
    EndingOpStartFixedSprites,
    EndingOpStopSpriteTask,
    EndingOpSetLoopingSprite,
    EndingOpJumpBack,
    EndingOpFadeSprite,
    EndingOpSetVSyncMode,
    EndingOpStartStaffRoll,
    EndingOpAddStaffRollLine,
    EndingOpEnd,
    EndingOpStartMovingSprites,
    EndingOpSetSprite,
    EndingOpHideSprite,
    EndingOpMoveSprite,
    EndingOpPlayMusic,
    EndingOpWaitCdState8,
    EndingOpAkaoCommand,
    EndingOpWaitMovieFrame,
    EndingOpInitStarfield,
    EndingOpDrawStarfield,
};
