#pragma once

#include "types.h"

struct macro_data {
    MACRO_DATA *next;
    char *name;
    char *text;
    sh_int mark;
};

bool check_macro(CHAR_DATA *ch, char *argument);
void clear_macro_marks(CHAR_DATA *ch);
