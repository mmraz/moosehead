#pragma once

#include <stdio.h>
#include "types.h"

#include "bits.h"

/* Live edit defines */

#define PLAN_ROOM 1
#define PLAN_MOB 2
#define PLAN_ITEM 4
#define PLAN_EXIT 8
#define PLAN_MASK_TYPE 15
#define PLAN_PLANNED 16
#define PLAN_PLACED 32
#define PLAN_PREVIEWED 64

/* Room type flags */
#define PLAN_ROOM_REGEN 1
#define PLAN_ROOM_LAB 2
#define PLAN_ROOM_ALTAR 4
#define PLAN_ROOM_OUTDOORS 8
#define PLAN_ROOM_MARKED 16 /* Used for removal marking */
#define PLAN_ROOM_DARK 32

/* Mob type flags */
#define PLAN_MOB_MERCHANT 1
#define PLAN_MOB_HEALER 2
#define PLAN_MOB_GOOD 4 /* Neutral is default */
#define PLAN_MOB_EVIL 8
#define PLAN_MOB_NEUTER 16 /* Male is default */
#define PLAN_MOB_FEMALE 32

/* Item type flags */
#define PLAN_ITEM_PORTAL 1
#define PLAN_ITEM_DRINK 2
#define PLAN_ITEM_FURNITURE 4
#define PLAN_ITEM_DOODAD 8
#define PLAN_ITEM_FOUNTAIN 16
#define PLAN_ITEM_PIT 32
#define PLAN_MASK_OBJ 63
#define PLAN_ITEM_HIDDEN 64
#define PLAN_EXIT_CLOSABLE 1
#define PLAN_EXIT_LOCKABLE 2
#define PLAN_EXIT_NOPICK 4
#define PLAN_EXIT_HIDDEN 8
#define PLAN_EXIT_CLOSED 16
#define PLAN_EXIT_LOCKED 32
#define PLAN_EXIT_NOPASS 64

/* To add new defines, any ranges need to be continuous.  Otherwise they may be
 * added at the end regardless of what the value is for. */
/* Existing values may be changed, but be VERY CAREFUL incrementing all the
 * others - they must not overlap, and they must line up with the table define
 * in const.c */
#define PRICE_ROOM 0
#define PRICE_R_REGEN 1
/* Regen values: 100-200% at 25% per = 4
 * 200%-300% at 10% per = 10.  14 */
#define PRICE_R_REGEN_MID 4 /* Cutoff for calculation shift */
#define PRICE_R_REGEN_END 14
#define PRICE_R_REGEN_COUNT 14 /* Count of them, not index locked */
#define PRICE_LAB 15
#define PRICE_LAB_END 19  /* 5 lab types */
#define PRICE_LAB_COUNT 3 //5 /* Temporary lowering */
#define PRICE_ALTAR 20
#define PRICE_ALTAR_END 24 /* 5 altar types */
#define PRICE_ALTAR_COUNT 5
#define PRICE_ITEM 25 /* Generic item, probably cost 0 */
#define PRICE_FURNITURE 26
#define PRICE_F_REGEN 27
#define PRICE_F_REGEN_END 30
#define PRICE_F_REGEN_COUNT 4 /* 4 regen upgrades to furniture */
#define PRICE_FOUNTAIN 31
#define PRICE_PIT 32
#define PRICE_PORTAL 33
#define PRICE_DOODAD 34
#define PRICE_DRINK 35
#define PRICE_MOB 36 /* Generic mob, probably cost 0 */
#define PRICE_HEALER 37
#define PRICE_H_LEVEL 38
#define PRICE_H_LEVEL_END 52 /* 15 levels of healer upgrades */
#define PRICE_H_LEVEL_COUNT 15
#define PRICE_MERCHANT 53
#define PRICE_M_ITEM 54
#define PRICE_M_DISCOUNT 55
#define PRICE_M_DISCOUNT_END 59 /* 5 levels of discounts */
#define PRICE_M_DISCOUNT_COUNT 5
#define PRICE_EXIT 60       /* Basic exit price */
#define PRICE_E_CLOSABLE 61 /* Exit settings */
#define PRICE_E_LOCKABLE 62
#define PRICE_E_NO_PICK 63
#define PRICE_E_HIDDEN 64 /* Price to hide an exit */
#define PRICE_LINK                                                             \
    65 /* Price to add a link between rooms - standard room price only includes one exit */
#define PRICE_TOTAL                                                            \
    66 /* Make sure this is kept up to date or the PRICE_STR macro breaks */
/* PRICE_TOTAL should be the final value + 1 -- ie, the count */

/* No next because this is only attached to a room */
struct plan_exit_data {
    bool valid;
    PLAN_EXIT_DATA *next; /* For recycling */
    PLAN_DATA
    *exit; /* The actual exit object if it exists, default exit otherwise */
    PLAN_DATA *link;          /* The room it's linked to */
    ROOM_INDEX_DATA *outside; /* Generally NULL */
};

/* All one type because the convenience is worth it for sorting through lists */
/* Some of the variables could be compressed, but the code stays a little more
 * readable by having settings a little more spread out */
struct plan_data {
    PLAN_DATA *next;
    CLAN_DATA *clan;
    bool valid;
    long type;      // Room, mob, item, exit. Planned, placed
    int plan_index; /* Unique for within this hall, locked on creation */
    int cost;
    bool editing; /* Someone is editing it */
    bool reviewed;
    bool flagged;
    char *label; /* Unique identifier */
    char *name;
    char *short_d;
    char *long_d;
    char *desc;
    char *previewer;
    int opt[2];     /* Varies based on type */
    long flags;     /* Varies based on type */
    void *to_place; /* The actual object if it has been placed */
    int loc;        /* If it's placed, the room's index - mob and item only */
    PLAN_EXIT_DATA
    *exits; /* Array of exits, set ONLY if this is a placed room */
};

void verify_price_table(void);
bool check_legal_hall(ROOM_INDEX_DATA *room);
void read_to_tilde(FILE *fp, char **string);
void update_room_sign(CLAN_DATA *clan, ROOM_INDEX_DATA *room);
void fwrite_plan_obj(FILE *fp, PLAN_DATA *obj);
void fwrite_room_exits(FILE *fp, PLAN_DATA *obj);
void edit_stop(CHAR_DATA *ch);
PLAN_DATA *find_edit_obj_by_index(PLAN_DATA *start, int type, int plan_index);
void set_obj_cost(CHAR_DATA *ch, PLAN_DATA *obj, bool hedit, bool override);
bool save_hall(char *clan_name, PLAN_DATA *plans, bool save_immediately);
void do_save_clan(CLAN_DATA *clan);
void save_clan(CHAR_DATA *ch, bool save_c, bool save_h, bool hedit);
void fread_clan_hall(FILE *fp, PLAN_DATA **head, CLAN_DATA *clan);
void respawn_plan_obj(PLAN_DATA *obj, PLAN_DATA *start, bool show_creation);
void clear_string(char **str, char *new_str);
void do_hedit(CHAR_DATA *ch, char *argument);
void do_pedit(CHAR_DATA *ch, char *argument);

#define EDITMODE_HALL (A)
#define EDITMODE_PERSONAL (B)
#define EDITMODE_DESC (C)
#define EDITMODE_EDIT (D)
#define EDITMODE_RULES (E)
#define EDITMODE_CHARTER (F)
