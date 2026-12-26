# Coding Style

Conventions followed across the game sources (`src/` and `include/`, excluding `psxsdk/` and upstream GNU `unzip.c`).
Every rule below reflects existing practice in the repository. When a compiler workaround is required to match
original bytes, keep it minimal, document why in a comment, and let `tools/scripts/check_debt.py` verify it (see
[docs/remaining-workarounds.md](remaining-workarounds.md)).

## Files and headers

- **File names:** lowercase `snake_case` (`battle_turn.c`, `field_model.c`, `magic_files.h`).
- **Compiler options:** every compiled `.c` file begins with a `//!` directive in its first lines (`//! PSYQ=3.3 CC1=2.6.3`,
  with optional per-release override lines such as `//! JP: ...`). Files that are `#include`d into another `.c` file
  do not carry `//!`.
- **Header guards:** standard `#ifndef <GUARD>` / `#define <GUARD>` / `#endif` (never `#pragma once`). Data/template
  fragments in `src/retail/magic/*.h` that are meant to be included inside a single `.c` file may omit guards.
- **Module headers:** shared types and prototypes live in `include/<VERSION>/<module>/<module>_private.h` or
  `src/retail/<module>/<module>_private.h`. In `src/retail/magic/`, per-effect code units that share globals with a
  `*_data.c` file declare those `extern`s at the top of the `.c` file or in a small local header.

## Order inside a file

1. `//!` compiler options and short file-level comment (what the file does).
2. `#include` directives (keep order as written; `.clang-format` sets `SortIncludes: Never`).
3. Local `#define` constants, `enum`s, and `typedef struct` / `union` definitions.
4. `extern` declarations, global and `static` definitions, and forward declarations of `static` helpers.
5. Functions, in link order.

## Types

- Use fixed-width integer types from `include/common.h`: `s8`, `u8`, `s16`, `u16`, `s32`, `u32` (plus PsyQ typedefs
  `u_char`, `u_short`, `u_long`, `SVECTOR`, `VECTOR`, `CVECTOR`, `MATRIX`, `POLY_*`, `OT_TYPE` where matching SDK
  signatures). Avoid raw `unsigned int` / `unsigned short` / `unsigned char` in game code.
- Define structs, unions, and enums as `typedef struct { ... } TypeName;` in `PascalCase`.
- Prefer real struct fields and typed pointers over raw byte-offset casts (`(u8*)ptr + 0x10`).

## Naming

- **Functions:** `PascalCase`, prefixed with the module or subsystem name for non-`static` functions
  (`BattleUnitResetTurn`, `FieldModelLoad`, `SnowDrawHud`, `MagicUpdateSpark`, `WorldActorStepBack`).
  Overlay entry points use `MODULENAME_Entry` (e.g., `MINI_Highway`, `DSCHANGE_GameOver`).
- **Globals:** `g_PascalCase` (`g_BattleState`, `g_SnowRider`, `g_WorldOt`). Exception: `Savemap` and disc file
  descriptors (`yama_*`).
- **File-scope statics:** `s_PascalCase` (`s_DialogBytesRead`, `s_LfoWave0`). Where `COMM=true` or linker layout
  prevents `static`, `s_` is still used on module-private variables.
- **Locals, parameters, struct fields:** `camelCase` (`unitSlot`, `targetMask`, `frameCount`).
  In battle code, use `unitSlot` (or a role variant such as `attackerSlot`, `targetSlot`, `enemySlot`) for indices
  into the 10 battle unit slots (`0..2` party, `3` effect model, `4..9` enemies), reserving `actorId` for persistent
  character/enemy identity.
- **Constants, enum values, function-like macros:** `UPPER_SNAKE_CASE` (`NUM_PARTY`, `STATUS_POISON`,
  `SNOW_UNITS(x)`). Inline GTE macros follow PsyQ's `gte_*` lowercase naming.
- **Unused / padding fields and stack placeholders:** name unread struct padding `pad` / `unused*` and unread stack
  frame fillers `unused*` (or after the original local they represent) with a short comment explaining why they exist.

## Comments

- Use `//` comments in English. Reserve `/* ... */` for inline struct offset / enum value annotations (`/* 0x04 */`)
  and upstream third-party code (`unzip.c`).
- Describe what the code does, not how the compiler was coaxed—except when documenting a deliberate workaround or an
  original bug of the game (`// Original bug: ...`).
- Keep comments accurate to the code; do not leave stale placeholder names (`func_800...`, `D_800...`).

## Control flow and compiler workarounds

- Write natural C (`for` loops, `switch` with `break`, early returns where they match).
- Avoid `register`, `volatile`, `goto`, `do { ... } while (0)` statement macros, inline `asm`, and byte-offset casts
  unless required for a byte-identical match. Every remaining instance in `src/` is tracked by
  `tools/scripts/check_debt.py` against `configs/debt_allowlist.json` and explained in
  [docs/remaining-workarounds.md](remaining-workarounds.md).

## Formatting (`.clang-format`)

The repository ships a `.clang-format` based on `LLVM`:
- 4-space indentation, no tabs.
- 120-column line limit (`BreakStringLiterals: false`).
- Left-aligned pointers and qualifiers (`u8* ptr`, `const s32* data`).
- Braces on `if` / `for` / `while` (`InsertBraces: true`).
- `SortIncludes: Never`.

`make format FILE=src/...` formats one file, `make format` all of them, and `make format-check` lists the files that
would change. It leaves alone
- the files in `.clang-format-ignore`: `psxsdk/`, `unzip.c` and headers that only hold the contents of a table,
- tables, macros of several lines and the heads of old-style functions, so no `// clang-format off` is needed.

Always verify byte-for-byte matching after any formatting change.

`make lint` checks the names of files, functions and types, the header guards, the integer types and, with
`check_debt.py`, the workarounds.
