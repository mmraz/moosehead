#include <gc.h>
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
        result = owner.pet && (check_owner ? owner.race == human : owner.pet->race == elf);
        fclose(fp);
    }
    char_list = old_char_list;
    if (owner.pet) free_char(owner.pet);
    mob_index_hash[hash] = old_index;
    GC_FREE(string_space);
    string_space = old_string_space;
    top_string = old_top_string;
    fBootDb = old_boot;
    return result;
}

void test_pet_load_preserves_owner_race(void) {
    ok(loaded_pet_has_expected_race(true), "loading a pet preserves its owner's race");
}

void test_pet_load_restores_pet_race(void) {
    ok(loaded_pet_has_expected_race(false), "loading a pet restores the pet's saved race");
}

void run_save_tests(void) {
    test_pet_load_preserves_owner_race();
    test_pet_load_restores_pet_race();
}
