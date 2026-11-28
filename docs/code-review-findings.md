# Moosehead cumulative code review findings

Review baseline: `c68e7b327d1ce33cc29217efc4705c93787f920e`  
Reviewed HEAD: `510ff78a8acba6249e04ffa35ff410dc9002711b`

These findings describe behavior in the final code, not intermediate commits. No fixes have been applied. The comparison is large and includes extensive formatting changes and removal of historical data; this is not a guarantee that every gameplay path is free of defects.

## Gameplay: reclass skill-level finding withdrawn

The earlier review claimed that bypassing parent-class calculations was a regression. That conclusion was incorrect: the intended rule is to use the reclass's listed level when both the reclass and a parent class have a skill. The March 2025 changelog also documents why the current condition was introduced: the baseline could return -1 for reclass-only skills such as chee. PR #11 was closed because it would change the intended behavior.

## Startup and data recovery

### P1: Failed area recovery looks up the wrong files

`src/db.c:571` prefixes the data directory to `strArea`, although area-list entries and `area_last->file_name` can already be absolute paths. In addition, lines 586–587 and 610–611 assign a new value to `pstr2` instead of writing a string terminator through it. Even for relative names, `foo.are` becomes `foo.areold` and `foo.arebak`, rather than `foo.old` and `foo.bak`. On an area loading error, recovery may fail to find and restore the backup. Preserve absolute paths and correctly replace extensions; exercise recovery against copies of area files.

## HTTP server

### P1: Request parsing reads beyond received data

`src/http.c:262–272` passes an unterminated `recv` buffer to `regexec`. Since `recv` does not add a null byte, parsing can read uninitialized bytes beyond the request or past the allocation. The parsed path is also used to size a stack array without a practical request-size limit. Bound the request and explicitly terminate it before parsing.

### P1: A help query without a value can crash the game

`src/http.c:128` passes `params[0].val` directly to `strcmp`. The URL parser returns a null value for a key without `=`, so a request such as `/help?query` dereferences a null pointer in the HTTP thread and can terminate the entire MUD process. Validate that the query value is present before searching. The URL parser behavior was verified from the deployed library source; the crashing request was not sent to the running server.

### P1: One idle HTTP client blocks every other request

`src/http.c:263` waits indefinitely for input, and `src/http.c:315–324` handles accepted clients serially on a single HTTP thread. A client that connects and sends nothing can prevent all subsequent HTTP requests from being handled. Apply a read timeout or use bounded nonblocking/concurrent request handling.

### P1: Player endpoint reads mutable game state from another thread

`src/http.c:168–203` walks `descriptor_list` and reads characters on the HTTP thread while the game thread can add or remove descriptors and recycle character structures. These accesses have no synchronization, so a request concurrent with login, disconnect, or character changes can observe inconsistent or invalid state. Publish a synchronized snapshot or collect the response on the game thread.

### P2: HTTP requests leak allocations

`src/http.c:270` compiles a regular expression for each request without calling `regfree`. Endpoint functions return heap-allocated `json_dumps` strings, which are also not freed after `src/http.c:291`. Repeated requests accumulate memory until the process is restarted. Release these allocations or compile the expression once.

### P2: HTTP help exposes draft help entries

`src/http.c:127–130` checks the help level but not `HELP_STAT_DRAFT`. The in-game help command deliberately excludes drafts outside OLC (`src/act_info.c:3428–3432`). Anyone with HTTP access can retrieve a draft if they know its keyword. Apply the same publication and access rules to HTTP help and to help text embedded in the class and race endpoints.

## Review notes

The gameplay pass examined the cumulative changes in combat, movement, item handling and repairs, skills, spells, character creation, periodic updates, and character persistence, with particular attention to behavioral changes amid formatting. This was primarily a static comparison; it did not exhaustively execute all combinations of classes, equipment, spells, combat outcomes, and persisted character data. The existing skill test checks a reclass-only skill; the intended reclass-level rule should also be covered for skills shared with a parent class. Pre-existing issues are tracked separately in `docs/pre-existing-bugs.md`.
