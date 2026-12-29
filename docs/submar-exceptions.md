# Exceptions in the submarine battle

All functions of `src/retail/submar` match in every version that has them, but seven of them need something that plain
C does not have: variables tied to registers, a load in inline assembly, or an extra clobber. These are
temporary. They are allowed only in this module, and each one should go when a form without it is found. What follows
are conclusions from the bytes, from dumps of cc1 2.7.2 and from the source of GCC 2.7.2; they do not prove what the
original source looked like.

"Lines" are lines of the disassembly that differ from the original, and in brackets those that are left when the numbers
of the registers are ignored. Earlier drafts without the exceptions are in `nonmatching/retail/submar`, with the
details of what was tried. Where a function has two exceptions, the other one was in place for the count.

## Status

| Function | Exception | Versions | Without it | Status |
|---|---|---|---|---|
| `SubDrawSeaFloor` (`sea_draw.c`) | `gte_lh` of `loads.h` | all | 12 lines, 24 bytes too many | open, probably original |
| `SubDrawSeaFloor` (`sea_draw.c`) | `gte_lhu` of `loads.h` | all | 24 lines (12), size right | open, no evidence |
| `SubDrawColumns` (`floor.c`) | `gte_lh` of `loads.h` | all | 56 bytes too many (USA) | open, probably original |
| `SubDrawMines` (`mines_draw.c`) | `"$12"` in `gte_ldlight` of `gte.h` | all | 19 lines (0) | open, no evidence |
| `SubAimEnemies`, `SubAimTorpedoes` through `SubLengthXZ` (`aim.h`) | 3 variables in `$12` to `$14` | all | 44 (21) and 43 (20) lines | open, probably original |
| `SubRotPlayer` (`player.c`) | 3 variables in `$12` to `$14` | all but JP | 45 lines (11) | open, probably original |
| `SubSeaSplit` (`sea_split.c`) | 5 variables in `$10` and `$12` to `$15` | JP only | 177 lines (39) | open, probably original |

"Probably original" means that the compiler cannot be seen to give these bytes from plain C, and that no other code on
the discs shows how it could.

## `lh` from the scratchpad: `gte_lh`

**In the bytes.** One register holds 0x1F800000. Some signed halfwords at an offset from it are read with `lh`, others
with `lhu` and two shifts.

Two reads at offset zero now compile to the right `lh` directly. They read `work->x0` in
[the net](../src/retail/submar/sea_draw.c) and `w->v[0].vx` in [the wall loop](../src/retail/submar/floor.c).
The same field in the loop over column tops still needs the macro. A plain read there moves up
next to its store, ahead of the other seven vertex writes.

**Evidence.**
- cc1 expands a signed load to `lhu` with two shifts, and only the combine pass joins them to `lh`. It knows the bits of
  a register that is set once to a constant. For such a base it writes base + offset as base | offset when the two have
  no bit in common, and that is no address any more. So from 0x1F800000 it gives `lh` only at offset 0.
- In the 8 versions and the two demos (68,510 functions, 7,609 different ones) these two functions are the only ones
  with an `lh` at an offset from such a register. All others, in MAGIC, SNOBO, SNOBO2 and SUBMAR, have `lhu` with shifts.
- There is no second place with such a macro, so its original form is not known.

**Ruled out.**
- Other types, structures, unions, bit fields, volatile, and the base as a number or as a parameter of an inline function.
- cc1 2.6.3, 2.7.2-cdk and 2.8.1, and other options.
- The halfword macros of the SDK: they load into `$12` to `$14`, which these functions do not use for it.
- The pointer in a union with an initializer. cc1 then does not know the base, and plain C gives every `lh` in the loops
  of `SubDrawSeaFloor`. The best form needs `SEA_WORK` before the loops and the union behind them, and 17 lines (9) are
  left, with `gte_lhu` in place. The original sets its register late, which the scheduler does only for one that is set once, so its base was
  known. Two names for one constant also look less like an author's code than the macro, so the macro stays.

## Heights of the sea floor: `gte_lhu`

The four heights in `SubDrawSeaFloor` are in the order of the macro. Plain loads give the right size, but 24 lines
differ. Nothing shows that the author had a macro here. 40 minutes of the permuter gave no usable form: its only step
forward stores the pointer to the work area in the pointer to the cells.

## How `SubDrawColumns` returns the next polygon

[The wall loop](../src/retail/submar/floor.c) now uses a plain `return poly`. With a second
`for (z = w->zMax; z >= w->zMin; z--)`, GCC 2.7.2 moved the return value into the entry branch's
delay slot. That left a separate shift for the row offset and made the function four bytes too long.

The matching C tests the first row and computes its 16-bit offset before branching. At the end of each
row it decrements Z, tests the lower bound again and computes the next offset only if another row remains.
Both branches now have `sll a0,t8,6` in the delay slot. The return move stays in the epilogue.
All 3,808 bytes match in each of the eight retail builds. The signed scratchpad loads remain an exception.

## `$12` in `SubDrawMines`

The original uses `$12` nowhere in the loop over the mines, and has no
stack frame for its variables. The compiler takes `$12`, and only the numbers of the registers differ. The macro therefore names `$12` as changed. Ruled out:
cc1 2.6.3 (56 lines), and 44 combinations of unions for the colour, the corners and the range. About 470 forms with
the variables of the inner blocks shared, renamed or moved between the blocks never free `$12` and match.

`gte_stflg` and other macros of the SDK name `$12` as changed, so a macro made from one of them could have kept that.
With `"$12"` in turn in ten macros that the loop uses, those that other functions use as well break one of these
functions. The other two (`gte_dpcl_b`, `gte_strgb_m`) match, but only this loop uses them, so they show nothing.

## Variables in fixed registers

**In the bytes.** Variables are in `$12` to `$15`, in `SubSeaSplit` also in `$10`, while lower registers are free. `SubSeaSplit` never touches `$11`.

**Evidence.**
- The global allocation takes the lowest free register, except for a copy of a register that the source names. A
  variable in `$12` with free registers below it therefore had its register named, or stood behind variables that the
  compiler dropped only after the allocation.
- The registers that a function never uses show it best: `$7` to `$11` in the aiming
  functions, `$6` to `$11` in `SubRotPlayer`, `$11` in `SubSeaSplit`. A variable without a name would have taken one of
  them, whatever the source around it looks like. In `SubSeaSplit` this holds for the four variables above `$11`; `part`
  goes to `$5` without its name in 22 forms.
- Every subset of the names was tried in `SubSeaSplit` and `SubRotPlayer`. Leaving out a single one gives at least 42
  and 20 lines.
- They are variables of C and no macros of assembly. `SubLengthXZ` and `SubSeaSplit` divide them by 2 with a temporary
  in `$2` or `$3`, as the compiler does it. In `SubRotPlayer` the address of the table stands in the delay of the first
  load into `$12`; the scheduler moves nothing across a volatile asm statement.
- In all of the discs only these four functions of C have it. The other places are Sony's library, assembly written by
  hand, and registers named in the text of the GTE macros.

**Ruled out.** cc1 2.7.2-cdk and 2.8.1. With 2.6.3 the two aiming functions come closer (23 lines, 4 without the
registers), but still differ. For `SubSeaSplit` more than 90 forms of the first block, inline functions, structures,
unions and other types of the variables, see its draft.
