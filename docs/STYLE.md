# Coding Style

Conventions followed across the game sources (`src/` and `include/`, excluding `psxsdk/` and upstream GNU `unzip.c`).
Every rule below reflects existing practice in the repository. When a compiler workaround is required to match
original bytes, keep it minimal, document why in a comment, and let `tools/scripts/check_debt.py` verify it (see
[docs/remaining-workarounds.md](remaining-workarounds.md)).

## Files and headers

- **File names:** lowercase `snake_case` (`battle_turn.c`, `field_model.c`, `magic_files.h`).
- **Compiler options:** every `.c` file with functions has a `//!` directive in its first lines
  (`//! PSYQ=3.3 CC1=2.6.3`, with optional per-release override lines such as `//! JP: ...`). Files that are
  `#include`d into another `.c` file do not carry `//!`, and files that only hold data can do without.
- **Header guards:** standard `#ifndef <GUARD>` / `#define <GUARD>` / `#endif` (never `#pragma once`). Data/template
  fragments in `src/retail/magic/*.h` that are meant to be included inside a single `.c` file may omit guards.
- **Module headers:** declare a shared function in the header for its subsystem. Include it from the definition
  and callers so that the compiler can check both. Keep private interfaces near their sources, for example
  `src/retail/world/world_camera.h`. Use the version's `include/` tree for interfaces shared across overlays.
  Group related prototypes by responsibility. Document any different declarations needed to match the original
  calling convention where the caller uses them.
- **Shared data:** declare external data in the header that describes its use. For MAGIC, keep the declarations
  of related tables in the effect's header. A declaration used in only one source can stay next to its use.
  Keep storage and initializers in the owning source.

## Order inside a file

1. `//!` compiler options and short file-level comment (what the file does).
2. `#include` directives (keep order as written; `.clang-format` sets `SortIncludes: Never`).
3. Local `#define` constants, `enum`s, and `typedef struct` / `union` definitions.
4. Global and `static` definitions in the order required by their sections.
5. Functions in link order. Put necessary forward declarations of local helpers near their first caller.
   When a dispatch table needs many forward declarations, try placing its initializer after the handlers.
   Preserve the order within each data section and verify the linked output in every affected profile.

## Types

- Use fixed-width integer types from `include/common.h`: `s8`, `u8`, `s16`, `u16`, `s32`, `u32` (plus PsyQ typedefs
  `u_char`, `u_short`, `u_long`, `SVECTOR`, `VECTOR`, `CVECTOR`, `MATRIX`, `POLY_*`, `OT_TYPE` where matching SDK
  signatures). Avoid raw `unsigned int` / `unsigned short` / `unsigned char` in game code.
- Define structs, unions, and enums as `typedef struct { ... } TypeName;` in `PascalCase`.
- Prefer real struct fields and typed pointers over raw byte-offset casts (`(u8*)ptr + 0x10`).

## Naming

- **Functions:** `PascalCase`, prefixed with the module or subsystem name for non-`static` functions
  (`BattleUnitResetTurn`, `FieldModelLoadAndInit`, `SnowDrawScore`, `MagicUpdateSpark`, `WorldActorStepBack`).
  Overlay entry points use `MODULENAME_Entry` (e.g., `MINI_Highway`, `DSCHANGE_GameOver`).
- **Globals:** `g_PascalCase` (`g_BattleState`, `g_SnowRider`, `g_WorldOt`). Exceptions: `Savemap`, disc file
  descriptors (`yama_*`) and the variables of the PsyQ library.
- **File-scope statics:** `s_PascalCase` (`s_DialogBytesRead`, `s_LfoWaveTriangle`). Where `COMM=true` or linker layout
  prevents `static`, `s_` is still used on module-private variables.
- **Locals, parameters, struct fields:** `camelCase` (`unitSlot`, `targetMask`, `frameCount`).
  Some older structs of `game.h` and `akao_private.h` still have fields in `snake_case` (`menu_color`, `voice_id`).
  In battle code use `unitSlot` or a role such as `attackerSlot`, `targetSlot`, `sourceSlot` for an index.
  The occupant's `actorId` can stay the same when its slot changes. Use `START_ENEMY` and `EFFECT_MODEL_SLOT`.
  - [SAMPLER](../include/SAMPLER/battle/battle.h) draws the party in 0–2, enemies in 3–8 and the effect model
    in 9. The 11 records of `BattleState.units` have their own limit, `NUM_UNIT_SLOTS`.
  - [PREVIEWS and the releases](../include/PREVIEWS/battle/battle.h) reserve 3 for the effect and use 4–9
    for enemies. `PARTY_TEAM_MASK` covers the three party slots, `ALLY_TEAM_MASK` also covers slot 3.
- **Constants, enum values, function-like macros:** `UPPER_SNAKE_CASE` (`NUM_PARTY`, `STATUS_POISON`,
  `SNOW_UNITS(x)`). Inline GTE macros follow PsyQ's `gte_*` lowercase naming.
- **Unused / padding fields and stack placeholders:** name unread struct padding `pad` / `unused*` and unread stack
  frame fillers `unused*` (or after the original local they represent) with a short comment explaining why they exist.

## Reading versions

- A source that builds unchanged for several discs needs only one entry in the source list. For a different
  compiler, put the profile override on the next `//!` line. Keep each original object together.
- In [BATTLE](../src/common/battle/battle_version.h), `FF7_RETAIL` includes the first Japanese release.
  `BATTLE_POST_JP` excludes it. For a rule that affects several formulas, give the rule one name
  (`SCALED_WEAPON_POWER`) and decide which profiles have it in one place.
- Name quantities by their units where the conversion matters. Keep integer division and the order of operations
  visible in damage formulas. Use the same duration for a phase boundary and the subtraction that starts the next phase.
- For binary records and script codes, follow [the layout checks](layouts.md). A comment about a game mechanic
  belongs beside the code that implements it. An offset beside a field counts bytes, even when a script counts bits.

## Comments

- Use `//` comments in English. Reserve `/* ... */` for inline struct offset / enum value annotations (`/* 0x04 */`)
  and upstream third-party code (`unzip.c`).
- Describe what the code does, not how the compiler was coaxed—except when documenting a deliberate workaround or an
  original bug of the game (`// Original bug: ...`).
- Keep comments accurate to the code; do not leave stale placeholder names (`func_800...`, `D_800...`).

## Control flow and compiler workarounds

- Write natural C (`for` loops, `switch` with `break`, early returns where they match).
- Avoid `register`, `volatile`, `goto`, `do { ... } while (0)` statement macros, inline `asm`, and byte-offset casts
  unless required for a byte-identical match. `tools/scripts/check_debt.py` finds them in `src/` and `include/`: each
  one needs a comment next to it or an entry in `configs/debt_allowlist.json`, see
  [docs/remaining-workarounds.md](remaining-workarounds.md). It does not look for `volatile` in declarations and for
  `register` without a number, which only `src/retail/chocobo/models.c` has.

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
- tables, macros of several lines and the heads of old-style functions.

`// clang-format off` is only for what is left: the one-line macros that `gte.h` and `field_gte.h` align in columns,
the enum `IfOps` in `field_opcodes.c` with one name a line, and the scripts in the `.inc` files of the ending.

Always verify byte-for-byte matching after any formatting change.

`make lint` checks the names of files, functions and types, the header guards, the integer types and, with
`check_debt.py`, the workarounds. `check_unused.py` looks for declarations that nothing uses (`--stats` counts the
constants as well), and `check_docs.py` for names, files, links and counts in these texts that no longer agree with the
sources. `check_declarations.py` compares external variable types, array lengths and function signatures between
translation units after preprocessing. It checks declarations and definitions. It skips function bodies, local
symbols and argument lists that an old-style declaration leaves unspecified. Run it with `--strict-functions` to
audit the caller and callee differences recorded in `tools/scripts/function_signatures.py`.
