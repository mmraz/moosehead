#include <stdlib.h>
#include "../src/help.h"
#include "../src/db.h"
#include <string.h>
#include <yuarel.h>

char *help_endpoint(struct yuarel url);

void test_http_hides_draft_help() {
    HELP_DATA help = {
        .level = 1, .status = HELP_STAT_DRAFT, .text = "hidden draft"};
    HELP_TRACKER tracker = {.keyword = "hidden", .help = &help};
    HELP_TRACKER *previous = help_tracks[0];
    char query[] = "query=hidden";
    struct yuarel url = {.query = query};
    help_tracks[0] = &tracker;
    char *response = help_endpoint(url);
    ok(strstr(response, "hidden draft") == NULL,
       "HTTP help does not disclose draft entries");
    free(response);
    help_tracks[0] = previous;
}

void test_http_shows_published_help() {
    HELP_DATA help = {
        .level = 1, .status = HELP_STAT_FINAL, .text = "published help"};
    HELP_TRACKER tracker = {.keyword = "visible", .help = &help};
    HELP_TRACKER *previous = help_tracks[0];
    char query[] = "query=visible";
    struct yuarel url = {.query = query};
    help_tracks[0] = &tracker;
    char *response = help_endpoint(url);
    ok(strstr(response, "published help") != NULL,
       "HTTP help returns published entries");
    free(response);
    help_tracks[0] = previous;
}

void run_http_visibility_tests() {
    test_http_hides_draft_help();
    test_http_shows_published_help();
}
