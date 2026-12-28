# Party, menus and memory cards

[Engine walkthrough](../engine.md) · [Battle](battle.md) · [Record layouts](../layouts.md)

A player buys a weapon, equips it, links two materia and saves. The value in the shop window,
the stats in battle and the preview on a memory card come from different records. Follow the
writes in that order to find out why a change might appear on one screen but not the next.

## From input to a transaction

[Input code](../../src/PREVIEWS/main/input.c) separates newly pressed buttons from held buttons
that repeat. [`HandleShopMenu`](../../src/PREVIEWS/main/menu.c) loads the shop overlay, waits for
the CD request to finish and calls `SHOPMENU_Main` with a shop ID.

In [`ShopUpdate`](../../src/PREVIEWS/overlays/shopmenu/shopmenu.c), the switch that draws the
current state comes before the switch that handles input. The menu must finish fading in before
it accepts a transaction. `SysMenuHandleButtons` moves the cursor between the two switches.
The player can therefore confirm a different selection from the one just drawn.

Follow a sale of three items priced at 11 gil each.

1. The item cursor selects a two-column inventory cell. The packed [inventory entry](../../include/PREVIEWS/item.h)
   uses its low nine bits for the item ID and the remaining bits for the quantity. `INV_EMPTY` marks an empty cell.
2. The quantity panel slides in. Once it is in place, the player can change the quantity.
   A step of ten must end strictly below the available count. A single step can reach it.
3. `ShopSellItems` removes the selected quantity and halves the unit price before multiplying.
   Three items bring in **15 gil**. Halving the total instead would have produced 16.
4. The menu returns to the item list. [The shop tests](../../tools/scripts/test_systems.py) run
   the update and check the new inventory entry, gil balance and menu state.

Buying uses `ShopGetBuyLimit`. It counts items in inventory and equipment worn by available
characters. [`SysMenuAddItem`](../../src/PREVIEWS/main/menu.c) first looks for a matching stack,
then an empty slot. An existing stack caps at 99.

## From equipment to live stats

Start with `Savemap.partyID[slot]` and use the resulting character ID to select the record in
`Savemap.party`. [`SysInitPlayerStatFromEquip`](../../src/PREVIEWS/main/menu.c) combines that
record with the equipment tables. [`SysInitPlayerStatFromMateria`](../../src/PREVIEWS/main/materia.c)
applies materia effects and builds the commands, spells and summons available in battle.

For a linked pair, follow `SysApplyLinkedSlots` and `SysResolveSupportPair`. Check whether
the slots belong to a weapon or armor. Then inspect the resulting active character, including
the enabled spell list. [The worked equipment example](../battle-rules.md#from-the-save-record-to-the-party)
shows why changing the order of the stat adjustments can change the final value.

Materia uses a different representation from items. The low byte identifies the orb and the upper
24 bits hold AP. In the shop, a normal orb sells for its AP, a mastered one for 70 times the base
price, and a one-gil orb for one gil regardless of AP. Selling clears the entire selected slot.

## From RAM to a card

Read [savemenu.c](../../src/PREVIEWS/overlays/savemenu/savemenu.c) with
[the save menu header](../../include/PREVIEWS/menu/savemenu.h) and [`SaveWork`](../../include/PREVIEWS/game.h).

- **Find a file.** The low nibble of a save ID selects a zero-based file index. Bit 4 selects
  the second card. Index 14 on that card becomes a path starting with `bu10:` and ending in `-S15`.
  JP International can find two releases' files in the same slot. If both exist, it prefers International.
- **Show the list.** `LoadSaveHeader` reads the 512-byte PlayStation card header and the first
  128 bytes of the game save. It copies the game's `SaveHeader` into the preview array.
  The card manager's icon and title live in the first header. The party portrait IDs live in the second.
- **Load.** `LoadSaveFile` reads the full record, copies the saved game into `Savemap` and
  restores the menu colors. A correct preview alone cannot establish that the rest of the file is intact.
- **Save.** `UpdateSaveHeader` takes a snapshot of the party leader, party portraits, location,
  time, gil and menu colors. `WriteSaveFile` prepares the Shift-JIS title and icons, computes
  the checksum and writes the file. `SaveGameToCard` refreshes the cached preview on success.

A short transfer reduces the remaining byte count but leaves the buffer pointer at the start.
Another quirk is visible only after repeated failures. The preview retry counter counts down from
30, while the full read increments its counter. [The card tests](../../tools/scripts/test_systems.py)
simulate a working read after 31 failures so the original loop can finish.
