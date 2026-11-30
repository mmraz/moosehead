#pragma once

#include "bits.h"

#include "types.h"

/*
 * An affect.
 */
struct affect_data {
    AFFECT_DATA *next;
    bool valid;
    sh_int where;
    sh_int type;
    sh_int level;
    sh_int duration;
    sh_int location;
    sh_int modifier;
    long bitvector;
    long caster_id;
};

/* where definitions */
#define TO_AFFECTS 0
#define TO_OBJECT 1
#define TO_IMMUNE 2
#define TO_RESIST 3
#define TO_VULN 4
#define TO_WEAPON 5
#define DAMAGE_OVER_TIME 6
#define TO_AFFECTS_EXT 7

/*
 * Bits for 'affected_by_ext'.
 */
#define AFF_EXT_BLOODY (A)
#define AFF_EXT_ANNOINTMENT (B)
#define AFF_EXT_SHADED (N)

/*
 * Bits for 'affected_by'.
 * Used in #MOBILES.
 */
#define AFF_BLIND (A)
#define AFF_INVISIBLE (B)
#define AFF_DETECT_EVIL (C)
#define AFF_DETECT_GOOD (C)
#define AFF_DETECT_ALIGN (C)
#define AFF_DETECT_INVIS (D)
#define AFF_DETECT_MAGIC (E)
#define AFF_DETECT_HIDDEN (F)
#define AFF_FAERIE_FOG (G)
#define AFF_SANCTUARY (H)
#define AFF_FAERIE_FIRE (I)
#define AFF_INFRARED (J)
#define AFF_CURSE (K)
#define AFF_MORPH (L)
#define AFF_POISON (M)
#define AFF_PROTECT_EVIL (N)
#define AFF_PROTECT_GOOD (O)
#define AFF_SNEAK (P)
#define AFF_HIDE (Q)
#define AFF_SLEEP (R)
#define AFF_CHARM (S)
#define AFF_FLYING (T)
#define AFF_PASS_DOOR (U)
#define AFF_HASTE (V)
#define AFF_CALM (W)
#define AFF_PLAGUE (X)
#define AFF_WEAKEN (Y)
#define AFF_WEAPONRY (Z)
#define AFF_BERSERK (aa)
#define AFF_SWIM (bb)
#define AFF_REGENERATION (cc)
#define AFF_SLOW (dd)
#define AFF_WITHSTAND_DEATH (ee)

// Bits for room affects (Don't save over reboot)
#define RAFF_NATURE (A)
#define RAFF_SHADED (B)

/*
 * Apply types (for affects).
 * Used in #OBJECTS.
 */
#define APPLY_NONE 0
#define APPLY_STR 1
#define APPLY_DEX 2
#define APPLY_INT 3
#define APPLY_WIS 4
#define APPLY_CON 5
#define APPLY_SEX 6
#define APPLY_CLASS 7
#define APPLY_LEVEL 8
#define APPLY_AGE 9
#define APPLY_HEIGHT 10
#define APPLY_WEIGHT 11
#define APPLY_MANA 12
#define APPLY_HIT 13
#define APPLY_MOVE 14
#define APPLY_GOLD 15
#define APPLY_EXP 16
#define APPLY_AC 17
#define APPLY_HITROLL 18
#define APPLY_DAMROLL 19
#define APPLY_SAVES 20
#define APPLY_SAVING_PARA 20
#define APPLY_SAVING_ROD 21
#define APPLY_SAVING_PETRI 22
#define APPLY_SAVING_BREATH 23
#define APPLY_SAVING_SPELL 24
#define APPLY_SPELL_AFFECT 25
#define APPLY_SIZE 26
#define APPLY_REFLEX_SAVE 27
#define APPLY_FORTITUDE_SAVE 28
#define APPLY_WILLPOWER_SAVE 29
#define APPLY_AGT 30
#define APPLY_END 31
#define APPLY_SOC 32
#define APPLY_PRIMARY 0
#define APPLY_SECONDARY 1
#define APPLY_BOTH 2
