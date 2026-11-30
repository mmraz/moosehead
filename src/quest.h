#pragma once

#include "types.h"

/* Quest defines.  Not all quest functions use all defines. */
#define QSTEP_MOVE 1
#define QSTEP_WIN 2
#define QSTEP_DRAW 3
#define QSTEP_LOSE 4
#define QSTEP_QUIT 5
#define QSTEP_NPC_DEAD 6

// Tasks are negative values but use the quest handler - DO NOT STORE IN quest_wins !!!
#define TASK_POISON_EATER -1
#define TASK_RAINBOW -2
#define TASK_CLAN_GUARDIAN -3

// Quests, increment QUEST_COUNT as more are added
#define QUEST_MIME 0
#define QUEST_BOUNTY_KILL 1
#define QUEST_BOUNTY_CLAIM 2
#define QUEST_UNKNOWN                                                          \
    QUEST_COUNT // Yes, this changes - it just means we don't know which quest it is
