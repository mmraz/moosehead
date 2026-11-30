#pragma once

#include "types.h"

struct dns_data {
    DNS_DATA *next;
    bool valid;
    char *name;
};

extern char dns_buf[];

#include <stdio.h>

void load_dns_file(FILE *fp);

void dns_site(CHAR_DATA *ch, char *argument);
