#pragma once

#include "character.h"

#include "util.h"

#include "bits.h"

#include "types.h"

/*
 * Exit data.
 */
struct exit_data {
    EXIT_DATA *next;

    union {
        ROOM_INDEX_DATA *to_room;
        sh_int vnum;
    } u1;
    long exit_info;
    sh_int key;
    char *keyword;
};

/*
 * Room type.
 */
struct room_index_data {
    ROOM_INDEX_DATA *next;
    CHAR_DATA *people;
    OBJ_DATA *contents;
    EXTRA_DESCR_DATA *extra_descr;
    AREA_DATA *area;
    AFFECT_DATA *affected;
    EXIT_DATA *exit[6];
    sh_int obs_target;
    char *name;
    char *description;
    char *owner;
    sh_int vnum;
    long room_flags;
    sh_int light;
    sh_int sector_type;
    sh_int heal_rate;
    sh_int mana_rate;
    sh_int clan;
    char *label;
    long room_affects;
};

/*
 * Well known room virtual numbers.
 * Defined in #ROOMS.
 */
#define ROOM_VNUM_BOUNTY_PULL 22911
#define ROOM_VNUM_BOUNTY_ROOM 8808
#define ROOM_VNUM_BOUNTY_WATCH 3352
#define ROOM_VNUM_LIMBO 2
#define ROOM_VNUM_HUNTER 3054
#define ROOM_VNUM_CHAT 1200
#define ROOM_VNUM_DEAD 1212
#define ROOM_VNUM_TEMPLE 3001
#define ROOM_VNUM_ALTAR 3054
#define ROOM_VNUM_SCHOOL 3700
#define ROOM_VNUM_MATOOK 16504
#define ROOM_VNUM_AVARICE 31700
#define ROOM_VNUM_ZEALOT 31816
#define ROOM_VNUM_PHOENIX 3001
#define ROOM_VNUM_VALOR 3001
#define ROOM_VNUM_BALANCE 4500
#define ROOM_VNUM_CIRCLE 4400
#define ROOM_VNUM_DEMISE 31422
/* #define ROOM_VNUM_DEMISE           4201 */
#define ROOM_VNUM_HONOR 31520
#define ROOM_VNUM_HONOR_INDEX 31500
#define ROOM_VNUM_ZEALOT_INDEX 31800
#define ROOM_VNUM_WARLOCK_INDEX 31900
#define ROOM_VNUM_POSSE_INDEX 31600
/* #define ROOM_VNUM_HONOR            4300 */
#define ROOM_VNUM_MCLEOD 4600
#define ROOM_VNUM_RIDERS 6900
#define ROOM_VNUM_POSSE 31614
/* #define ROOM_VNUM_POSSE            4701 */
#define ROOM_VNUM_LEGION 4900
#define ROOM_VNUM_WARLOCK 31918
#define ROOM_VNUM_NTFOUNTAIN 3001
#define ROOM_VNUM_SINGLE_GLADIATOR 10820
#define ROOM_VNUM_TEAM_GLADIATOR 10821
#define ROOM_VNUM_TEAM_BARBARIAN 10824

/*
 * Room flags.
 * Used in #ROOMS.
 */
#define ROOM_DARK (A)
#define ROOM_NO_MOB (C)
#define ROOM_INDOORS (D)

#define ROOM_PRIVATE (J)
#define ROOM_SAFE (K)
#define ROOM_SOLITARY (L)
#define ROOM_PET_SHOP (M)
#define ROOM_NO_RECALL (N)
#define ROOM_IMP_ONLY (O)
#define ROOM_GODS_ONLY (P)
#define ROOM_HEROES_ONLY (Q)
#define ROOM_NEWBIES_ONLY (R)
#define ROOM_LAW (S)
#define ROOM_NOWHERE (T)
#define ROOM_NODIE (U)
#define ROOM_NOCLAN (V)
#define ROOM_NOCOMBAT (W)
#define ROOM_HOLY_GROUND (X)
#define ROOM_CLANONLY (Y)
#define ROOM_ISOLATED (Z) // New isolated code
#define ROOM_NOHALL (aa)

/*
 * Directions.
 * Used in #ROOMS.
 */
#define DIR_NORTH 0
#define DIR_EAST 1
#define DIR_SOUTH 2
#define DIR_WEST 3
#define DIR_UP 4
#define DIR_DOWN 5

/*
 * Exit flags.
 * Used in #ROOMS.
 */
#define EX_ISDOOR (A)
#define EX_CLOSED (B)
#define EX_LOCKED (C)
#define EX_PICKPROOF (F)
#define EX_NOPASS (G)
#define EX_EASY (H)
#define EX_HARD (I)
#define EX_INFURIATING (J)
#define EX_NOCLOSE (K)
#define EX_NOLOCK (L)
#define EX_CONCEALED (M)
#define EX_SECRET (N)
#define EX_NEW_FORMAT (O)
#define EX_BLOCKED (P)

/*
 * Sector types.
 * Used in #ROOMS.
 */
#define SECT_INSIDE 0
#define SECT_CITY 1
#define SECT_FIELD 2
#define SECT_FOREST 3
#define SECT_HILLS 4
#define SECT_MOUNTAIN 5
#define SECT_WATER_SWIM 6
#define SECT_WATER_NOSWIM 7
#define SECT_UNUSED 8
#define SECT_AIR 9
#define SECT_DESERT 10
#define SECT_MAGELAB_SIMPLE 11
#define SECT_MAGELAB_INTERMEDIATE 12
#define SECT_MAGELAB_ADVANCED 13
#define SECT_MAGELAB_SUPERIOR 14
#define SECT_ALTAR_BASIC 15
#define SECT_ALTAR_BLESSED 16
#define SECT_ALTAR_ANNOINTED 17
#define SECT_ALTAR_HOLY_GROUND 18
#define SECT_FIRE_PLANE 19
#define SECT_WATER_PLANE 20
#define SECT_OBS_ROOM 21
#define SECT_MAGELAB_INCREDIBLE 22
#define SECT_ALTAR_INCREDIBLE 23
#define SECT_MAX 24

#define IS_OUTSIDE(ch) (!IS_SET((ch)->in_room->room_flags, ROOM_INDOORS))
