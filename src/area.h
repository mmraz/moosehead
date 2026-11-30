#pragma once

#include "types.h"

/*
 * Reset commands:
 *   '*': comment
 *   'M': read a mobile 
 *   'O': read an object
 *   'P': put object in object
 *   'G': give object to mobile
 *   'E': equip object to mobile
 *   'D': set state of door
 *   'R': randomize room exits
 *   'S': stop (end of list)
 */

/*
 * Area-reset definition.
 */
struct reset_data {
    RESET_DATA *next;
    char command;
    sh_int arg1;
    sh_int arg2;
    sh_int arg3;
    sh_int arg4;
};

/*
 * Area definition.
 */
struct area_data {
    AREA_DATA *next;
    RESET_DATA *reset_first;
    RESET_DATA *reset_last;
    char *file_name;
    char *name;
    char *credits;
    sh_int age;
    sh_int nplayer;
    sh_int low_range;
    sh_int high_range;
    bool empty;
    bool freeze;
    bool new_area;
    bool under_develop;
    bool no_transport; /* BS for obstacle courses */
    sh_int min_vnum_room;
    sh_int max_vnum_room;
    sh_int min_vnum_obj;
    sh_int max_vnum_obj;
    sh_int min_vnum_mob;
    sh_int max_vnum_mob;
};
