#pragma once

#include "types.h"

void release_clan_guardian(CHAR_DATA *guardian);
void action_wraithform(CHAR_DATA *victim, char *arg);
void do_morph(CHAR_DATA *ch, char *argument);
void do_shapemorph(CHAR_DATA *ch, char *argument);
void do_shapeshift(CHAR_DATA *ch, char *argument);
void shapeshift_remove(CHAR_DATA *ch);
void blow_orb(CHAR_DATA *victim, int sn);
