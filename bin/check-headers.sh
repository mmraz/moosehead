#!/usr/bin/env bash
set -euo pipefail

repo_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
compiler=${CC:-cc}

for header in "$repo_dir"/src/*.h; do
  printf '#include "%s"\n' "${header##*/}" |
    "$compiler" -x c -std=c11 -Werror -fsyntax-only -I"$repo_dir/src" -
done

# Exercise macros whose dependencies are only visible when expanded.
"$compiler" -x c -std=c11 -Werror -fsyntax-only -I"$repo_dir/src" - <<'C'
#include "ban.h"
int ban_flags(void) { return BAN_SUFFIX | BAN_PREFIX | BAN_NEWBIES | BAN_ALL | BAN_PERMIT | BAN_PERMANENT; }
C

"$compiler" -x c -std=c11 -Werror -fsyntax-only -I"$repo_dir/src" - <<'C'
#include "character.h"
int character_checks(CHAR_DATA *ch) {
    return GET_AC(ch, 0) + GET_HITROLL(ch) + GET_DAMROLL(ch) +
           GET_SECOND_HITROLL(ch) + GET_SECOND_DAMROLL(ch) + IS_IMMORTAL(ch) +
           IS_TRUSTED(ch, 1) + HAS_KIT(ch, "test");
}
const char *character_description(CHAR_DATA *ch, CHAR_DATA *observer) {
    return PERS(ch, observer, false);
}
C

"$compiler" -x c -std=c11 -Werror -fsyntax-only -I"$repo_dir/src" - <<'C'
#include "room.h"
int room_check(CHAR_DATA *ch) { return IS_OUTSIDE(ch); }
C

"$compiler" -x c -std=c11 -Werror -fsyntax-only -I"$repo_dir/src" - <<'C'
#include "object.h"
int object_checks(OBJ_DATA *obj) {
    return CAN_WEAR(obj, ITEM_TAKE) + IS_OBJ_STAT(obj, ITEM_GLOW) +
           IS_WEAPON_STAT(obj, WEAPON_FLAMING) + WEIGHT_MULT(obj);
}
C

"$compiler" -x c -std=c11 -Werror -fsyntax-only -I"$repo_dir/src" - <<'C'
#include "note.h"
const char *note_file(void) { return NOTE_FILE; }
C
