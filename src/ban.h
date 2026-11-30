#pragma once

#include "bits.h"
#include "types.h"

#define BAN_SUFFIX A
#define BAN_PREFIX B
#define BAN_NEWBIES C
#define BAN_ALL D
#define BAN_PERMIT E
#define BAN_PERMANENT F

struct ban_data {
    BAN_DATA *next;
    bool valid;
    sh_int ban_flags;
    sh_int level;
    char *name;
};

bool check_ban(char *site, int type);
