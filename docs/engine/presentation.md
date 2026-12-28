# Rendering, movies and audio

[Engine walkthrough](../engine.md) · [Runtime](runtime.md) · [FIELD](field.md)

A field frame, a display refresh, a decoded movie frame and an audio update need not happen at the
same rate. When tracing a timing issue, first identify the function that advances the value you see.

## Follow one frame to the GPU

Open [`FieldMainLoop`](../../src/common/field/field_loop.c). `g_RenderBufferIndex` alternates between
zero and one. Each side has its own drawing data, so the CPU can build commands for one frame while
the previous image is displayed.

1. The loop selects a `FieldRenderData` and clears ordering tables. An **ordering table** is a set
   of linked lists of GPU drawing commands. Adding a primitive chooses where it will be submitted.
2. [Background code](../../src/common/field/field_bg.c) updates scroll, shake and drawing environments.
   `AddBackgroundToRender` queues the background when the current movie settings allow it.
3. [`FieldModelsUpdateAndRender`](../../src/common/field/field_camera.c) handles the actors.
   For geometry, follow [model transforms](../../src/common/field/field_model.c) and the
   [drawing routines](../../src/common/field/field_model_draw.s). The PS1 Geometry Transformation
   Engine (GTE) helps transform and project vertices. The GPU draws the resulting primitives.
4. The loop adds rain, waits for drawing and display timing, and installs the display and drawing
   environments. `DrawOTag` submits the scene, fade and interface tables. The interface submission
   sits outside the map visibility check. Hiding a map can leave the dialogue visible.

If an actor disappears behind scenery, inspect projection and the ordering table entry. If the
entire view is blank but a window still appears, check `mapDisplayDisabled` and movie state first.

## What happens at vertical blank?

[`VSyncCallbackFunc`](../../src/PREVIEWS/main/main.c) uses `g_VSyncRenderMode` to select work such as
the battle menu, transition swirl or result screen. It also advances the play clock when the game
is neither paused nor busy updating the save.

The fractional play clock gains 1,092 per tick. The high word carries into `Savemap.time`.
At 60 ticks per second this is close to one game second per real second. At 50 ticks the same
increment gives about five game seconds in six real seconds. Look at this accumulator when
comparing PAL play times. The area simulation can run at a different cadence again.

## Stream a movie into the frame

[Movie playback](../../src/PREVIEWS/main/movie.c) shares the CD state machine with ordinary file
loads. `CdOpMovieBuffer` and `SysMovieStartPlay` prepare playback. During a streamed movie,
`CdOpMoviePlay` sends a prepared frame to the PlayStation motion decoder (MDEC) and starts reading
its output. `MovieDecodeNextFrame` prepares another buffer and releases compressed data from the
stream ring once consumed.

`MovieStreamSliceCallback` uploads a rectangle to video RAM with `LoadImage` and requests the next
slice. The packed, in-memory path uses `MoviePackSliceCallback`. Compare both when investigating
a frame that decodes correctly but appears in the wrong place. Back in FIELD, look for
`FieldUpdateMovieStream`, `g_MovieDrawBackground` and the current frame number exposed to scripts.

## Follow a sound command to the SPU

Start with `RunBattle` in MAIN. It requests an audio state save and may request a swirl sound.
In [akao.c](../../src/PREVIEWS/main/akao.c), follow the request through three layers.

- **Commands.** `AkaoExec` interprets `g_AkaoCmd`. `AkaoDispatchCommand` handles direct commands,
  including expanding a request for consecutive sound IDs. `AkaoExecuteCommandsQueue` drains
  pending commands when the audio mutex is clear.
- **Channels.** `AkaoMainUpdate` advances audio work. `AkaoExecuteSequence` interprets channel
  instructions. Pitch, volume and other parameters can change over multiple updates.
- **Hardware voices.** `AkaoUpdateChannelParamsToSpu` checks the voice attribute mask and sends
  changed parameters to the PlayStation sound processor (SPU). Watch which mask bits clear after a write.

A gameplay test that substitutes the sound call can verify when a transaction changes the player's
inventory. It cannot verify the audible result. The [test harness](../../tools/scripts/ps1_test.py)
keeps those substitutions local to one invocation's test memory.
