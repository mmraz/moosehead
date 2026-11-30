#pragma once

#include "types.h"

#include <stdio.h>

bool save_char_obj(CHAR_DATA *ch);
bool load_char_obj(DESCRIPTOR_DATA *d, char *name);
void save_pits(void);
bool save_pits_for_handoff(const char *player_directory);
void load_pits(void);

/* Commit a completely written temporary player file. */
bool commit_player_save(FILE *fp, const char *temporary,
                        const char *destination);
