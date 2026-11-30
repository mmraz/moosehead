#pragma once

#include "bits.h"

#include "types.h"

struct skill_type {
    char *name;                    /* Name of skill                */
    sh_int skill_level[MAX_CLASS]; /* Level needed by class        */
    sh_int rating[MAX_CLASS];      /* How hard it is to learn      */
    SPELL_FUN *spell_fun;          /* Spell pointer (for spells)   */
    sh_int target;                 /* Legal targets                */
    sh_int minimum_position;       /* Position for caster / user   */
    sh_int *pgsn;                  /* Pointer to associated gsn    */
    sh_int slot;                   /* Slot for #OBJECT loading     */
    sh_int min_mana;               /* Minimum mana used            */
    sh_int beats;                  /* Waiting time after use       */
    char *noun_damage;             /* Damage message               */
    char *msg_off;                 /* Wear off message             */
    char *msg_obj;                 /* Wear off message for obects  */
    long bitvector;                /* For the Bit Vectors          */
    double flags;                  /* Affect flags */
};

extern const struct skill_type skill_table[MAX_SKILL];

struct group_type {
    char *name;
    sh_int rating[MAX_CLASS];
    char *spells[MAX_IN_GROUP];
};

extern const struct group_type group_table[MAX_GROUP];

/*
 * These are skill_lookup return values for common skills and spells.
 */

extern sh_int gsn_light_blast;
extern sh_int gsn_shaded_room;
extern sh_int gsn_sunburst;
extern sh_int gsn_arcantic_lethargy;
extern sh_int gsn_arcantic_alacrity;
extern sh_int gsn_clarity;
extern sh_int gsn_spirit_of_boar;
extern sh_int gsn_midnight_cloak;
extern sh_int gsn_shield_of_thorns;
extern sh_int gsn_shield_of_brambles;
extern sh_int gsn_shield_of_spikes;
extern sh_int gsn_shield_of_blades;
extern sh_int gsn_herbalism;
extern sh_int gsn_spirit_of_bear;
extern sh_int gsn_spirit_of_cat;
extern sh_int gsn_spirit_of_owl;
extern sh_int gsn_spirit_of_wolf;
extern sh_int gsn_symbol_1;
extern sh_int gsn_symbol_2;
extern sh_int gsn_symbol_3;
extern sh_int gsn_symbol_4;
extern sh_int gsn_shield_of_faith;
extern sh_int gsn_stone_skin;
extern sh_int gsn_hamstring;
extern sh_int gsn_acclimate;
extern sh_int gsn_enhanced_critical;
extern sh_int gsn_cleave;
extern sh_int gsn_connive;
extern sh_int gsn_bludgeon;
extern sh_int gsn_steel_skin;
extern sh_int gsn_diamond_skin;
extern sh_int gsn_adamantite_skin;
extern sh_int gsn_alchemy;
extern sh_int gsn_convert;
extern sh_int gsn_annointment;
extern sh_int gsn_guardian;
extern sh_int gsn_hemorrhage;
extern sh_int gsn_aura_of_valor;
extern sh_int gsn_riding;
extern sh_int gsn_rage;
extern sh_int gsn_bladesong;
extern sh_int gsn_cutpurse;
extern sh_int gsn_espionage;
extern sh_int gsn_dust_storm;
extern sh_int gsn_holy_chant;
extern sh_int gsn_ninjitsu;
extern sh_int gsn_kurijitsu;
extern sh_int gsn_imbue;
extern sh_int gsn_endurance;
extern sh_int gsn_barbarian_rage;
extern sh_int gsn_forget;
extern sh_int gsn_enervation;
extern sh_int gsn_fumble;
extern sh_int gsn_honor_guard;
extern sh_int gsn_focus;
extern sh_int gsn_blur;
extern sh_int gsn_spellcraft;
extern sh_int gsn_garotte;
extern sh_int gsn_grab;
extern sh_int gsn_sacred_guardian;
extern sh_int gsn_dual_wield;
extern sh_int gsn_infiltrate;
extern sh_int gsn_tumbling;
extern sh_int gsn_dae_tok;
extern sh_int gsn_infuse;
extern sh_int gsn_endow;
extern sh_int gsn_backstab;
extern sh_int gsn_dodge;
extern sh_int gsn_envenom;
extern sh_int gsn_hide;
extern sh_int gsn_peek;
extern sh_int gsn_pick_lock;
extern sh_int gsn_sneak;
extern sh_int gsn_scan;
extern sh_int gsn_snatch;
extern sh_int gsn_slice;
extern sh_int gsn_steal;
extern sh_int gsn_bump;
extern sh_int gsn_trap;
/* Line below added 29AUG00 by Boogums */
extern sh_int gsn_kcharge;
extern sh_int gsn_sharpen;
extern sh_int gsn_scribe;
extern sh_int gsn_wall_fire;
extern sh_int gsn_wall_ice;
extern sh_int gsn_hydrophilia;

extern sh_int gsn_disarm;
extern sh_int gsn_enhanced_damage;
extern sh_int gsn_kick;
extern sh_int gsn_parry;
extern sh_int gsn_rescue;
extern sh_int gsn_second_attack;
extern sh_int gsn_third_attack;
extern sh_int gsn_fourth_attack;

extern sh_int gsn_blindness;
extern sh_int gsn_charm_person;
extern sh_int gsn_curse;
extern sh_int gsn_invis;
extern sh_int gsn_mass_invis;
extern sh_int gsn_plague;
extern sh_int gsn_poison;
extern sh_int gsn_sleep;
extern sh_int gsn_sanctuary;
extern sh_int gsn_withstand_death;

/* new gsns */
extern sh_int gsn_axe;
extern sh_int gsn_dagger;
extern sh_int gsn_flail;
extern sh_int gsn_mace;
extern sh_int gsn_polearm;
extern sh_int gsn_shield_block;
extern sh_int gsn_spear;
extern sh_int gsn_sword;
extern sh_int gsn_whip;

extern sh_int gsn_bash;
extern sh_int gsn_berserk;
extern sh_int gsn_bite;
extern sh_int gsn_bleed;
extern sh_int gsn_breathe;
extern sh_int gsn_dirt;
extern sh_int gsn_fear;
extern sh_int gsn_hand_to_hand;
extern sh_int gsn_hex;
extern sh_int gsn_trip;

extern sh_int gsn_fast_healing;
extern sh_int gsn_haggle;
extern sh_int gsn_lore;
extern sh_int gsn_meditation;
extern sh_int gsn_morph;
extern sh_int gsn_communion;
extern sh_int gsn_nethermancy;
extern sh_int gsn_nether_shield;
extern sh_int gsn_fade;
extern sh_int gsn_cuffs_of_justice;
extern sh_int gsn_spell_restrain;
extern sh_int gsn_magic_resistance;
extern sh_int gsn_vision;

extern sh_int gsn_scrolls;
extern sh_int gsn_staves;
extern sh_int gsn_wands;
extern sh_int gsn_swim;
extern sh_int gsn_recall;
extern sh_int gsn_chi;
extern sh_int gsn_throw;
extern sh_int gsn_kailindo;
extern sh_int gsn_weave_resistance;
extern sh_int gsn_insanity;
extern sh_int gsn_vorpal;
extern sh_int gsn_wound_transfer;
extern sh_int gsn_protect_neutral;
extern sh_int gsn_water_breathing;
extern sh_int gsn_stonefist;
extern sh_int gsn_earthbind;
extern sh_int gsn_irradiate;
extern sh_int gsn_asphyxiate;
extern sh_int gsn_confusion;
extern sh_int gsn_cone_of_silence;
extern sh_int gsn_blade_barrier;

void do_skills(CHAR_DATA *ch, char *argument);
void do_groups(CHAR_DATA *ch, char *argument);
int skill_level(CHAR_DATA *ch, int sn);
bool parse_gen_groups(CHAR_DATA *ch, char *argument);
void list_group_costs(CHAR_DATA *ch);
void list_group_known(CHAR_DATA *ch);
int exp_per_level(CHAR_DATA *ch, int points);
void check_improve(CHAR_DATA *ch, int sn, bool success, int multiplier);
int group_lookup(const char *name);
void gn_add(CHAR_DATA *ch, int gn);
void gn_remove(CHAR_DATA *ch, int gn);
void group_add(CHAR_DATA *ch, const char *name, bool deduct);
void group_remove(CHAR_DATA *ch, const char *name);

#define SS_SCRIBE (A)
#define SS_OUT_OF_ROOM (B)
#define SS_WAND (C)
#define SS_STAFF (D)
#define TRAP_SNARE 0
#define TRAP_ALARM 1
#define TRAP_CLAW 2
#define TAR_IGNORE 0
#define TAR_CHAR_OFFENSIVE 1
#define TAR_CHAR_DEFENSIVE 2
#define TAR_CHAR_SELF 3
#define TAR_OBJ_INV 4
#define TAR_OBJ_CHAR_DEF 5
#define TAR_OBJ_CHAR_OFF 6
#define TARGET_CHAR 0
#define TARGET_OBJ 1
#define TARGET_ROOM 2
#define TARGET_NONE 3
