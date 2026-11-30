#pragma once

#include "bits.h"

// These are referenced in this order (Including some logic/math) so if any
// are added be sure to fix/update as needed
#define BOUNTY_MOB_NAME 1
#define BOUNTY_ROOM_NAME 2
#define BOUNTY_ITEM_NAME 3
#define BOUNTY_MOB_DESC 4
#define BOUNTY_ROOM_DESC 5
#define BOUNTY_ITEM_DESC 6

#define BOUNTY_AWARD_STONE 1
#define BOUNTY_AWARD_UPGRADED 2
#define BOUNTY_AWARD_HARD 4
#define BOUNTY_AWARD_DOWNGRADED 8

// Difficulty descriptions for mob bounties
#define BOUNTY_EASY 1
#define BOUNTY_MEDIUM 2
#define BOUNTY_HARD 3
#define BOUNTY_VERYHARD 4
#define BOUNTY_INSANE 5
#define MAX_BOUNTY_LEVEL 5
