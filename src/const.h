#pragma once

#include "types.h"

/**
 ** HERBALIST KIT
 **
 ** Herbs have a frequency and source terrain type.
 ** Frequencies are COMMON, UNCOMMON, and RARE.
 ** Terrains where herbs can be gathered are
 ** plains, mountains, hills, desert, and forest.
 ** They also have an addiction rating, 0 being non
 ** addictive, 100 being super-addictive.
 **/

#define FREQ_COMMON 0
#define FREQ_UNCOMMON 1
#define FREQ_RARE 2

struct herb_type {
    char *name;
    int vnum;
    int terrain;
    int frequency;
    int addiction;
};

struct improve_type {
    sh_int cost;
};

struct str_app_type {
    sh_int tohit;
    sh_int todam;
    sh_int carry;
    sh_int wield;
};

struct int_app_type {
    sh_int learn;
};

struct wis_app_type {
    sh_int practice;
};

struct dex_app_type {
    sh_int defensive;
};

struct con_app_type {
    sh_int hitp;
    sh_int shock;
};

struct agt_app_type {
    sh_int reflexive;
};

struct end_app_type {
    sh_int stamina;
};

struct soc_app_type {
    sh_int influence;
};

struct class_type {
    char *name;              /* the full name of the class */
    char who_name[4];        /* Three-letter name for 'who'  */
    sh_int attr_prime;       /* Prime attribute              */
    sh_int attr_second;      /* Secondary attribute 		*/
    sh_int weapon;           /* First weapon                 */
    sh_int guild[MAX_GUILD]; /* Vnum of guild rooms          */
    sh_int skill_adept;      /* Maximum skill level          */
    sh_int thac0_00;         /* Thac0 for level  0           */
    sh_int thac0_32;         /* Thac0 for level 32           */
    sh_int dam_mod;          /* Damage modifier              */
    sh_int hp_min;           /* Min hp gained on leveling    */
    sh_int hp_max;           /* Max hp gained on leveling    */
    sh_int fMana;            /* Class gains mana on level    */
    bool reclass;            /* Class only second time around*/
    sh_int allowed[2];       /* Permitted classes 		*/
    char *base_group;        /* base skills gained           */
    char *default_group;     /* default skills gained        */
};

struct deity_type {
    char *name;
    char *pname;
    char *gifts[MAX_GIFT];
    sh_int align;
    bool clan;
};

struct item_type {
    int type;
    char *name;
};

struct material_type {
    char *name;
    sh_int toughness;
    long flags;
};

struct weapon_type {
    char *name;
    sh_int vnum;
    sh_int type;
    sh_int *gsn;
};

struct wiznet_type {
    char *name;
    long flag;
    int level;
};

struct pnet_type {
    char *name;
    long flag;
    int level;
};

struct attack_type {
    char *name; /* name */
    char *noun; /* message */
    int damage; /* damage class */
};

struct race_type {
    char *name;   /* call name of the race */
    bool pc_race; /* can be chosen by pcs */
    long act;     /* act bits for the race */
    long aff;     /* aff bits for the race */
    long off;     /* off bits for the race */
    long imm;     /* imm bits for the race */
    long res;     /* res bits for the race */
    long vuln;    /* vuln bits for the race */
    long form;    /* default form flag for the race */
    long parts;   /* default parts for the race */
};

struct pc_race_type /* additional data for pc races */
{
    char *name; /* MUST be in race_type */
    char who_name[7];
    sh_int points;                /* cost in points of the race */
    sh_int starting_hmv[3];       /* starting Hp Mana moVe */
    sh_int class_mult[MAX_CLASS]; /* exp multiplier for class, * 100 */
    char *skills[5];              /* bonus skills for the race */
    sh_int stats[MAX_STATS];      /* starting stats */
    sh_int max_stats[MAX_STATS];  /* maximum stats */
    sh_int size;                  /* aff bits for the race */
};

struct liq_type {
    char *liq_name;
    char *liq_color;
    sh_int liq_affect[5];
};

struct kit_type {
    char *name;
    sh_int cost;
    int min_stat[MAX_STATS];
    bool class[MAX_CLASS];
    bool race[MAX_PC_RACE];
    bool sex[3];
    long flags;
    char *skills[5];
};

/* Hall pricing */

struct hall_pricing {
    sh_int point_cost;
    sh_int egg_cost;
    sh_int value;
};

extern const struct hall_pricing price_table[];
extern const struct str_app_type str_app[26];
extern const struct int_app_type int_app[26];
extern const struct wis_app_type wis_app[26];
extern const struct dex_app_type dex_app[26];
extern const struct con_app_type con_app[26];
extern const struct agt_app_type agt_app[26];
extern const struct end_app_type end_app[26];
extern const struct soc_app_type soc_app[26];

extern const struct improve_type improve_table[];
extern const struct kit_type kit_table[];
extern const struct class_type class_table[MAX_CLASS];
extern const struct deity_type deity_table[];
extern const struct weapon_type weapon_table[];
extern const struct item_type item_table[];
extern const struct wiznet_type wiznet_table[];
extern const struct pnet_type pnet_table[];
extern const struct attack_type attack_table[];
extern const struct race_type race_table[];
extern const struct pc_race_type pc_race_table[];
extern const struct material_type material_table[];
extern const struct liq_type liq_table[];

#define VNUM_HERB_SILK 0
#define VNUM_HERB_COWSLIP 0
#define VNUM_HERB_HENBANE 0
#define VNUM_HERB_MOSS 0
#define VNUM_HERB_MANTLE 0
#define VNUM_HERB_NETTLE 0
#define VNUM_HERB_CLARY 0
#define VNUM_HERB_VALLEY 0
#define VNUM_HERB_MANDRAKE 0
#define VNUM_HERB_MOUNTAIN 0
#define VNUM_HERB_LEEK 0
#define VNUM_HERB_FLAX 0
#define VNUM_HERB_NEEDLE 0
#define VNUM_HERB_JOSHUA 0
#define VNUM_HERB_NIGHTSHADE 0
