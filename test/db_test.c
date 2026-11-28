#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>

#include "../src/db.h"

void test_str_dup_hello_world() {
    ok(strcmp("hello world", str_dup("hello world")) == 0, "str_dup returns an identical string");
}

void test_str_dup_empty() {
    ok(strcmp("", str_dup("")) == 0, "str_dup works with empty strings");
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
        if (!fgets(contents, sizeof(contents), fp)) contents[0] = '\0';
        fclose(fp);
    }
    ok(strcmp(contents, "backup") == 0, "area recovery restores its backup using an absolute path");
    unlink(area);
    unlink(backup);
    unlink(old);
    rmdir(dir);
}

void run_db_tests() {
    diag("Running db test");

    test_str_dup_hello_world();
    test_str_dup_empty();
    test_rename_area_restores_absolute_backup();

    diag("Finished db test");
}
