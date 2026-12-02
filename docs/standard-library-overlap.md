# Standard library overlap

A targeted review identified several helpers that overlap with C or POSIX library functions. This is not an exhaustive audit; preserving existing behavior matters more than replacing custom code for its own sake.

## String comparisons

The case-insensitive helpers in `src/string_util.c` are candidates for using library functions internally while retaining their existing interfaces:

- `str_cmp` overlaps with POSIX `strcasecmp`.
- `str_prefix` overlaps with `strncasecmp` and a length check.
- `str_infix` resembles `strcasestr`, which is not standard C or POSIX; portability would need consideration.
- `str_suffix` can use a length check and `strcasecmp`.

The existing helpers return false for a match. `str_cmp` and `str_prefix` also log and return a mismatch for null inputs. Check case-folding and locale behavior as well as these conventions before changing implementations. Tests should cover the intended behavior, including empty strings and relevant null inputs.

Separately, `str_cmp` builds null-argument log messages in a fixed 256-byte buffer using unbounded string operations. A long non-null argument can overflow that buffer. Fix this independently of any comparison refactoring.

## Similar helpers with different responsibilities

- `str_dup` in `src/db.c` resembles `strdup`, but uses the garbage collector and may return a shared string. Its allocation and ownership behavior must be preserved.
- `is_number` in `src/input.c` overlaps with validation using `strtol`, but checks syntax rather than converting a value or checking its range. It currently accepts a bare `+` or `-`; investigate whether callers expect that behavior before changing it.
- `string_to_lower` in `src/string_util.c` applies character conversion across a string. Standard C has no equivalent whole-string lowercase function, so a loop remains appropriate.
