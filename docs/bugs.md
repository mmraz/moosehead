# Pre-existing bugs

These findings are open as of the audit noted below. Unless a finding says otherwise, it was present at baseline commit `c68e7b327d1ce33cc29217efc4705c93787f920e`. No fixes have been applied.

## Combat traverses the global character list instead of the room list

Both `check_assist` (`src/fight.c:471`) and the mob area-attack loop (`src/fight.c:798–800`) start at `ch->in_room->people` but advance using `next`, the global character-list link, rather than `next_in_room`. They can skip eligible characters in the room and inspect characters elsewhere. Area attacks can miss combatants; assistants can select a group member in another room and fail to attack the intended local target. Test with room-list order deliberately different from global-list order.

## Audit notes

Reviewed current code at commit `9c1cf1af`, with emphasis on file parsing, character saves, combat list traversal, output buffers, and allocation/cleanup. The existing 72 tests passed under AddressSanitizer and UndefinedBehaviorSanitizer in an isolated container; leak detection was disabled because the program uses the Boehm garbage collector. Those tests cover only a small portion of the game, so this is not evidence that the remaining code is free of memory leaks or other bugs. Findings above are static analysis except for the reproduced `fread_to_eol` hang.
