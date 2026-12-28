# FIELD · how a map becomes playable

[Engine walkthrough](../engine.md) · [Decode ASK](scripts.md) · [Runtime and loading](runtime.md)

Stand next to a character, start a conversation, choose an answer and walk away. That short sequence
involves a script interpreter, a dialogue window, a player model and a walkmesh. Start with
[`FieldMainLoop`](../../src/common/field/field_loop.c) to see their order within a frame.

## Load the room

[`FieldLoadMimDatFiles`](../../src/common/field/field_main.c) handles two inputs. The MIM holds
the background textures. The DAT supplies the map data, including pointers to scripts, triggers,
encounters and model information. A preloaded MIM can already be in RAM. The loader finishes the pending
read and decompresses it instead of starting a fresh read of that texture file.

`FIELD_Main` checks the previous mode before initializing the map. Compare an arrival from a different
field with a return from battle. The latter sets `g_FieldEventReinit`. In
[`FieldEventUpdate`](../../src/common/field/field_event.c) that flag resets dialogue and cursor state.
Re-entering the FIELD overlay and starting a new room are separate events.

## Give each actor a turn

A script entity has a program counter in `g_FieldScriptPC`. A visible model has position, direction
and animation data in `g_FieldEntity`. The entity and model indices can differ. Look up
`g_EntityToModel` when an opcode affects the wrong character in a trace.

The [map comparison](../index.html#map-comparison) reads the original eight-byte author, event and entity
names. For example, the file stem `MD1_1` identifies event `md1_1e` in SAMPLER and `md1_1`
in PREVIEWS. Both carry the author tag `kita`. Empty and repeated names occupy real entity slots.
Opcode 0xA4 prints [show in SAMPLER](../../src/SAMPLER/overlays/field/field_opcodes.c)
and [visi in PREVIEWS](../../src/common/field/field_actor_commands.inc).

On `NMKIN_4`, PREVIEWS still creates a model for entity 4 (`save`) with CHAR 1, then hides it with
`A4 00` at event offset 0x3E3. The US release positions it with XYZI and adds entity 5
(`savel0`). Its first script sets up a line at 0x437. The touch handler in slot 5 starts
at 0x447 and can display message 26 at 0x460. The [atlas verification](../../tools/scripts/demo_atlas.py)
finds these scripts by name and follows their entry offsets in both files.

[`FieldEventOpcodeCycle`](../../src/common/field/field_event.c) visits entities and dispatches a byte
through the 256 entries of `g_FieldOpcodes`. An eligible entity can execute up to eight opcodes
per pass. Returning one yields the rest of that turn. Whether the interpreter retries the same opcode
depends on what the handler did to the program counter.

Two handlers illustrate the difference.

- **WAIT.** [`OpcodeFuncWait`](../../src/common/field/field_opcodes.c) reads a little-endian count from the two bytes after the opcode.
  A nonzero wait leaves the program counter in place while the counter runs down. At one, it clears
  the counter, advances three bytes and lets the script continue. A zero wait advances immediately
  but still yields the turn.
- **ASK.** [`OpcodeFuncAsk`](../../src/common/field/field_windows.inc) reads the selected line from a script variable and calls
  [`DialogUpdateAsk`](../../src/common/field/field_dialog.c). It writes the selection back on every
  pass. While the question is open, it locks movement and yields. On completion it restores the prior
  lock and advances seven bytes. A script that disabled player control before the question can keep
  it disabled after the window disappears.

The [operand macros](../../include/field_script.h) explain which bytes encode values and which
select memory banks. For a dialogue bug, track the program counter, the selected bank and the
window state together. The display code draws the current windows after the script pass.

## Move on the walkmesh

[`FieldEntityMovementUpdate`](../../src/common/field/field_entity.c) turns directional input into a
heading relative to the map's control direction. `FieldEntityMove` tests the proposed position
against the walkmesh. Watch the triangle index `posI` as well as X and Y. `FieldEntityCalculateZ`
uses the triangle to find height. When FIELD hands the position to a battle, it divides the stored
X and Y coordinates by 4,096 and also preserves the triangle index.

An accepted step can reach [`FieldBattleCheck`](../../src/common/field/field_battle.c).
The step counter and Cat's Bell update before the check for disabled encounters. A map can therefore
suppress fights while walking still heals the party. The pre-emptive and danger rolls use one set
of indices into the random table. Formation selection has its own index. Advancing one sequence
does not advance the other.

## Leave the room or open a menu

Look back at the checks in `FieldMainLoop`. A shop, save screen or party menu sets
`g_GameState` to `GAMESTATE_MENU` and returns with the specific request still in
`g_FieldState.eventCmd`. A battle saves the map position and selects `GAMESTATE_BATTLE`.
Both paths stop map preloading. Follow `HandleShopMenu` in [MAIN](../../src/PREVIEWS/main/menu.c)
to see how the more specific request selects the next overlay.
