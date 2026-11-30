#pragma once

#include "types.h"

void update_handler(void);
void gain_condition(CHAR_DATA *ch, int iCond, int value);
void gain_exp(CHAR_DATA *ch, long gain);
void advance_level(CHAR_DATA *ch);
bool spawn_rainbow(void);

#define PULSE_PER_SECOND 5
#define PULSE_VIOLENCE (3 * PULSE_PER_SECOND)
#define PULSE_MOBILE (4 * PULSE_PER_SECOND)
#define PULSE_MUSIC (6 * PULSE_PER_SECOND)
#define PULSE_DOT (6 * PULSE_PER_SECOND)
#define PULSE_TICK (40 * PULSE_PER_SECOND)
#define PULSE_AREA (120 * PULSE_PER_SECOND)
