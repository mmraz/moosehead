#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../src/comm.h"
#include "../src/note.h"

extern NOTE_DATA *changes_list;

typedef struct {
    char dir[64];
    char pending[256];
    char notes[256];
    NOTE_DATA *saved;
} DeploymentFixture;

static bool deployment_fixture_init(DeploymentFixture *fixture) {
    strcpy(fixture->dir, "/tmp/mhs-release-XXXXXX");
    if (!mkdtemp(fixture->dir)) {
        return false;
    }
    snprintf(fixture->pending, sizeof(fixture->pending), "%s/pending",
             fixture->dir);
    snprintf(fixture->notes, sizeof(fixture->notes), "%s/notes", fixture->dir);
    fixture->saved = changes_list;
    changes_list = NULL;
    return true;
}

static void deployment_fixture_cleanup(DeploymentFixture *fixture) {
    changes_list = fixture->saved;
    unlink(fixture->pending);
    unlink(fixture->notes);
    rmdir(fixture->dir);
}

static bool write_deployment_fixture(const char *path, const char *version,
                                     const char *event, const char *text) {
    FILE *fp = fopen(path, "w");
    if (!fp) {
        return false;
    }
    bool ok = fprintf(fp, "%s %s\n%s", version, event, text) >= 0;
    if (fclose(fp) != 0) {
        ok = false;
    }
    return ok;
}

static void test_deployment_note_persisted(void) {
    DeploymentFixture fixture;
    if (!deployment_fixture_init(&fixture)) {
        fail("create deployment note fixture");
        return;
    }
    bool made = write_deployment_fixture(fixture.pending, "123abcd",
                                         "1700000000", "- Two changes\n");
    bool imported = made && import_deployment_note(fixture.pending,
                                                   fixture.notes, "123abcd");
    FILE *fp = fopen(fixture.notes, "r");
    char result[2048] = {0};
    if (fp) {
        size_t count = fread(result, 1, sizeof(result) - 1, fp);
        result[count] = '\0';
        fclose(fp);
    }
    ok(imported && strstr(result, "Subject Deployment 123abcd~") &&
           strstr(result, "- Two changes\n~"),
       "deployment changes are persisted to the change-note file");
    deployment_fixture_cleanup(&fixture);
}

static void test_deployment_note_preserves_existing_file(void) {
    DeploymentFixture fixture;
    if (!deployment_fixture_init(&fixture)) {
        fail("create deployment note fixture");
        return;
    }
    FILE *old = fopen(fixture.notes, "w");
    if (!old) {
        fail("create existing note fixture");
        deployment_fixture_cleanup(&fixture);
        return;
    }
    fputs("Existing notes\n", old);
    fclose(old);
    bool made = write_deployment_fixture(fixture.pending, "123abcd",
                                         "1700000000", "- Change\n");
    bool imported = made && import_deployment_note(fixture.pending,
                                                   fixture.notes, "123abcd");
    FILE *fp = fopen(fixture.notes, "r");
    char first[32] = {0};
    if (fp) {
        if (!fgets(first, sizeof(first), fp)) {
            first[0] = '\0';
        }
        fclose(fp);
    }
    ok(imported && strcmp(first, "Existing notes\n") == 0,
       "publishing preserves existing change notes");
    deployment_fixture_cleanup(&fixture);
}

static void test_deployment_note_visible_in_memory(void) {
    DeploymentFixture fixture;
    if (!deployment_fixture_init(&fixture)) {
        fail("create deployment note fixture");
        return;
    }
    bool made = write_deployment_fixture(fixture.pending, "123abcd",
                                         "1700000000", "- Two changes\n");
    bool imported = made && import_deployment_note(fixture.pending,
                                                   fixture.notes, "123abcd");
    ok(imported && changes_list &&
           strcmp(changes_list->text, "- Two changes\n\r") == 0,
       "deployment changes appear in the running game's note list");
    deployment_fixture_cleanup(&fixture);
}

static void test_deployment_note_clears_pending(void) {
    DeploymentFixture fixture;
    if (!deployment_fixture_init(&fixture)) {
        fail("create deployment note fixture");
        return;
    }
    bool made = write_deployment_fixture(fixture.pending, "123abcd",
                                         "1700000000", "- Change\n");
    bool imported = made && import_deployment_note(fixture.pending,
                                                   fixture.notes, "123abcd");
    ok(imported && access(fixture.pending, F_OK) != 0,
       "a published deployment note is removed from the pending queue");
    deployment_fixture_cleanup(&fixture);
}

static void test_deployment_note_rejects_wrong_version(void) {
    DeploymentFixture fixture;
    if (!deployment_fixture_init(&fixture)) {
        fail("create deployment note fixture");
        return;
    }
    bool made = write_deployment_fixture(fixture.pending, "123abcd",
                                         "1700000000", "- Change\n");
    bool imported = made && import_deployment_note(fixture.pending,
                                                   fixture.notes, "456abcd");
    ok(!imported && access(fixture.pending, F_OK) == 0,
       "a note remains pending when the running version does not match");
    deployment_fixture_cleanup(&fixture);
}

static void test_deployment_note_retries_without_duplicate(void) {
    DeploymentFixture fixture;
    if (!deployment_fixture_init(&fixture)) {
        fail("create deployment note fixture");
        return;
    }
    bool done =
        write_deployment_fixture(fixture.pending, "123abcd", "1700000000",
                                 "- Change\n") &&
        import_deployment_note(fixture.pending, fixture.notes, "123abcd") &&
        write_deployment_fixture(fixture.pending, "123abcd", "1700000000",
                                 "- Change\n") &&
        import_deployment_note(fixture.pending, fixture.notes, "123abcd");
    ok(done && changes_list && !changes_list->next,
       "retrying a published deployment does not create a second note");
    deployment_fixture_cleanup(&fixture);
}

static void test_distinct_deployments_can_use_same_version(void) {
    DeploymentFixture fixture;
    if (!deployment_fixture_init(&fixture)) {
        fail("create deployment note fixture");
        return;
    }
    bool done =
        write_deployment_fixture(fixture.pending, "123abcd", "1700000000",
                                 "- Change\n") &&
        import_deployment_note(fixture.pending, fixture.notes, "123abcd") &&
        write_deployment_fixture(fixture.pending, "123abcd", "1700000001",
                                 "- Rollback\n") &&
        import_deployment_note(fixture.pending, fixture.notes, "123abcd");
    ok(done && changes_list && changes_list->next && !changes_list->next->next,
       "separate deployments of the same version receive separate notes");
    deployment_fixture_cleanup(&fixture);
}

static void test_deployment_note_preserved_if_write_fails(void) {
    DeploymentFixture fixture;
    if (!deployment_fixture_init(&fixture)) {
        fail("create deployment note fixture");
        return;
    }
    char unavailable[256];
    snprintf(unavailable, sizeof(unavailable), "%s/missing/notes", fixture.dir);
    bool made = write_deployment_fixture(fixture.pending, "123abcd",
                                         "1700000000", "- Change\n");
    bool imported =
        made && import_deployment_note(fixture.pending, unavailable, "123abcd");
    ok(!imported && access(fixture.pending, F_OK) == 0,
       "a note remains pending when persistence fails");
    deployment_fixture_cleanup(&fixture);
}

static void test_deployment_note_capability_marker(void) {
    char dir[] = "/tmp/mhs-release-XXXXXX", path[256], value[64] = {0};
    if (!mkdtemp(dir)) {
        fail("create deployment note fixture");
        return;
    }
    const char *old_version = build_version;
    const char *old_dir = getenv("MHS_HANDOFF_DIR");
    char *saved_dir = old_dir ? strdup(old_dir) : NULL;
    build_version = "123abcd";
    setenv("MHS_HANDOFF_DIR", dir, 1);
    announce_deployment_notes();
    snprintf(path, sizeof(path), "%s/deployment-notes-supported", dir);
    FILE *fp = fopen(path, "r");
    if (fp) {
        if (!fgets(value, sizeof(value), fp)) {
            value[0] = '\0';
        }
        fclose(fp);
    }
    ok(strcmp(value, "123abcd\n") == 0,
       "the running version advertises deployment-note support");
    build_version = old_version;
    if (saved_dir) {
        setenv("MHS_HANDOFF_DIR", saved_dir, 1);
        free(saved_dir);
    } else {
        unsetenv("MHS_HANDOFF_DIR");
    }
    unlink(path);
    rmdir(dir);
}

static void run_deployment_note_tests(void) {
    test_deployment_note_capability_marker();
    test_deployment_note_persisted();
    test_deployment_note_preserves_existing_file();
    test_deployment_note_visible_in_memory();
    test_deployment_note_clears_pending();
    test_deployment_note_rejects_wrong_version();
    test_deployment_note_retries_without_duplicate();
    test_distinct_deployments_can_use_same_version();
    test_deployment_note_preserved_if_write_fails();
}
