#pragma once

#include "types.h"

#define MAX_IN_RECIPE 20

/*
 * Recipes to create items
 */

struct recipe_data {
    RECIPE_DATA *next;
    int skill_sn;
    int difficulty;
    int recipe_num;
    int vnum_container;
    int vnum_complete;
    int vnum_parts[MAX_IN_RECIPE];
};
