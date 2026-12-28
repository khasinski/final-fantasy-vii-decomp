# Reading two game scripts byte by byte

[Engine walkthrough](../engine.md) · [FIELD](field.md) · [BATTLE](battle.md) · [Test setup](../build.md#gameplay-tests)

Start by identifying the interpreter. FIELD gives an entity a turn and can leave it on the same
instruction for many frames. Battle AI manipulates values and masks on a stack. On the [world map](world.md#actors-also-run-programs)
the cursor advances through 16-bit words. Each interpreter gives the numbers in its scripts a different meaning.

These two small programs come from [the mechanics tests](../../tools/scripts/test_mechanics.py).
They use controlled inputs so you can predict the result before stepping through the C code.

## FIELD · why does the answer change before confirmation?

Read `48 01 00 00 02 04 0C` as a single instruction. The bytes are hexadecimal.

| Offset | Bytes | Meaning in [`OpcodeFuncAsk`](../../src/common/field/field_windows.inc) |
|---|---|---|
| 0 | `48` | Ask the player to choose a line |
| 1 | `01` | The low nibble selects memory bank 1 |
| 2, 3 | `00 00` | Use window 0 and message 0 |
| 4, 5 | `02 04` | Allow lines 2 through 4, inclusive |
| 6 | `0C` | Read and write the selection at byte 12 of the bank |

`test_ask_cursor_and_control` calls the handler directly. The window has finished displaying
its text and `Savemap.memory_bank_1[12]` contains 2. The entity's program counter starts at zero.

| Input | Answer in RAM | Program counter | Handler returns |
|---|---|---|---|
| Down in `pressedKeysRaw` | 3 | 0 | 1, yield |
| Confirm in `pressedKeys` | 3 | 0 | 1, yield |
| No keys, window finishes closing | 3 | 7 | 0, continue |

The bank byte doubles as the live cursor position. [`DialogUpdateAsk`](../../src/common/field/field_dialog.c)
updates the selection and `OpcodeFuncAsk` writes it back even when the window stays open.
This test uses a minimum-size window. For other windows, watch for the program counter to advance
instead of assuming the close takes one update. The test also repeats the sequence with player
control disabled. On exit, the handler restores the previous lock in both cases.

## BATTLE · which opponent has the least HP?

Find `BattleOpcodeCycle` in [battle_ai.inc](../../src/common/battle/battle_ai.inc).
`test_ai_lowest_living_hp` runs this example for actor slot 4. Imagine four opponents with
8, 41, 8 and 0 HP. Only the first three are alive.

| Bytes | Operation | Result with these opponents |
|---|---|---|
| `12 70 20` | Push the address of `scriptTargetMask` | Save destination `0x2070` on the stack |
| `02 A0 20` | Read `scriptOpponentAliveMask` at `0x20A0` | Mask `0b0111` |
| `03 60 41` | Read `curHP` at `0x4160` for every slot | Values indexed by combatant slot |
| `80` | Apply the living-opponent mask | Slots 0, 1 and 2 remain eligible |
| `85` | Keep every slot tied for the minimum | Slots 0 and 2 produce `0b0101` |
| `90` | Store the mask at the saved destination | `scriptTargetMask` becomes 5 |
| `73` | End the script | The caller can read the chosen targets |

Two details explain the result. The filter excludes the dead opponent before comparing HP.
The minimum operation preserves ties. If only slots 1 and 2 are eligible, the same code writes 4.
If the input mask is empty, the output is zero.

### How to find a script address in C

The two bytes after `03` are little-endian. Read `60 41` as `0x4160`.
`BattleScriptResolveAddr` interprets these addresses in **bits**. Below `0x2000` it selects
the actor's local variables. From `0x2000` it selects shared battle state. From `0x4000`
it selects a combatant record. Subtract the base and divide by eight to find a byte offset.
Here `(0x4160 - 0x4000) / 8 = 0x2C`, the offset of `curHP` in
[the combatant layout](../../include/PREVIEWS/battle/battle.h).

## Run the examples

With PREVIEWS linked, run these from the repository root.

```sh
.venv/bin/python tools/scripts/test_mechanics.py Mechanics.test_ask_cursor_and_control -v
.venv/bin/python tools/scripts/test_mechanics.py Mechanics.test_ai_lowest_living_hp -v
```

The [full gameplay suite](../build.md#gameplay-tests) also exercises these examples against the
retail profiles. The earlier SAMPLER demo has its own [battle tests](../../tools/scripts/test_sampler_damage.py).
