# Hidden controls and debug flags on PS1

[Engine walkthrough](../engine.md) · [Perfect Guide on Disc 4](../perfect-guide.md) · [Controller tests](../../tools/scripts/test_hidden_inputs.py)

The most accessible example is the Chocobo betting screen. Hold **R2 on controller 1**
and move the D-pad on controller 2. The preview stops turning automatically and the
second controller rotates the rider and mount. No memory edit is needed in this screen.

[InputReadPadsRaw](../../src/PREVIEWS/main/input.c) accepts digital pad reports with ID
`0x41`. It inverts the active-low buttons and puts controller 1 in the low halfword and
controller 2 in the high halfword. The source numbers the ports from zero. The menu
remapper changes the first half only. A raw read bypasses that mapping.

## Chocobo racing

There are three independent checks.

### Choose the rider during loading

1. Enter a race **as a rider**. A spectator always sees a jockey, even if the shortcut registers.
2. Use a digital controller in port 2. If the emulator sends an analog report such as
   `0x73`, the game's raw reader returns zero for that port. To check the connection,
   try the [preview controls](#move-the-preview-at-the-betting-screen) in a separate run.
3. **Before confirming the last dialogue on controller 1**, hold **△ + ○ + × + □**
   on controller 2 and add **R1 for Cid** or **R2 for Tifa**. Keep the buttons down
   through loading. Both shoulders together select Tifa because the R2 write comes last.
   If using a keyboard, check that it registers all five presses together.

The first [race initialization](../../src/retail/chocobo/init.c) reads the buttons
**before music and track loading**. [Model setup](../../src/retail/chocobo/models.c)
then picks the rider. The [second read](../../src/retail/chocobo/main.c) can change
the stored byte but leaves the model alone. Both reads precede the betting screen.
Retry from a save made before entering the minigame.

When the player races, the model index is 6 plus byte 6 of field bank 3. Values
0, 1 and 2 give Cloud, Cid and Tifa. The [wiki comparison](../wiki-comparison.md#who-rides-the-chocobo)
explains the different labels for this byte. In the US emulator captures only the
buttons on port 2 changed. The [linked tests](../../tools/scripts/test_hidden_inputs.py)
check the report format, both reads and the selected model in eight retail builds.

#### US PS1 debugger checks

At the **first** hit of `0x800A16C0`, just after the raw read, inspect the upper half
of `v0`. With only these five buttons held it is `00F8` for Cid or `00F2` for Tifa.
The four bytes at `0x800696CE` are normally `00 41 FF 07` or `00 41 FF 0D`, respectively.
At entry to `ChocoboInitModels` (`0x800A1F40`), check the rider byte at `0x8009D48E`
and participation byte at `0x8009D491`. Zero participation means spectating.
After model setup, the halfword at `0x800B765C` is 6 (Cloud), 7 (Cid), 8 (Tifa)
or 10 (jockey). A changed rider byte alone does not establish a visible switch.

### Move the preview at the betting screen

[ChocoboBetMenu](../../src/retail/chocobo/bet.c) reads both pads once per iteration.
With R2 held on controller 1, `ChocoboDrawBetPreview` applies these controller 2 inputs.

| Controller 2 | Change per preview update |
|---|---|
| Left / Right | Yaw +1 / −1 |
| Up / Down | Pitch +1 / −1 |
| L1 / L2 | Roll +1 / −1 |
| R1 / R2 | Depth −20 / +20, clamped to 150…2048 |
| Square / Circle | X −20 / +20, clamped to −1024…1024 |
| Triangle / Cross | Y −20 / +20, clamped to −1024…1024 |
| Select | Restore X = 320, Y = 240, Z = 900. Keep all three angles. |

**Check the rider buttons without reloading.** Keep R2 down on controller 1.
On controller 2, tap Select to center the preview. Hold Square, then add Circle.
The model should move left and stop. Keep both held, add Triangle, then Cross.
It should move up and stop. While holding all four, briefly add R1 to zoom in
or R2 to zoom out. Keep each step short to avoid hitting the limits. Continued
drift with both opposite buttons down suggests a missing input. Zoom alone
cannot prove the four face buttons registered since each pair cancels out.
This tests the controls only. The rider for this race has already been chosen.

The translation matrix is built before input, so position changes appear on the next
update. Rotation changes apply immediately. With the no-betting flag set, the race
[skips this screen](../../src/retail/chocobo/main.c).

### Recover stamina during the race

The running race checks R1 and R2 on controller 1 alternately. Holding both satisfies
each successive check. On the eleventh accepted sample, a player-controlled entry
recovers the integer part of maximum stamina divided by 150, capped at the maximum.
The code checks participation, so automatic steering still qualifies.

## Battle error recovery

**L1 + R1 + Select** on controller 1 is an exact comparison with `0x010C` in
[SysShowEngineError](../../src/PREVIEWS/main/kernel.c). It uses the battle input state.
An extra button prevents acknowledgment. With no pending error, the routine returns.

The battle starts with error code −1. A failure such as a
[full action queue](../../src/common/battle/battle_queue.c) sets a nonnegative code.
The handler sets bit `0x100`, runs the queue and waits. The
[banner](../../src/common/battle/battle_turn.c) cycles through three messages.
On acknowledgment the handler sets `BATTLE_END_ESCAPE_EFFECT` in the battle flags.

In a US emulator run we selected scene 1 in BROM and injected the queue-full code
`0x28` during the fight. The banner showed scene 1, code 40, then asked for a reset.
With Square also held, the key state was `0x018C` and the escape bit stayed clear.
Releasing Square changed it to `0x010C` and set the escape mask `0x0008`. The fight ended
without rebooting the console. We set the error code directly. The queue itself was not full.

## BROM and the menu launcher

The [main loop](../../src/PREVIEWS/main/main.c) reads `Savemap.current_module` at
offset `0xB94`. [The loader](../../src/PREVIEWS/main/yamada.c) handles state 4 by
loading `BATTLE/BROM.X`. Ordinary new games select FIELD. We have no confirmed
controller shortcut into state 4 from normal play.

Inside the [scene picker](../../src/PREVIEWS/overlays/brom/brom.c), Up and Down
change the scene by +1 and −1, Left and Right by +10 and −10. Start or Circle starts
the battle. Select leaves. Triangle enters the
[menu launcher](../../src/PREVIEWS/main/menu.c), which **reads the pad again**.
Hold the shoulder through this second read. The first matching row wins.

| Held on controller 1 when pressing Triangle | Result |
|---|---|
| L1 | Shop 0 |
| R1 | Title screen, then write 30 inventory slots and open Save |
| L2 | Party selection |
| R2 | Name entry for IDs 0 through 8, then ID 100 |
| No shoulder | Enable all menu entries and open the party menu |

**Use a disposable session.** The R1 branch writes five sets of the six stat sources
to the final 30 slots, each with a quantity of 99. The default branch also changes
live save data. Tests intercept menu entry points and verify the writes in isolated RAM.

For the US visual check, only the new-game module constant was changed in emulator RAM
at `0x80011BC4` from 1 to 4. We confirmed the shop, party selection, Cloud naming,
title and party menu screens. The picker itself showed a Japanese FFVII logo without
a readable scene number. One tap of Up followed by Circle reached scene 1.
The [SAMPLER picker](../../src/SAMPLER/overlays/brom/brom.c) has empty branches for
Triangle and Circle and starts a scene with Start. Its controls differ.

## Speed Square and Fort Condor

[JetInputUpdate](../../src/retail/jet/jet.c) runs a separate control scheme when
`g_JetAimMode` is zero and the ride is unpaused. Initialization sets it to one.
No in-game switch to zero has been established.

- L1 adds 1024 to speed per update. L2 subtracts 1024 if speed is at least 1024.
  Start sets speed to zero and still passes through the usual pause toggle.
- The D-pad modifies stored fog distances. The face buttons and R1/R2 modify a
  three-axis offset. The fog was already submitted and the offset has no consumer.
  The observed motion change comes from the speed controls.
- In paired US runs with identical L1 input, the normal mode kept speed at 16,384.
  At the sample 21 input updates later in mode zero it reached 37,888. Later track logic also affects speed.

[Fort Condor](../../src/retail/condor/screen.c) selects draw calls using
`g_CondorDebugMode`. The flag starts at zero. No controller binding for changing it has been found.

- **0** draws the map and leaves the tracked triangle alone.
- **1** looks like normal gameplay, but starts tracking the selected unit's triangle.
- **2** draws the navigation mesh against a dark blue background (RGB 0, 0, 48).
- **3** draws the mesh over the map.

We captured modes 2 and 3 during unit placement. In all three nonzero modes
[the frame swap](../../src/retail/condor/frame.c) updates the triangle **after**
submitting the current frame. The next frame can highlight that triangle and
[up to three neighbors](../../src/retail/condor/draw.c). With no active interface
or no selected unit, tracking resets to −1.

## FIELD and the second controller

[FieldEventInit](../../src/common/field/field_event.c) checks **Select on controller 2**
in the raw state already stored in `FieldState`. The function does not poll the hardware
at this point. It sets the error marker and writes STOP (4). In all eight tests the first
update still reached the script cycle, for two different reasons.

- In seven builds, [InitFieldDebugPages](../../src/common/field/field_debug.c) resets
  the mode to GO (3), hides the pages and clears the step request. The event update
  clears the error marker. After initialization, STEP (5) waits for a nonzero
  `g_DebugStepRequest`. The opcode cycle clears the request. The actor and page flags
  further control where the interpreter yields.
- Japan International retains the write of STOP, but its
  [FIELD build](../../include/PREVIEWS/field/field_private.h) omits the debugger.
  The update calls the opcode cycle unconditionally. Select does not open a debug menu.

In the [SAMPLER battle callback](../../src/SAMPLER/overlays/battle/battle_sys.c),
controller 2 Circle can release a paused simulation for an update when both
`g_BattlePaused` and `g_SavemapBusy` are already set. The busy flag stays set.
We have not confirmed a normal way to enter that state in the demo. The
[shared retail callback](../../src/common/battle/battle_sys.c) simply copies the
pause state. The SAMPLER branch does not carry over.

## Verification and addresses

Run `make test-mechanics` after [building](../build.md). The
[56 retail cases](../../tools/scripts/test_hidden_inputs.py) cover the FIELD gate,
battle acknowledgment, BROM menu dispatch, rider choice, race participation, preview controls and JET speed.
They use R3000 execution with synthetic pad reports or battle-key samples and intercept
services outside the tested path. The full-emulator observations above are from US Disc 1
with PCSX-ReARMed. No disc image or memory card was changed. The other regions have
not been visually replayed.

These virtual addresses come from the retail maps, including the [US map](../../configs/retail/USA.json).
The last two columns apply only while the corresponding minigame is loaded.
The two Spanish builds share the code and addresses.

| Disc 1 | Saved module (16-bit) | Battle error (32-bit) | FIELD mode (8-bit) | FIELD request (8-bit) | JET aim (8-bit) | Condor mode (32-bit) |
|---|---|---|---|---|---|---|
| JP | 8009BA10 | 80062CDC | 80098794 | 8006F740 | 800D1940 | 8012C344 |
| USA | 8009D278 | 80062F14 | 80099FFC | 80070788 | 800D1960 | 8012C400 |
| JP International | 8009C8C8 | 80062D90 | 80099650 | — | 800D1960 | 8012C400 |
| PAL English | 8009D144 | 80062E0C | 80099ECC | 8007066C | 800D1978 | 8012C400 |
| PAL French | 8009D38C | 80062EF4 | 8009A114 | 800708B4 | 800D1978 | 8012C45C |
| PAL German | 8009D34C | 80062EB4 | 8009A0D4 | 80070874 | 800D1978 | 8012C45C |
| PAL Spanish | 8009D340 | 80062EA8 | 8009A0C8 | 80070868 | 800D1978 | 8012C45C |
