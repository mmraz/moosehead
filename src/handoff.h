#pragma once

#include "types.h"

/* Called from the game loop while the world lock is held. */
void handoff_client_address(DESCRIPTOR_DATA *d);
bool handoff_poll(const char *player_directory);
bool handoff_restore(DESCRIPTOR_DATA *d, const char *token);
