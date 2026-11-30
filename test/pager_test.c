#include <gc.h>
#include <stdio.h>
#include "../src/types.h"
#include "../src/util.h"
#include "../src/character.h"
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../src/comm.h"
#include "../src/recycle.h"

void show_string(DESCRIPTOR_DATA *d, char *input);

static bool pager_reproduces_text(const char *text, int lines,
                                  bool check_boundary) {
    size_t length = strlen(text), used = 0;
    char *output = malloc(length + 1);
    if (!output) {
        return false;
    }
    DESCRIPTOR_DATA *d = new_descriptor();
    CHAR_DATA character = {0};
    character.lines = lines;
    character.desc = d;
    d->character = &character;
    d->outsize = 2048;
    d->outbuf = GC_MALLOC(d->outsize);
    d->fcommand = true;
    page_to_char(text, &character);
    bool ok = true;
    for (int page = 0; page < 1000; page++) {
        if (used + (size_t)d->outtop > length) {
            ok = false;
            break;
        }
        if (check_boundary && d->showstr_point && d->outtop &&
            (d->outbuf[d->outtop - 1] == '{' ||
             ((unsigned char)*d->showstr_point & 0xc0) == 0x80)) {
            ok = false;
            break;
        }
        memcpy(output + used, d->outbuf, d->outtop);
        used += d->outtop;
        d->outtop = 0;
        if (!d->showstr_point) {
            break;
        }
        show_string(d, "");
    }
    ok = ok && !d->showstr_point && used == length &&
         !memcmp(output, text, length);
    if (d->showstr_head) {
        GC_FREE(d->showstr_head);
    }
    d->showstr_head = NULL;
    free_descriptor(d);
    free(output);
    return ok;
}

void test_pager_long_line(void) {
    size_t length = 4 * MAX_STRING_LENGTH + 4000;
    char *text = malloc(length + 1);
    if (!text) {
        fail("pager preserves a line longer than its page buffer");
        return;
    }
    memset(text, 'x', length);
    text[length] = '\0';
    ok(pager_reproduces_text(text, 98, false),
       "pager preserves a line longer than its page buffer");
    free(text);
}

void test_pager_many_lines(void) {
    size_t length = 95 * 242 + 1;
    char *text = malloc(length + 1);
    if (!text) {
        fail("pager preserves many long lines with a large scroll setting");
        return;
    }
    for (int i = 0; i < 95; i++) {
        memset(text + i * 242, 'a' + i % 26, 240);
        text[i * 242 + 240] = '\n';
        text[i * 242 + 241] = '\r';
    }
    text[length - 1] = 'z';
    text[length] = '\0';
    ok(pager_reproduces_text(text, 98, false),
       "pager preserves many long lines with a large scroll setting");
    free(text);
}

void test_pager_trailing_spaces(void) {
    size_t length = 4 * MAX_STRING_LENGTH + 1000;
    char *text = malloc(length + 1);
    if (!text) {
        fail("pager preserves spaces after a full page");
        return;
    }
    memset(text, 'x', 4 * MAX_STRING_LENGTH - 1);
    memset(text + 4 * MAX_STRING_LENGTH - 1, ' ',
           length - (4 * MAX_STRING_LENGTH - 1));
    text[length] = '\0';
    ok(pager_reproduces_text(text, 98, false),
       "pager preserves spaces after a full page");
    free(text);
}

void test_pager_boundaries(void) {
    size_t length = 4 * MAX_STRING_LENGTH + 100;
    char *text = malloc(length + 1);
    if (!text) {
        fail("pager keeps color and UTF-8 sequences intact");
        return;
    }
    memset(text, 'x', length);
    text[4 * MAX_STRING_LENGTH - 2] = '{';
    text[4 * MAX_STRING_LENGTH - 1] = 'R';
    text[length] = '\0';
    bool color_ok = pager_reproduces_text(text, 98, true);
    text[4 * MAX_STRING_LENGTH - 2] = (char)0xc3;
    text[4 * MAX_STRING_LENGTH - 1] = (char)0xa9;
    bool utf8_ok = pager_reproduces_text(text, 98, true);
    ok(color_ok && utf8_ok, "pager keeps color and UTF-8 sequences intact");
    free(text);
}

void test_pager_line_limit(void) {
    ok(pager_reproduces_text("first\n\rsecond\n\rthird", 2, false),
       "pager preserves text across its normal line limit");
}

void test_pager_cancel(void) {
    DESCRIPTOR_DATA *d = new_descriptor();
    CHAR_DATA character = {0};
    character.lines = 1;
    character.desc = d;
    d->character = &character;
    d->outsize = 2048;
    d->outbuf = GC_MALLOC(d->outsize);
    d->fcommand = true;
    page_to_char("first\n\rsecond", &character);
    show_string(d, "q");
    ok(!d->showstr_head && !d->showstr_point,
       "pager cancellation releases the remaining text");
    free_descriptor(d);
}

void test_pager_output_overflow_closes_descriptor(void) {
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0) {
        if (!freopen("/dev/null", "w", stderr)) {
            _exit(3);
        }
        alarm(5);
        int sockets[2];
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) != 0) {
            _exit(2);
        }
        DESCRIPTOR_DATA *d = new_descriptor();
        CHAR_DATA character = {0};
        character.lines = 98;
        character.desc = d;
        d->descriptor = sockets[0];
        d->outsize = 32768;
        d->outbuf = GC_MALLOC(d->outsize);
        d->outbuf[0] = '\0';
        d->outtop = 32760;
        d->fcommand = true;
        descriptor_list = d;
        char text[4 * MAX_STRING_LENGTH + 100];
        memset(text, 'x', sizeof(text) - 1);
        text[sizeof(text) - 1] = '\0';
        page_to_char(text, &character);
        bool closed = !IS_VALID(d) && !d->showstr_head && !descriptor_list;
        close(sockets[1]);
        _exit(closed ? 0 : 1);
    }
    int status = 0;
    ok(pid > 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status) &&
           WEXITSTATUS(status) == 0,
       "pager safely handles a descriptor closed by output overflow");
}

void run_pager_tests(void) {
    test_pager_long_line();
    test_pager_many_lines();
    test_pager_trailing_spaces();
    test_pager_boundaries();
    test_pager_line_limit();
    test_pager_cancel();
    test_pager_output_overflow_closes_descriptor();
}
