#pragma once

#include <time.h>
#include "types.h"

// New help code
#define HELP_STAT_LEGACY 1
#define HELP_STAT_DRAFT 2
#define HELP_STAT_REVIEW 4
#define HELP_STAT_FINAL 8
#define HELP_STAT_BASICS 15 // For use before saving to strip out temp OLC flags
// Gap for use in future saved stats if needed
#define HELP_STAT_MODIFIED 64
#define HELP_STAT_EDITING 128
#define HELP_STAT_EXTRAS 192 // The ones not included in HELP_STAT_BASICS

/*
 * Help table types.
 */
struct help_data {
    HELP_DATA *next;
    sh_int level;
    char *keyword;
    char *text;
    char *related;
    int status;
    time_t modified;
    char *editor;
};

struct help_tracker {
    char *keyword;
    HELP_DATA *help;
    HELP_TRACKER *prev, *next;
};
