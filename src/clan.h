#pragma once

#include <time.h>
#include "bits.h"

#include "types.h"

struct merit_tracker {
    MERIT_TRACKER *next;
    bool valid;
    int amount;
    int expire;
};

struct alliance_data {
    CLAN_DATA *clan;
    int duration;
    ALLIANCE_DATA *next;
    bool valid;
    bool pending;
    int cost;
    int bribe;
    int to_pay;
    int offer_duration;
    bool split_pay;
};

/* There needs to be a loner and outcast clan tracking so that personal rooms
 * are never lost, unless they completely leave the clan system (Or delete) */
struct clan_data {
    char *name;
    CLAN_DATA *next;
    int tribute;      // Total unspent
    int max_tribute;  // Total ever earned
    int hall_tribute; // Amount built into the hall
    int type;
    bool valid;
    int vnum_min;
    int vnum_max;
    int leaders;
    SPELL_FUN *clan_skill_1;
    SPELL_FUN *clan_skill_2;
    SPELL_FUN *clan_skill_3;
    CLAN_CHAR *members;
    PLAN_DATA *hall;
    int hall_index;
    int version;
    PLAN_DATA *planned;
    char *charter;   /* The public charter of the clan */
    char *rules;     /* The rules that only clan members may read */
    bool hall_mod;   /* Modified is used for backing up the hall */
    bool member_mod; /* Used for backing up the member list if it has changed */
    int default_clan; /* loner/outcast are default clans */
    MERIT_TRACKER *to_match;
    int initiation;
    time_t init_date;
    time_t creation;
    int enemy;
    char color[3];
    long
        hall_type; /* Can have special types for certain features being added */
    int awarded_tribute; /* Awards from imms, doesn't transfer if you merge clans */
    int kills;
    int assists;
    bool inactive;
    ALLIANCE_DATA *allies;
};

struct clan_char {
    CLAN_CHAR *next;
    char *name;
    int rank;
    time_t join_date;
    time_t last_login;
    time_t invited;
    bool valid;
    int merit;
    int banked_merit;  /* Merit in a loner's bank */
    int donated;       // Tribute added from this source
    CHAR_DATA *player; // Set if the character is online
    long flags; // Sanctions and permissions are here now -- can be set offline!
    CLAN_DATA *clan;
    ROOM_INDEX_DATA *personal;
    PLAN_DATA *pers_plan;
    CLAN_DATA *old_clan;
    char *messages;
    int old_donated;
    int rebel_timer;
    int primary_merit;
    int secondary_merit;
    int award_merit;
    MERIT_TRACKER *delay_merit;
    int lost_merit;
};

/*
 * Clan Stat types.
 */
struct cstat_data {
    CSTAT_DATA *next;
    sh_int clan;
    sh_int kills;
};

extern CLAN_DATA *clan_first;
extern int cfunds[MAX_CLAN];

void calculate_award_tribute(CLAN_DATA *clan);
void notify_clan(char *string, CLAN_DATA *clan);
bool notify_clan_leaders(char *string, CLAN_DATA *clan, bool offline);
bool notify_clan_char(char *string, CLAN_CHAR *target, bool offline);
bool is_clan_friendly(CHAR_DATA *first, CHAR_DATA *second);
void load_clans(void);
int calculate_bonus_merit(CHAR_DATA *ch, bool new_join);
void set_clan_skills(CHAR_DATA *ch);
bool clan_kill_type(CHAR_DATA *killer, CHAR_DATA *victim);
void remove_clan_member(CLAN_CHAR *cchar);
void add_clan_member(CLAN_DATA *clan, CHAR_DATA *ch, int rank);
CLAN_CHAR *find_char_clan(char *name);

/*
 * Clan flags for clan leader command "sanction"
 */
#define CLAN_NO_HALL (A)
#define CLAN_NO_REGEN (B)
#define CLAN_NO_HEALER (C)
#define CLAN_NO_STORE (D)
#define CLAN_NO_CHANNEL (E)
#define CLAN_NO_SKILL_1 (F)
#define CLAN_NO_SKILL_2 (G)
#define CLAN_NO_PORTALS (H)
#define CLAN_ALLOW_SANC (I)
#define CLAN_PAB (J)
#define CLAN_BEEN_ZEALOT (K)
/* Fine grain control over clan hall building permissions */
#define CLAN_CAN_BUILD                                                         \
    (L) /* Set if any other permissions are set, or to just allow viewing */
#define CLAN_CAN_CREATE (M) /* Can only edit a planned item they just created */
#define CLAN_CAN_EDIT (N)   /* Can edit or delete existing planned items */
#define CLAN_CAN_PLACE (O)  /* Can place a planned item */
#define CLAN_CAN_REMOVE (P) /* Can remove a placed item */
#define MAX_RANK 5
#define HALL_TYPE_NONE 0
#define HALL_TYPE_BASIC 1
#define HALL_TYPE_ADVANCED 2       /* These are flags */
#define BASE_BONUS_TRIBUTE 2000000 /* 20000 tribute */
#define CLAN_FILE_VERSION 2
#define CLAN_ENEMY_SMALL 1
#define CLAN_ENEMY_MEDIUM 2
#define CLAN_ENEMY_LARGE 3
#define CLAN_ENEMY_FIGHTER 4
#define CLAN_ENEMY_CASTER 5
#define CLAN_ENEMY_FLAGGED 6
#define CLAN_ENEMY_UNFLAGGED 7
#define CLAN_ENEMY_REMORTED 8
#define CLAN_ENEMY_UNREMORTED 9
#define CLAN_ENEMY_LAW 10
#define CLAN_ENEMY_FAITH 11
#define CLAN_ENEMY_GREED 12
#define CLAN_ENEMY_MALICE 13
#define CLAN_ENEMY_PEACE 14
#define CLAN_ENEMY_CHAOS 15
#define CLAN_ENEMY_GANG 16
#define CLAN_TYPE_GANG 0
#define CLAN_TYPE_LAW 1
#define CLAN_TYPE_FAITH 2
#define CLAN_TYPE_GREED 4
#define CLAN_TYPE_MALICE 8
#define CLAN_TYPE_PEACE 16
#define CLAN_TYPE_CHAOS 32
#define CLAN_LONER 1
#define CLAN_OUTCAST 2
#define GUARDIAN_ATTACK 1
#define GUARDIAN_ASSIST 2
#define GUARDIAN_FOLLOW 4
#define GUARDIAN_SNEAK 8
#define GUARDIAN_PEACE 16
#define GUARDIAN_SENTINEL 32
