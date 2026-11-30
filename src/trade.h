#pragma once

#include "types.h"

/*
 * Trade information for MudTrader 1.0
 */
struct trade_data {
    TRADE_DATA *next;
    bool valid;
    CHAR_DATA *trader[2];
    OBJ_DATA *items[2];
    int gold[2];
    int silver[2];
    bool approved[2];
};
