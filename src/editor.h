#pragma once

#include "types.h"

#include "menu.h"

#define EDIT_DEFAULT_ROOM 1 /* Default to current or use old */
#define EDIT_DEFAULT_OBJ 2
#define EDIT_DEFAULT_MOB 4
#define EDIT_CREATE_NOTHING 8 /* How much to prompt when creating */
#define EDIT_CREATE_MINIMAL 16
#define EDIT_CREATE_ALL 32
#define EDIT_AUTO_CREATE 64  /* Create rooms as the char walks into walls */
#define EDIT_DOUBLE_DOOR 128 /* Make double sided doors */
#define EDIT_BRIEF_MENUS 256

struct edit_data {
    AREA_DATA *area;

    ROOM_INDEX_DATA *room;
    OBJ_INDEX_DATA *obj;
    MOB_INDEX_DATA *mob;
    sh_int exit;
    int per_flags;   /* personal flags */
    long *mod_flags; /* pointer to flags to be modified */
    char **flag_table;
    MENU_DATA *prev_menu;
    VNUM_RANGE_DATA *range;
};

/* One line in the editor */
struct line_data {
    LINE_DATA *next;
    char *text;
};

/* Main editor data structure */
struct line_edit_data {
    LINE_EDIT_DATA *next;
    int cur_line, mode, flags;
    LINE_DATA *line;
    MENU_DATA *prev_menu;
    DO_FUN *call_back;
};

void do_line_editor(CHAR_DATA *ch, char *arg, DO_FUN *call_back);

#define MAX_CUSTOM_DESC 1500
#define LONG_EDIT_DESC 1 /* pedit or hedit long edit */
#define LONG_EDIT_NOTE 2 /* Any kind of note */
#define EDIT_TYPES 2     /* Update this as more are added, should be a count */
#define LONG_EDIT_EDIT 1
#define LONG_EDIT_NEWLINE 2
#define LONG_EDIT_PARAGRAPH 4
#define LONG_EDIT_DELETE 8
