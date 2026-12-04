/***************************************************************************
 *  Original Diku Mud copyright (C) 1990, 1991 by Sebastian Hammer,        *
 *  Michael Seifert, Hans Henrik St{rfeldt, Tom Madsen, and Katja Nyboe.   *
 *                                                                         *
 *  Merc Diku Mud improvments copyright (C) 1992, 1993 by Michael          *
 *  Chastain, Michael Quan, and Mitchell Tse.                              *
 *                                                                         *
 *  In order to use any part of this Merc Diku Mud, you must comply with   *
 *  both the original Diku license in 'license.doc' as well the Merc       *
 *  license in 'license.txt'.  In particular, you may not remove either of *
 *  these copyright notices.                                               *
 *                                                                         *
 *  Much time and thought has gone into this software and you are          *
 *  benefitting.  We hope that you share your changes too.  What goes      *
 *  around, comes around.                                                  *
 ***************************************************************************/

#define _GNU_SOURCE

#include <gc.h>
#include <stdint.h>
#include <strings.h>
#include <string.h>

#include "types.h"
#include "util.h"
#include "db.h"
#include "recycle.h"
#include "string_util.h"

/* The database owns the shared, read-only string arena. */
extern char *string_space;
extern char *top_string;

static bool shared_string(const char *str) {
    return string_space != NULL && (uintptr_t)str >= (uintptr_t)string_space &&
           (uintptr_t)str < (uintptr_t)top_string;
}

char *str_dup(const char *str) {
    if (str == NULL || str[0] == '\0') {
        return str_empty;
    }
    if (shared_string(str)) {
        return (char *)str;
    }
    return GC_STRDUP(str);
}

void str_free(char *str) {
    if (str == NULL || str == str_empty || shared_string(str)) {
        return;
    }
    GC_FREE(str);
}

void str_to_lower(char *str) {
    for (int i = 0; str[i]; i++) {
        str[i] = LOWER(str[i]);
    }
}

/*
 * Compare strings, case insensitive.
 * Return true if the strings match; null arguments do not match.
 */
bool str_cmp(const char *astr, const char *bstr) {
    if (astr == NULL) {
        bug("Str_cmp: null astr.", 0);
        return false;
    }

    if (bstr == NULL) {
        bug("Str_cmp: null bstr.", 0);
        return false;
    }

    return strcasecmp(astr, bstr) == 0;
}

/* Return true if astr is a case-insensitive prefix of bstr. */
bool str_prefix(const char *astr, const char *bstr) {
    if (astr == NULL) {
        bug("Strn_cmp: null astr.", 0);
        return false;
    }

    if (bstr == NULL) {
        bug("Strn_cmp: null bstr.", 0);
        return false;
    }

    return strncasecmp(astr, bstr, strlen(astr)) == 0;
}

/* Return true if astr occurs in bstr, ignoring case. */
bool str_infix(const char *astr, const char *bstr) {
    return strcasestr(bstr, astr) != NULL;
}

/* Return true if astr is a case-insensitive suffix of bstr. */
bool str_suffix(const char *astr, const char *bstr) {
    size_t astr_len = strlen(astr);
    size_t bstr_len = strlen(bstr);

    return astr_len <= bstr_len &&
           strcasecmp(astr, bstr + bstr_len - astr_len) == 0;
}

/*
 * Returns an initial-capped string.
 */
char *capitalize(const char *str) {
    static char strcap[MAX_STRING_LENGTH];
    size_t i;

    for (i = 0; i < sizeof(strcap) - 1 && str[i] != '\0'; i++) {
        strcap[i] = LOWER(str[i]);
    }
    strcap[i] = '\0';
    strcap[0] = UPPER(strcap[0]);
    return strcap;
}