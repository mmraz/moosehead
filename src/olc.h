#pragma once

#include "types.h"

/*
 * Site ban structure.
 */

struct vnum_range_data {
    int min;
    int max;
    VNUM_RANGE_DATA *next;
};

bool create_room(CHAR_DATA *ch, ROOM_INDEX_DATA *room, int dir);
