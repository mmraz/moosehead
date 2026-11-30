#include <gc.h>
#include <stdio.h>
#include "../src/const.h"
#include "../src/character.h"
#include "../src/room.h"
#include "../src/object.h"
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include "../src/save.h"
#include "../src/db.h"
#include "../src/handler.h"
#include "../src/recycle.h"

void fread_pet(CHAR_DATA *ch, FILE *fp);
extern char *string_space;
extern char *top_string;

static bool loaded_pet_has_expected_race(bool check_owner) {
    const int vnum = 123;
    const int hash = vnum % MAX_KEY_HASH;
    MOB_INDEX_DATA prototype = {0};
    CHAR_DATA owner = {0};
    MOB_INDEX_DATA *old_index = mob_index_hash[hash];
    CHAR_DATA *old_char_list = char_list;
    char *old_string_space = string_space;
    char *old_top_string = top_string;
    bool old_boot = fBootDb;
    int human = race_lookup("human");
    int elf = race_lookup("elf");

    string_space = GC_MALLOC(4500000);
    top_string = string_space;
    fBootDb = false;
    prototype.vnum = vnum;
    prototype.new_format = true;
    prototype.act = ACT_IS_NPC;
    prototype.race = human;
    prototype.next = old_index;
    mob_index_hash[hash] = &prototype;
    owner.race = human;

    FILE *fp = tmpfile();
    bool result = false;
    if (fp) {
        fputs("Vnum 123\nRace elf~\nEnd\n", fp);
        rewind(fp);
        fread_pet(&owner, fp);
        result = owner.pet &&
                 (check_owner ? owner.race == human : owner.pet->race == elf);
        fclose(fp);
    }
    char_list = old_char_list;
    if (owner.pet)
        free_char(owner.pet);
    mob_index_hash[hash] = old_index;
    GC_FREE(string_space);
    string_space = old_string_space;
    top_string = old_top_string;
    fBootDb = old_boot;
    return result;
}

void test_pet_load_preserves_owner_race(void) {
    ok(loaded_pet_has_expected_race(true),
       "loading a pet preserves its owner's race");
}

void test_pet_load_restores_pet_race(void) {
    ok(loaded_pet_has_expected_race(false),
       "loading a pet restores the pet's saved race");
}

/* Use a private directory so failure injection cannot touch real player files. */
static int save_commit_child(int mode) {
    char dir[] = "/tmp/mhs-save-test-XXXXXX";
    char temporary[128], destination[128], content[32] = {0};
    if (!mkdtemp(dir))
        return -1;
    snprintf(temporary, sizeof(temporary), "%s/temp", dir);
    snprintf(destination, sizeof(destination), "%s/player", dir);
    FILE *old = fopen(destination, "w");
    if (!old)
        return -1;
    fputs("previous save", old);
    fclose(old);
    if (mode == 1 && symlink("/dev/full", temporary) != 0)
        return -1;
    FILE *fp = fopen(temporary, "w");
    if (!fp)
        return -1;
    fputs("new save", fp);
    /* A missing parent forces rename failure without changing the old save. */
    char missing[128];
    snprintf(missing, sizeof(missing), "%s/missing/player", dir);
    bool committed =
        commit_player_save(fp, temporary, mode == 2 ? missing : destination);
    FILE *saved = fopen(destination, "r");
    if (saved) {
        if (!fgets(content, sizeof(content), saved))
            content[0] = '\0';
        fclose(saved);
    }
    bool expected = mode == 0 ? committed && !strcmp(content, "new save")
                              : !committed && !strcmp(content, "previous save");
    unlink(temporary);
    unlink(destination);
    rmdir(dir);
    return expected ? 0 : 1;
}

static int save_commit_case(int mode) {
    fflush(stdout);
    fflush(stderr);
    pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        if (!freopen("/dev/null", "w", stderr))
            _exit(3);
        _exit(save_commit_child(mode));
    }
    int status;
    if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
        return -1;
    return WEXITSTATUS(status);
}

void test_player_save_replaces_old_file(void) {
    ok(save_commit_case(0) == 0,
       "a successful save replaces the previous player file");
}

void test_player_save_preserves_old_file_on_write_error(void) {
    ok(save_commit_case(1) == 0,
       "a write error preserves the previous player file");
}

void test_player_save_preserves_old_file_on_rename_error(void) {
    ok(save_commit_case(2) == 0,
       "a rename error preserves the previous player file");
}

static bool handoff_storage_case(bool clan) {
    char dir[] = "/tmp/mhs-storage-XXXXXX", path[128], contents[4096] = {0};
    if (!mkdtemp(dir))
        return false;
    snprintf(path, sizeof(path), "%s/pits.save", dir);
    OBJ_INDEX_DATA pit_index = {0}, clan_index = {0}, item_index = {0};
    OBJ_DATA pit = {0}, clan_storage = {0}, pit_item = {0}, clan_item = {0};
    ROOM_INDEX_DATA room = {0};
    pit_index.vnum = OBJ_VNUM_PIT;
    clan_index.vnum = -123;
    clan_index.item_type = ITEM_CONTAINER;
    item_index.vnum = 777;
    pit.pIndexData = &pit_index;
    pit.in_room = &room;
    pit.contains = &pit_item;
    pit.next = &clan_storage;
    clan_storage.pIndexData = &clan_index;
    clan_storage.in_room = &room;
    clan_storage.contains = &clan_item;
    pit_item.pIndexData = &item_index;
    clan_item.pIndexData = &item_index;
    pit_item.prev_owner = clan_item.prev_owner = "";
    OBJ_DATA *old = object_list;
    object_list = &pit;
    bool saved = save_pits_for_handoff(dir);
    object_list = old;
    FILE *fp = fopen(path, "r");
    if (fp) {
        size_t n = fread(contents, 1, sizeof(contents) - 1, fp);
        contents[n] = '\0';
        fclose(fp);
    }
    unlink(path);
    rmdir(dir);
    return saved && (clan ? strstr(contents, "Pit -123 ") != NULL &&
                                strstr(contents, "Vnum 777") != NULL
                          : strstr(contents, "Pit 3010 ") == NULL);
}

void test_handoff_clears_public_pits(void) {
    ok(handoff_storage_case(false), "handoff clears ordinary pit contents");
}

void test_handoff_preserves_clan_storage(void) {
    ok(handoff_storage_case(true), "handoff preserves persistent clan storage");
}

void run_save_tests(void) {
    test_handoff_clears_public_pits();
    test_handoff_preserves_clan_storage();
    test_player_save_replaces_old_file();
    test_player_save_preserves_old_file_on_write_error();
    test_player_save_preserves_old_file_on_rename_error();
    test_pet_load_preserves_owner_race();
    test_pet_load_restores_pet_race();
}
