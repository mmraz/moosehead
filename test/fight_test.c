#include <signal.h>
#include <stdio.h>
#include "../src/util.h"
#include "../src/const.h"
#include "../src/combat.h"
#include "../src/character.h"
#include "../src/area.h"
#include "../src/room.h"
#include "../src/object.h"
#include "../src/db.h"
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../src/fight.h"
#include "../src/recycle.h"

/* Exercise a combat pulse in a child: a regression must not hang the suite. */
static int combat_iteration_case(bool actor_dies) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        if (!freopen("/dev/null", "w", stdout) ||
            !freopen("/dev/null", "w", stderr))
            _exit(3);
        alarm(5);
        srandom(1);
        ROOM_INDEX_DATA room = {0};
        AREA_DATA area = {0};
        MOB_INDEX_DATA actor_index = {0}, target_index = {0},
                       marker_index = {0};
        OBJ_INDEX_DATA weapon_index = {0};
        CHAR_DATA *actor = new_char(), *target = new_char(),
                  *marker = new_char();
        OBJ_DATA *weapon = new_obj();
        room.name = "test room";
        room.area = &area;
        room.room_flags = ROOM_NODIE;
        actor_index.vnum = 9001;
        target_index.vnum = 9002;
        marker_index.vnum = 9003;
        actor->pIndexData = &actor_index;
        target->pIndexData = &target_index;
        marker->pIndexData = &marker_index;
        actor->act = target->act = marker->act = ACT_IS_NPC;
        actor->form = target->form = FORM_INSTANT_DECAY;
        actor->in_room = target->in_room = marker->in_room = &room;
        actor->position = target->position = POS_FIGHTING;
        actor->level = 50;
        actor->hitroll = 1000;
        actor->hit = actor_dies ? 1 : 1000;
        actor->max_hit = 1000;
        target->hit = actor_dies ? 30000 : 1;
        target->max_hit = 30000;
        actor->fighting = target;
        target->fighting = actor;
        marker->alert = 1000;
        char_list = actor;
        actor->next = actor_dies ? marker : target;
        if (actor_dies) {
            marker->next = target;
            target->next = NULL;
        } else {
            target->next = marker;
            marker->next = NULL;
        }
        room.people = actor;
        actor->next_in_room = target;
        target->next_in_room = marker;
        marker->next_in_room = NULL;
        weapon->pIndexData = &weapon_index;
        weapon->material = "";
        weapon->name = "test weapon";
        weapon->short_descr = "a test weapon";
        weapon->description = "a test weapon lies here";
        weapon->item_type = ITEM_WEAPON;
        weapon->wear_loc = WEAR_WIELD;
        weapon->level = 500;
        weapon->value[0] = WEAPON_SWORD;
        weapon->value[1] = 1;
        weapon->value[2] = actor_dies ? 1 : 100;
        weapon->value[3] = 0;
        weapon->value[4] = actor_dies ? WEAPON_HOLY : 0;
        weapon->carried_by = actor;
        actor->carrying = weapon;
        for (int pulse = 0; pulse < 100; pulse++) {
            int before = marker->alert;
            violence_update();
            if (!IS_VALID(actor_dies ? actor : target)) {
                _exit(marker->alert == before - 1 ? 0 : 1);
            }
        }
        _exit(2); /* The intended combat death did not happen. */
    }
    int status;
    if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
        return -1;
    return WEXITSTATUS(status);
}

void test_combat_continues_after_actor_dies(void) {
    int result = combat_iteration_case(true);
    ok(result == 0,
       "combat continues with the next live character after the actor dies "
       "(result %d)",
       result);
}

void test_combat_continues_after_next_character_dies(void) {
    int result = combat_iteration_case(false);
    ok(result == 0,
       "combat continues after the next character dies (result %d)", result);
}

/* These are internal combat functions exercised through their real effects. */
void check_assist(CHAR_DATA *ch, CHAR_DATA *victim);
void mob_hit(CHAR_DATA *ch, CHAR_DATA *victim, int dt);

static void init_combat_mob(CHAR_DATA *mob, MOB_INDEX_DATA *index,
                            ROOM_INDEX_DATA *room) {
    mob->pIndexData = index;
    mob->act = ACT_IS_NPC;
    mob->in_room = room;
    mob->position = POS_STANDING;
    mob->level = 50;
    mob->hitroll = 1000;
    mob->hit = 30000;
    mob->max_hit = 30000;
    mob->damage[0] = 2;
    mob->damage[1] = 20;
    mob->name = "test mob";
    mob->short_descr = "a test mob";
}

static int room_traversal_case(bool area_attack) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    }
    if (pid == 0) {
        if (!freopen("/dev/null", "w", stdout) ||
            !freopen("/dev/null", "w", stderr)) {
            _exit(3);
        }
        alarm(5);
        srandom(1);
        AREA_DATA area = {0};
        ROOM_INDEX_DATA room = {0}, elsewhere = {0};
        MOB_INDEX_DATA actor_index = {0}, target_index = {0}, other_index = {0},
                       remote_index = {0};
        CHAR_DATA *actor = new_char(), *target = new_char(),
                  *other = new_char(), *remote = new_char();
        room.area = elsewhere.area = &area;
        room.name = "test room";
        elsewhere.name = "other room";
        room.light = elsewhere.light = 1;
        room.room_flags = elsewhere.room_flags = ROOM_NODIE;
        init_combat_mob(actor, &actor_index, &room);
        init_combat_mob(target, &target_index, &room);
        init_combat_mob(other, &other_index, &room);
        init_combat_mob(remote, &remote_index, &elsewhere);
        actor->fighting = target;
        actor->position = target->position = POS_FIGHTING;
        target->fighting = actor;
        actor->wait = 1;

        /* Local combatants precede the actor globally but follow it in the room. */
        room.people = actor;
        actor->next_in_room = other;
        other->next_in_room = target;
        target->next_in_room = NULL;
        char_list = target;
        target->next = other;
        other->next = actor;
        actor->next = remote;
        remote->next = NULL;

        if (area_attack) {
            actor->off_flags = OFF_AREA_ATTACK;
            other->fighting = actor;
            other->position = POS_FIGHTING;
            for (int attempt = 0; attempt < 50 && other->hit == 30000;
                 attempt++) {
                mob_hit(actor, target, TYPE_UNDEFINED);
            }
            _exit(other->hit < 30000 ? 0 : 1);
        }

        other->off_flags = ASSIST_ALL;
        remote->leader = target;
        for (int attempt = 0; attempt < 50 && !other->fighting; attempt++) {
            check_assist(actor, target);
        }
        _exit(other->fighting == target ? 0 : 1);
    }
    int status;
    if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status)) {
        return -1;
    }
    return WEXITSTATUS(status);
}

static void test_assist_selects_local_group_target(void) {
    int result = room_traversal_case(false);
    ok(result == 0, "assisting mobs select targets from their room (result %d)",
       result);
}

static void test_area_attack_hits_local_combatant(void) {
    int result = room_traversal_case(true);
    ok(result == 0,
       "area attacks reach other combatants in the room (result %d)", result);
}

void run_fight_tests(void) {
    test_assist_selects_local_group_target();
    test_area_attack_hits_local_combatant();
    test_combat_continues_after_actor_dies();
    test_combat_continues_after_next_character_dies();
}
