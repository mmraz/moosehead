# Standard library overlap

A targeted review identified several helpers that overlap with C or POSIX library functions. This is not an exhaustive audit; preserving existing behavior matters more than replacing custom code for its own sake. The supported build environment is the Ubuntu-based Docker image, so cross-platform portability is not a requirement.

## Similar helpers with different responsibilities

- `is_number` in `src/input.c` overlaps with validation using `strtol`, but checks syntax rather than converting a value or checking its range. It currently accepts a bare `+` or `-`; investigate whether callers expect that behavior before changing it.
