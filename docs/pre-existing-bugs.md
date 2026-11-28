# Pre-existing bugs

These issues were present at baseline commit `c68e7b327d1ce33cc29217efc4705c93787f920e` and are tracked separately from regressions introduced since then. No fixes have been applied.

## Combat update traverses a recycled character's list pointer

`src/fight.c:209` advances the combat update using `ch->next` after processing the current character. Combat can extract an NPC during its own attack, for example through self-inflicted holy-weapon damage (`src/fight.c:1579–1584`). Extracted characters are placed on a free list, and `free_char` overwrites `ch->next` with the free-list pointer (`src/recycle.c:727`). The update can then follow recycled characters instead of the live character list, skipping combat updates or processing invalid characters.

The baseline already advanced using `ch->next`, despite saving `ch_next` before processing. Make iteration robust to extraction and test a combat pulse where the acting NPC dies during its own attack. Because other combatants can also be removed during the pulse, verify those cases when choosing the iteration strategy.
