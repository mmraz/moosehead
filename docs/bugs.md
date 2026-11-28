# Pre-existing bugs

These findings are open as of the audit noted below. Unless a finding says otherwise, it was present at baseline commit `c68e7b327d1ce33cc29217efc4705c93787f920e`. No fixes have been applied.

## Combat update traverses a recycled character's list pointer

`src/fight.c:209` advances the combat update using `ch->next` after processing the current character. Combat can extract an NPC during its own attack, for example through self-inflicted holy-weapon damage (`src/fight.c:1579–1584`). Extracted characters are placed on a free list, and `free_char` overwrites `ch->next` with the free-list pointer (`src/recycle.c:727`). The update can then follow recycled characters instead of the live character list, skipping combat updates or processing invalid characters.

The baseline already advanced using `ch->next`, despite saving `ch_next` before processing. Make iteration robust to extraction and test a combat pulse where the acting NPC dies during its own attack. Because other combatants can also be removed during the pulse, verify those cases when choosing the iteration strategy.

## Character save can crash or overwrite a valid save after an I/O error

`src/save.c:185–201` logs an error if opening the temporary player file fails, but then calls `fclose(fp)` even though `fp` is null. A full disk, missing player directory, or permission error can therefore terminate the game during a save. Separately, the code ignores write and `fclose` failures and still renames the temporary file over the existing save, so a disk-full error during writing can replace a valid character file with an incomplete one. Check open, write/flush/close, and rename results; only replace the previous save after a complete successful write. Test with injected failures, preserving the previous save.

## Loading a pet's saved race changes its owner

`src/save.c:2158–2163` assigns the pet's `Race` field to `ch->race` instead of `pet->race`. `fwrite_pet` writes this field when a pet's race differs from its mob prototype (`src/save.c:583–584`). When such a pet is loaded, its owner gets the pet's race while the pet keeps the prototype race; if the pet race is not a playable race, later code indexing the playable-race table may also access invalid data. Test an owner and pet with different races through a save/load cycle.

## Combat traverses the global character list instead of the room list

Both `check_assist` (`src/fight.c:471`) and the mob area-attack loop (`src/fight.c:798–800`) start at `ch->in_room->people` but advance using `next`, the global character-list link, rather than `next_in_room`. They can skip eligible characters in the room and inspect characters elsewhere. Area attacks can miss combatants; assistants can select a group member in another room and fail to attack the intended local target. Test with room-list order deliberately different from global-list order.

## An unterminated line can hang the game while loading data

`src/db.c:3750–3758` reads until a newline without checking `EOF`. A comment or unmatched line at the end of a truncated player, pet, area, or other data file can leave the main game thread spinning forever. A disposable-container harness calling `fread_to_eol` on a file ending without a newline reproduced the hang. Store `getc` in an `int`, handle `EOF`, and test truncated input.

## The output pager can write past its stack buffer

`src/comm.c:4082–4105` copies a page into a fixed `4 * MAX_STRING_LENGTH` buffer without checking available space. A page containing more than 18,432 bytes before the configured line limit (for example, a large listing with `scroll 100`) can overwrite the stack. `page_to_char` accepts output larger than this buffer. Bound each page by both byte capacity and line count, and test long lines and large pages.

## Audit notes

Reviewed current code at commit `9c1cf1af`, with emphasis on file parsing, character saves, combat list traversal, output buffers, and allocation/cleanup. The existing 72 tests passed under AddressSanitizer and UndefinedBehaviorSanitizer in an isolated container; leak detection was disabled because the program uses the Boehm garbage collector. Those tests cover only a small portion of the game, so this is not evidence that the remaining code is free of memory leaks or other bugs. Findings above are static analysis except for the reproduced `fread_to_eol` hang.
