#pragma once

#define MAX_STRING_LENGTH 4608

#include <stdbool.h>

typedef short int sh_int;

/*
 * Function types.
 */
#define args(list) list
typedef struct char_data CHAR_DATA;
typedef void DO_FUN(CHAR_DATA *ch, char *argument);
typedef bool SPEC_FUN(CHAR_DATA *ch);
typedef void SPELL_FUN(int sn, int level, CHAR_DATA *ch, void *vo, int target);

#define DECLARE_DO_FUN(fun) DO_FUN fun
#define DECLARE_SPELL_FUN(fun) SPELL_FUN fun

typedef struct plan_exit_data PLAN_EXIT_DATA;
typedef struct alliance_data ALLIANCE_DATA;
typedef struct clan_data CLAN_DATA;
typedef struct clan_char CLAN_CHAR;
typedef struct merit_tracker MERIT_TRACKER;
typedef struct plan_data PLAN_DATA;
typedef struct damage_data DAMAGE_DATA;
typedef struct affect_data AFFECT_DATA;
typedef struct area_data AREA_DATA;
typedef struct ban_data BAN_DATA;
typedef struct dns_data DNS_DATA;
typedef struct buf_type BUFFER;
typedef struct cstat_data CSTAT_DATA;
typedef struct descriptor_data DESCRIPTOR_DATA;
typedef struct exit_data EXIT_DATA;
typedef struct extra_descr_data EXTRA_DESCR_DATA;
typedef struct help_data HELP_DATA;
typedef struct help_tracker HELP_TRACKER;
typedef struct kill_data KILL_DATA;
typedef struct mob_index_data MOB_INDEX_DATA;
typedef struct note_data NOTE_DATA;
typedef struct trade_data TRADE_DATA;
typedef struct obj_data OBJ_DATA;
typedef struct obj_index_data OBJ_INDEX_DATA;
typedef struct pc_data PC_DATA;
typedef struct gen_data GEN_DATA;
typedef struct reset_data RESET_DATA;
typedef struct room_index_data ROOM_INDEX_DATA;
typedef struct shop_data SHOP_DATA;
typedef struct time_info_data TIME_INFO_DATA;
typedef struct weather_data WEATHER_DATA;
typedef struct edit_data EDIT_DATA;
typedef struct macro_data MACRO_DATA;
typedef struct line_data LINE_DATA;
typedef struct line_edit_data LINE_EDIT_DATA;
typedef struct vnum_range_data VNUM_RANGE_DATA;
typedef struct card_data CARD_DATA;
typedef struct recipe_data RECIPE_DATA;

#define MAX_INPUT_LENGTH 256
#define MAX_SKILL 450
#define MAX_GROUP 67
#define MAX_IN_GROUP 30
#define MAX_ALIAS 15
#define MAX_CLASS 15
#define MAX_GIFTS 16
#define MAX_PC_RACE 18
#define MAX_CLAN 22
#define MAX_GUILD 2
#define MAX_STATS 8
#define MAX_SAVES 3
#define MAX_GIFT 3
#define LINK_MAX 6
#define QUEST_COUNT 3 /* NEVER DECREMENT THIS OR YOU WILL BREAK LOADING */
