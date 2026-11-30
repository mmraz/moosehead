#pragma once

#include "types.h"

void do_deity_msg(char *msg, CHAR_DATA *ch);
bool is_aligned(CHAR_DATA *ch);
void log_deity_favor(CHAR_DATA *ch, CHAR_DATA *alt, int type);
int deity_favor_message(CHAR_DATA *ch, CHAR_DATA *victim, int xp);
int deity_trial_kill(CHAR_DATA *ch, CHAR_DATA *victim, int xp);

#define MAX_DEITY 11
#define ALIGN_NONE 0
#define ALIGN_EVIL 1
#define ALIGN_NEUTRAL 2
#define ALIGN_GOOD 3
#define FAVOR_RARITY 4
#define DEITY_FAVOR_ACTIVATE 0
#define DEITY_TRIAL_ACTIVATE 1
#define DEITY_TRIAL_SUCCESS 2
#define DEITY_TRIAL_FAIL_DEATH 3
#define DEITY_TRIAL_FAIL_TIMER 4
#define DEITY_TRIAL_FAIL_PK 5
#define DEITY_TRIAL_FAIL_QUIT 6
#define DEITY_TRIAL_FAIL_ABANDON 7
#define DEITY_TRIAL_FAIL_REQS 8
