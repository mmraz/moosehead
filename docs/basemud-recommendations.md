# BaseMUD and QuickMUD recommendations

A comparison of [BaseMUD](https://github.com/Synival/BaseMUD) and [QuickMUD](https://github.com/avinson/rom24-quickmud) with Moosehead, reviewed against Moosehead main at `397524c6`. These are ideas to evaluate, not a commitment to copy either codebase or change existing gameplay.

QuickMUD's prominent additions—online creation, color, multiple note boards, and copyover—largely overlap with Moosehead's existing capabilities. Moosehead's copyover uses a persistent proxy to preserve connections across a game deployment. BaseMUD builds on QuickMUD and offers a broader set of improvements.

## Recommended starting points

1. **Area validation.** Report suspicious reverse exits, inconsistent doors, missing keys, and equipment resets that target incompatible or already occupied slots. Moosehead checks whether exit destinations exist, but the reverse-exit check in `fix_exits` is commented out. Treat findings as warnings and account for intentional one-way exits and other valid exceptions; don't automatically modify existing areas.
2. **Arrival directions.** Include the direction a character came from in room arrival messages. Moosehead currently announces arrivals without a direction. Preserve existing rules for sneak, invisibility, mounts, and other special cases.
3. **Recovery rates in `score`.** Show current hit-point, mana, and movement recovery rates using Moosehead's existing calculations. Express the rates in terms of the game's actual update timing, and check whether showing them would expose information players should not see.
4. **Combined `abilities` view.** Add an optional view of skills and spells together while retaining the existing `skills` and `spells` commands.
5. **JSON world export/import.** BaseMUD supports JSON for world data. Moosehead has JSON HTTP responses and an item CSV export, but no equivalent full-world JSON import/export was identified. Assess whether offline analysis and tooling justify the work and compatibility requirements before implementing it.

## Gameplay ideas to discuss

- **Explicit `lore` command.** Moosehead already uses lore when looking at certain item descriptions. BaseMUD provides an explicit skill-based item inspection command. Decide whether a command would improve the existing experience and what information it should reveal.
- **More informative combat messages.** Consider showing enhanced-damage procs or unusually strong attacks, balanced against additional combat spam.
- **Finer wound descriptions.** More health bands for observed characters could help players assess fights, if that level of information is desirable.
- **`disengage`.** BaseMUD allows a character to stop fighting under certain conditions. Review the interaction with Moosehead's combat, fleeing, and spell recovery before adopting it.
- **Stunned or incapacitated NPCs.** Moosehead currently marks NPCs dead when their hit points drop below one. Allowing intermediate states could enable new interactions, but would affect combat and death handling substantially.

## Correctness investigation

**Broad and specific resistance interactions.** BaseMUD combines broad weapon/magic defenses with specific resistances and vulnerabilities differently. Moosehead's `check_immune` documents that specific flags may override the broad ones. Establish the intended rule and test representative combinations before treating the difference as a bug or changing balance; rockbiter weapon resistance and faerie magic resistance are useful examples.

## Code cleanup and hygiene

These recommendations combine BaseMUD's internal changes with a targeted look at Moosehead. Prefer small changes tied to a specific behavior or maintenance problem, with tests where they protect an important invariant.

### Start with correctness and feedback

1. **Address the known correctness bugs first.** The room-list traversal and output-pager issues in [bugs.md](bugs.md) have clearer player impact than a broad cleanup. Add focused reproductions, then fix them independently.
2. **Make sanitizer testing repeatable.** Provide a documented, optional AddressSanitizer/UndefinedBehaviorSanitizer build and test command, and consider a separate CI job once it is reliable. An earlier audit used both in an isolated container; the regular CI workflow currently runs the normal builds and tests. Check compatibility with Boehm GC and document any disabled checks rather than treating a clean run as proof of memory safety.
3. **Fix incremental build dependencies.** `src/Makefile` and `test/Makefile` maintain separate object lists; their suffix rules do not track the full set of included headers. Generate header dependencies and share or derive the common source list so changes can't silently leave stale objects or omit a new module from tests. Keep clean builds working for both game and OLC configurations.
4. **Add targeted behavioral tests around dangerous boundaries.** Prioritize character and object extraction during iteration, persistence failure and recovery, area/reset loading, and the proxy handoff. Exercise meaningful cases through real code where practical. Extend the test harness incrementally; the current `test/main.c` includes test `.c` files directly, which is workable but makes test isolation and symbol collisions harder as the suite grows.
5. **Audit bounded output and file errors.** The pager finding is one concrete starting point. Elsewhere, review fixed-size buffers and `sprintf`/`strcpy`/`strcat` where data can be long, and check save/load failures so a failed write does not replace good data. Use bounded operations with explicit truncation or error behavior rather than mechanical substitutions. The player-save path has already been hardened; other paths need separate review.

### Improve structure as code is touched

6. **Clarify ownership and lifetimes.** Document when characters, objects, descriptors, and their list links can be extracted or recycled. `recycle.c` combines Boehm GC allocation with explicit recycling, and the combat iteration fix demonstrates why a pointer can remain allocated while no longer representing the same live character. Add narrowly scoped helpers only when they make those rules easier to enforce. Document the HTTP thread's world lock and which operations must hold it.
7. **Split large files by responsibility.** `fight.c`, `act_obj.c`, `comm.c`, and `handler.c` are each thousands of lines long. BaseMUD separates several of these domains; in Moosehead, extract one cohesive piece at a time when working on it, such as descriptor handling or object lookup. Keep interfaces small and avoid moving large amounts of code without a behavior change or a useful boundary.
8. **Make data meanings explicit.** Object `value[]` slots and reset `arg` fields change meaning with the item or reset type. BaseMUD uses named views of these values. Consider named accessors or typed representations for one frequently edited type first, with area-file round-trip tests; a wholesale conversion could introduce compatibility bugs.
9. **Narrow interfaces and globals.** Move declarations into the owning headers, mark functions or variables `static` when they are genuinely private, and reduce reliance on `merc.h` over time. Keep shared game state explicit; don't move every global into a new central module merely for appearance.
10. **Consolidate proven duplication carefully.** BaseMUD shares logic across item commands and uses tables for wear slots. Look for common rules in Moosehead's `get`, `put`, `drop`, `give`, and wear paths, then extract small helpers with tests for the behaviors they must preserve. Keep distinct rules, such as corpse looting versus ordinary containers, explicit.

### Build and workflow follow-ups

- **Pin build inputs.** The Docker builds clone dependencies such as `libyuarel` from a moving branch, and the test image also clones `libtap`. Pin known revisions and document how to update them so rebuilding the same game version is reproducible.
- **Expand warnings and analysis gradually.** The build already uses `-Wall -Werror`. Trial additional warnings or a static analyzer on a limited scope, fix actionable results, and promote checks to CI when the signal is useful. Avoid a large formatting or warning-suppression sweep.
- **Improve test failure and timeout reporting.** Keep network/process tests bounded, including cleanup on failure, and consider an appropriate CI job timeout. The proxy test hang showed that cleanup behavior can differ across Python versions.

A sensible sequence is: known bugs, repeatable sanitizer and build checks, focused tests for the next subsystem being changed, then small structural improvements supported by those tests. Named data representations and larger file splits are longer-term work, not prerequisites for shipping gameplay fixes.

## Boundaries of this comparison

The comparison used BaseMUD's published feature list and targeted inspection of Moosehead, not an exhaustive code or gameplay audit. Features described as gaps may have related behavior elsewhere, and BaseMUD's fixes should be evaluated against Moosehead's own rules rather than applied wholesale. Existing confirmed Moosehead bugs are tracked separately in [bugs.md](bugs.md).
