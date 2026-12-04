#include <string.h>
#include "../src/types.h"
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/wait.h>
#include <signal.h>
#include <gc.h>

#include "../src/db.h"
#include "../src/recycle.h"

extern char *string_space;
extern char *top_string;

void test_str_dup_hello_world() {
    ok(strcmp("hello world", str_dup("hello world")) == 0,
       "str_dup returns an identical string");
}

void test_str_dup_empty() {
    ok(strcmp("", str_dup("")) == 0, "str_dup works with empty strings");
}

static void test_str_dup_null_and_empty_share_empty_string(void) {
    ok(str_dup(NULL) == str_empty && str_dup("") == str_empty,
       "str_dup returns the shared empty string for null and empty input");
}

static void test_str_dup_allocates_independent_string(void) {
    char source[] = "hello";
    char *copy = str_dup(source);
    source[0] = 'j';
    ok(strcmp(copy, "hello") == 0,
       "str_dup copies strings outside the shared arena");
    str_free(copy);
}

static void test_str_dup_preserves_shared_string(void) {
    static char arena[] = "shared string";
    char *old_space = string_space;
    char *old_top = top_string;
    string_space = arena;
    top_string = arena + sizeof(arena);
    char *result = str_dup(arena);
    ok(result == arena, "str_dup reuses strings in the shared arena");
    str_free(result);
    string_space = old_space;
    top_string = old_top;
}

static void test_str_free_leaves_shared_strings_intact(void) {
    static char arena[] = "shared string";
    char *old_space = string_space;
    char *old_top = top_string;
    string_space = arena;
    top_string = arena + sizeof(arena);
    str_free(arena);
    str_free(str_empty);
    str_free(NULL);
    ok(strcmp(arena, "shared string") == 0,
       "str_free leaves shared and empty strings intact");
    string_space = old_space;
    top_string = old_top;
}

void test_rename_area_restores_absolute_backup() {
    char dir[] = "/tmp/mhs-area-XXXXXX";
    char area[256], backup[256], old[256];
    char contents[16] = {0};
    if (!mkdtemp(dir)) {
        fail("create area recovery fixture");
        return;
    }
    snprintf(area, sizeof(area), "%s/test.are", dir);
    snprintf(backup, sizeof(backup), "%s/test.bak", dir);
    snprintf(old, sizeof(old), "%s/test.old", dir);
    FILE *fp = fopen(area, "w");
    fputs("broken", fp);
    fclose(fp);
    fp = fopen(backup, "w");
    fputs("backup", fp);
    fclose(fp);
    rename_area(area);
    fp = fopen(area, "r");
    if (fp) {
        if (!fgets(contents, sizeof(contents), fp))
            contents[0] = '\0';
        fclose(fp);
    }
    ok(strcmp(contents, "backup") == 0,
       "area recovery restores its backup using an absolute path");
    unlink(area);
    unlink(backup);
    unlink(old);
    rmdir(dir);
}

extern char *string_space;
extern char *top_string;

/* Isolate fatal reader errors so they cannot terminate or pollute the test run. */
static bool reader_case(bool eol, int scenario, int expected_status) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid == -1)
        return false;
    if (pid == 0) {
        if (!freopen("/dev/null", "w", stdout) ||
            !freopen("/dev/null", "w", stderr))
            _exit(2);
        alarm(5);
        const size_t capacity = 4500000;
        string_space = GC_MALLOC(capacity);
        if (!string_space)
            _exit(2);
        top_string =
            string_space +
            (scenario == 2 ? capacity - MAX_STRING_LENGTH - sizeof(char *) : 0);
        fBootDb = false;
        FILE *fp = tmpfile();
        if (!fp)
            _exit(2);
        if (scenario == 1)
            fputs("unterminated", fp);
        if (scenario == 2) {
            for (int i = 0; i < MAX_STRING_LENGTH + 2; i++)
                fputc('a', fp);
            fputs(eol ? "\n" : "~", fp);
        }
        if (scenario == 3)
            fputs(eol ? "h\303\251\n" : "h\303\251~", fp);
        rewind(fp);
        char *result = eol ? fread_string_eol(fp) : fread_string(fp);
        int result_status =
            scenario == 3 && result && strcmp(result, "h\303\251") == 0 ? 0 : 2;
        fclose(fp);
        _exit(result_status);
    }
    int status;
    if (waitpid(pid, &status, 0) != pid)
        return false;
    return WIFEXITED(status) && WEXITSTATUS(status) == expected_status;
}

void test_fread_string_empty_eof(void) {
    ok(reader_case(false, 0, 1), "fread_string rejects EOF before a string");
}
void test_fread_string_truncated(void) {
    ok(reader_case(false, 1, 1), "fread_string rejects an unterminated string");
}
void test_fread_string_bounds(void) {
    ok(reader_case(false, 2, 1),
       "fread_string rejects input that exceeds string space");
}
void test_fread_string_unicode(void) {
    ok(reader_case(false, 3, 0), "fread_string preserves non-ASCII bytes");
}
void test_fread_string_eol_empty_eof(void) {
    ok(reader_case(true, 0, 1), "fread_string_eol rejects EOF before a string");
}
void test_fread_string_eol_truncated(void) {
    ok(reader_case(true, 1, 1),
       "fread_string_eol rejects an unterminated line");
}
void test_fread_string_eol_bounds(void) {
    ok(reader_case(true, 2, 1),
       "fread_string_eol rejects input that exceeds string space");
}
void test_fread_string_eol_unicode(void) {
    ok(reader_case(true, 3, 0), "fread_string_eol preserves non-ASCII bytes");
}

void test_fread_to_eol_handles_unterminated_line(void) {
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0) {
        alarm(5);
        FILE *fp = tmpfile();
        if (!fp)
            _exit(2);
        fputs("unterminated", fp);
        rewind(fp);
        fread_to_eol(fp);
        _exit(fgetc(fp) == EOF ? 0 : 1);
    }
    int status = 0;
    ok(pid > 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status) &&
           WEXITSTATUS(status) == 0,
       "fread_to_eol stops at an unterminated end of file");
}

void run_db_tests() {
    diag("Running db test");

    test_str_dup_hello_world();
    test_str_dup_empty();
    test_str_dup_null_and_empty_share_empty_string();
    test_str_dup_allocates_independent_string();
    test_str_dup_preserves_shared_string();
    test_str_free_leaves_shared_strings_intact();
    test_rename_area_restores_absolute_backup();
    test_fread_to_eol_handles_unterminated_line();
    test_fread_string_empty_eof();
    test_fread_string_truncated();
    test_fread_string_bounds();
    test_fread_string_unicode();
    test_fread_string_eol_empty_eof();
    test_fread_string_eol_truncated();
    test_fread_string_eol_bounds();
    test_fread_string_eol_unicode();

    diag("Finished db test");
}
