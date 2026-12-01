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

#include <sys/types.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <gc.h>

#include "types.h"
#include "color.h"
#include "game.h"
#include "editor.h"
#include "util.h"
#include "character.h"
#include "affect.h"
#include "act_info.h"
#include "act_wiz.h"
#include "clan.h"
#include "comm.h"
#include "const.h"
#include "db.h"
#include "handler.h"
#include "input.h"
#include "live_edit.h"
#include "lookup.h"
#include "log.h"
#include "note.h"
#include "recycle.h"
#include "string_util.h"
#include "tables.h"

/* globals from db.c for load_notes */
extern FILE *fpArea;
extern char strArea[MAX_INPUT_LENGTH];

/* local procedures */
void load_thread(char *name, NOTE_DATA **list, int type, time_t free_time);
void parse_note(CHAR_DATA *ch, char *argument, int type);
bool hide_note(CHAR_DATA *ch, NOTE_DATA *pnote);

NOTE_DATA *note_list;
NOTE_DATA *immortal_list;
NOTE_DATA *idea_list;
NOTE_DATA *penalty_list;
NOTE_DATA *news_list;
NOTE_DATA *changes_list;
NOTE_DATA *ooc_list;
NOTE_DATA *bug_list;
NOTE_DATA *clan_list;
NOTE_DATA *quest_list;

int count_spool(CHAR_DATA *ch, NOTE_DATA *spool) {
    int count = 0;
    NOTE_DATA *pnote;

    for (pnote = spool; pnote != NULL; pnote = pnote->next)
        if (!hide_note(ch, pnote))
            count++;

    return count;
}

void do_spool(CHAR_DATA *ch) {
    if (!IS_NPC(ch)) {
        ch->pcdata->last_note = current_time;
        ch->pcdata->last_idea = current_time;
        ch->pcdata->last_penalty = current_time;
        ch->pcdata->last_news = current_time;
        ch->pcdata->last_changes = current_time;
        ch->pcdata->last_ooc = current_time;
        ch->pcdata->last_bug = current_time;
        ch->pcdata->last_cnote = current_time;
        ch->pcdata->last_qnote = current_time;
        ch->pcdata->last_immnote = current_time;
        send_to_char("All note spools caught up.\n\r", ch);
    }

    return;
}

void do_unread(CHAR_DATA *ch, char *argument) {
    char buf[MAX_STRING_LENGTH];
    int count;
    bool found = false;

    if (IS_NPC(ch))
        return;

    if ((count = count_spool(ch, news_list)) > 0) {
        found = true;
        sprintf(buf, "There %s %d new news article%s waiting.\n\r",
                count > 1 ? "are" : "is", count, count > 1 ? "s" : "");
        send_to_char(buf, ch);
    }
    if ((count = count_spool(ch, changes_list)) > 0) {
        found = true;
        sprintf(buf, "There %s %d change%s waiting to be read.\n\r",
                count > 1 ? "are" : "is", count, count > 1 ? "s" : "");
        send_to_char(buf, ch);
    }
    if ((count = count_spool(ch, note_list)) > 0) {
        found = true;
        sprintf(buf, "You have %d new IC note%s waiting.\n\r", count,
                count > 1 ? "s" : "");
        send_to_char(buf, ch);
    }
    if ((count = count_spool(ch, ooc_list)) > 0) {
        found = true;
        sprintf(buf, "You have %d new OOC note%s waiting.\n\r", count,
                count > 1 ? "s" : "");
        send_to_char(buf, ch);
    }
    if ((count = count_spool(ch, bug_list)) > 0) {
        found = true;
        sprintf(buf, "There have been %d bug%s reported.\n\r", count,
                count > 1 ? "s" : "");
        send_to_char(buf, ch);
    }
    if ((count = count_spool(ch, clan_list)) > 0) {
        found = true;
        sprintf(buf, "You have %d clan note%s to read.\n\r", count,
                count > 1 ? "s" : "");
        send_to_char(buf, ch);
    }
    if ((count = count_spool(ch, idea_list)) > 0) {
        found = true;
        sprintf(buf, "You have %d unread idea%s to peruse.\n\r", count,
                count > 1 ? "s" : "");
        send_to_char(buf, ch);
    }
    if ((count = count_spool(ch, quest_list)) > 0) {
        found = true;
        sprintf(buf, "You have %d quest note%s to read.\n\r", count,
                count > 1 ? "s" : "");
        send_to_char(buf, ch);
    }
    if (IS_TRUSTED(ch, ANGEL) && (count = count_spool(ch, penalty_list)) > 0) {
        found = true;
        sprintf(buf, "%d %s been added.\n\r", count,
                count > 1 ? "penalties have" : "penalty has");
        send_to_char(buf, ch);
    }
    if (IS_TRUSTED(ch, ANGEL) && (count = count_spool(ch, immortal_list)) > 0) {
        found = true;
        sprintf(buf, "%d %s been added.\n\r", count,
                count > 1 ? "gnotes have" : "gnote has");
        send_to_char(buf, ch);
    }

    if (!found)
        send_to_char("You have no unread notes.\n\r", ch);
}

void do_qnotes(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_QUEST);
}

void do_cnotes(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_CLAN);
}

void do_immnote(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_IMMORTAL);
}

void do_note(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_NOTE);
}

void do_idea(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_IDEA);
}

void do_onote(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_OOC);
}

void do_bug(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_BUG);
}

void do_penalty(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_PENALTY);
}

void do_news(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_NEWS);
}

void do_changes(CHAR_DATA *ch, char *argument) {
    parse_note(ch, argument, NOTE_CHANGES);
}

void save_notes(int type) {
    FILE *fp;
    char *name;
    NOTE_DATA *pnote;

    switch (type) {
    default:
        return;
    case NOTE_CLAN:
        name = CLAN_FILE;
        pnote = clan_list;
        break;
    case NOTE_IMMORTAL:
        name = IMMORTAL_FILE;
        pnote = immortal_list;
        break;
    case NOTE_NOTE:
        name = NOTE_FILE;
        pnote = note_list;
        break;
    case NOTE_IDEA:
        name = IDEA_FILE;
        pnote = idea_list;
        break;
    case NOTE_PENALTY:
        name = PENALTY_FILE;
        pnote = penalty_list;
        break;
    case NOTE_NEWS:
        name = NEWS_FILE;
        pnote = news_list;
        break;
    case NOTE_CHANGES:
        name = CHANGES_FILE;
        pnote = changes_list;
        break;
    case NOTE_OOC:
        name = OOC_FILE;
        pnote = ooc_list;
        break;
    case NOTE_BUG:
        name = BUG_FILE;
        pnote = bug_list;
        break;
    case NOTE_QUEST:
        name = QUEST_FILE;
        pnote = quest_list;
        break;
    }

    //    fclose( fpReserve );
    if ((fp = fopen(name, "w")) == NULL) {
        perror(name);
    } else {
        for (; pnote != NULL; pnote = pnote->next) {
            fprintf(fp, "Sender  %s~\n", pnote->sender);
            fprintf(fp, "Date    %s~\n", pnote->date);
            fprintf(fp, "Stamp   %ld\n", pnote->date_stamp);
            fprintf(fp, "To      %s~\n", pnote->to_list);
            fprintf(fp, "Subject %s~\n", pnote->subject);
            fprintf(fp, "Text\n%s~\n", pnote->text);
        }
        fclose(fp);
        //  fpReserve = fopen( NULL_FILE, "r" );
        return;
    }
}

void load_notes(void) {
    load_thread(NOTE_FILE, &note_list, NOTE_NOTE, 28 * 24 * 60 * 60);
    load_thread(OOC_FILE, &ooc_list, NOTE_OOC, 28 * 24 * 60 * 60);
    load_thread(BUG_FILE, &bug_list, NOTE_BUG, 90 * 24 * 60 * 60);
    load_thread(IDEA_FILE, &idea_list, NOTE_IDEA, 28 * 24 * 60 * 60);
    load_thread(PENALTY_FILE, &penalty_list, NOTE_PENALTY, 90 * 24 * 60 * 60);
    load_thread(NEWS_FILE, &news_list, NOTE_NEWS, 120 * 24 * 60 * 60);
    load_thread(CHANGES_FILE, &changes_list, NOTE_CHANGES, 120 * 24 * 60 * 60);
    load_thread(CLAN_FILE, &clan_list, NOTE_CLAN, 28 * 24 * 60 * 60);
    load_thread(IMMORTAL_FILE, &immortal_list, NOTE_IMMORTAL,
                90 * 24 * 60 * 60);
    load_thread(QUEST_FILE, &quest_list, NOTE_QUEST, 60 * 24 * 60 * 60);
}

void load_thread(char *name, NOTE_DATA **list, int type, time_t free_time) {
    FILE *fp;
    NOTE_DATA *pnotelast;

    if ((fp = fopen(name, "r")) == NULL)
        return;

    pnotelast = NULL;
    for (;;) {
        NOTE_DATA *pnote;
        char letter;

        do {
            letter = getc(fp);
            if (feof(fp)) {
                fclose(fp);
                return;
            }
        } while (isspace(letter));
        ungetc(letter, fp);

        pnote = new_note();

        if (str_cmp(fread_word(fp), "sender"))
            break;
        pnote->sender = fread_string(fp);

        if (str_cmp(fread_word(fp), "date"))
            break;
        pnote->date = fread_string(fp);

        if (str_cmp(fread_word(fp), "stamp"))
            break;
        pnote->date_stamp = fread_number(fp);

        if (str_cmp(fread_word(fp), "to"))
            break;
        pnote->to_list = fread_string(fp);

        if (str_cmp(fread_word(fp), "subject"))
            break;
        pnote->subject = fread_string(fp);

        if (str_cmp(fread_word(fp), "text"))
            break;
        pnote->text = fread_string(fp);

        if (free_time && pnote->date_stamp < current_time - free_time) {
            free_note(pnote);
            continue;
        }

        pnote->type = type;

        if (*list == NULL)
            *list = pnote;
        else
            pnotelast->next = pnote;

        pnotelast = pnote;
    }

    strcpy(strArea, NOTE_FILE);
    fpArea = fp;
    bug("Load_notes: bad key word.", 0);
    exit(1);
    return;
}

void append_note(NOTE_DATA *pnote) {
    FILE *fp;
    char *name;
    NOTE_DATA **list;
    NOTE_DATA *last;

    switch (pnote->type) {
    default:
        return;
    case NOTE_CLAN:
        name = CLAN_FILE;
        list = &clan_list;
        break;
    case NOTE_IMMORTAL:
        name = IMMORTAL_FILE;
        list = &immortal_list;
        break;
    case NOTE_NOTE:
        name = NOTE_FILE;
        list = &note_list;
        break;
    case NOTE_IDEA:
        name = IDEA_FILE;
        list = &idea_list;
        break;
    case NOTE_PENALTY:
        name = PENALTY_FILE;
        list = &penalty_list;
        break;
    case NOTE_NEWS:
        name = NEWS_FILE;
        list = &news_list;
        break;
    case NOTE_CHANGES:
        name = CHANGES_FILE;
        list = &changes_list;
        break;
    case NOTE_OOC:
        name = OOC_FILE;
        list = &ooc_list;
        break;
    case NOTE_BUG:
        name = BUG_FILE;
        list = &bug_list;
        break;
    case NOTE_QUEST:
        name = QUEST_FILE;
        list = &quest_list;
        break;
    }

    if (*list == NULL)
        *list = pnote;
    else {
        for (last = *list; last->next != NULL; last = last->next)
            ;
        last->next = pnote;
    }

    //    fclose(fpReserve);
    if ((fp = fopen(name, "a")) == NULL) {
        perror(name);
    } else {
        fprintf(fp, "Sender  %s~\n", pnote->sender);
        fprintf(fp, "Date    %s~\n", pnote->date);
        fprintf(fp, "Stamp   %ld\n", pnote->date_stamp);
        fprintf(fp, "To      %s~\n", pnote->to_list);
        fprintf(fp, "Subject %s~\n", pnote->subject);
        fprintf(fp, "Text\n%s~\n", pnote->text);
        fclose(fp);
    }
    //    fpReserve = fopen( NULL_FILE, "r" );
}

/* Import a deployment note only after the matching version is running. */
bool import_deployment_note(const char *pending_path, const char *notes_path,
                            const char *version) {
    char line[64], target[8], event[21], text[MAX_STRING_LENGTH], subject[64],
        temp[1024];
    char date[64], display[MAX_STRING_LENGTH];
    FILE *pending = fopen(pending_path, "r");
    if (!pending) {
        return false;
    }
    if (!fgets(line, sizeof(line), pending)) {
        fclose(pending);
        return false;
    }
    line[strcspn(line, "\r\n")] = '\0';
    char extra;
    if (sscanf(line, "%7[0-9a-f] %20[0-9]%c", target, event, &extra) != 2 ||
        strlen(target) != 7 || strcmp(target, version) != 0) {
        fclose(pending);
        return false;
    }
    errno = 0;
    long event_time = strtol(event, NULL, 10);
    time_t stamp = (time_t)event_time;
    if (errno || event_time <= 0 || (long)stamp != event_time) {
        fclose(pending);
        return false;
    }
    size_t length = fread(text, 1, sizeof(text) - 1, pending);
    bool valid = !ferror(pending) && feof(pending) && length > 0;
    fclose(pending);
    text[length] = '\0';
    if (!valid || memchr(text, '\0', length) || strchr(text, '~')) {
        return false;
    }
    size_t display_len = 0;
    for (size_t i = 0; i < length; i++) {
        if (display_len + (text[i] == '\n' ? 2 : 1) >= sizeof(display)) {
            return false;
        }
        display[display_len++] = text[i];
        if (text[i] == '\n') {
            display[display_len++] = '\r';
        }
    }
    display[display_len] = '\0';
    if (snprintf(subject, sizeof(subject), "Deployment %s", version) >=
        (int)sizeof(subject)) {
        return false;
    }
    for (NOTE_DATA *note = changes_list; note; note = note->next) {
        if (note->subject && strcmp(note->subject, subject) == 0 &&
            note->sender && strcmp(note->sender, "Moosehead") == 0 &&
            note->date_stamp == stamp) {
            return unlink(pending_path) == 0;
        }
    }
    if (snprintf(temp, sizeof(temp), "%s.XXXXXX", notes_path) >=
        (int)sizeof(temp)) {
        return false;
    }
    FILE *existing = fopen(notes_path, "r");
    if (!existing && errno != ENOENT) {
        return false;
    }
    int fd = mkstemp(temp);
    if (fd < 0) {
        if (existing) {
            fclose(existing);
        }
        return false;
    }
    if (existing) {
        struct stat info;
        if (fstat(fileno(existing), &info) != 0 ||
            fchmod(fd, info.st_mode & 07777) != 0) {
            fclose(existing);
            close(fd);
            unlink(temp);
            return false;
        }
    }
    FILE *output = fdopen(fd, "w");
    if (!output) {
        close(fd);
        unlink(temp);
        if (existing) {
            fclose(existing);
        }
        return false;
    }
    bool written = true;
    if (existing) {
        char buffer[4096];
        size_t count;
        while ((count = fread(buffer, 1, sizeof(buffer), existing)) > 0) {
            if (fwrite(buffer, 1, count, output) != count) {
                written = false;
                break;
            }
        }
        if (ferror(existing)) {
            written = false;
        }
        if (fclose(existing) != 0) {
            written = false;
        }
    }
    struct tm time_info;
    if (!localtime_r(&stamp, &time_info) ||
        !strftime(date, sizeof(date), "%a %b %d %H:%M:%S %Y", &time_info)) {
        written = false;
    }
    if (written &&
        fprintf(output,
                "\nSender  Moosehead~\nDate    %s~\nStamp   %ld\nTo      all~\n"
                "Subject %s~\nText\n%s~\n",
                date, (long)stamp, subject, text) < 0) {
        written = false;
    }
    if (fflush(output) != 0 || fsync(fd) != 0) {
        written = false;
    }
    if (fclose(output) != 0) {
        written = false;
    }
    if (!written || rename(temp, notes_path) != 0) {
        unlink(temp);
        return false;
    }
    NOTE_DATA *note = new_note();
    note->next = NULL;
    note->sender = str_dup("Moosehead");
    note->date = str_dup(date);
    note->date_stamp = stamp;
    note->to_list = str_dup("all");
    note->subject = str_dup(subject);
    note->text = str_dup(display);
    note->type = NOTE_CHANGES;
    if (!changes_list) {
        changes_list = note;
    } else {
        NOTE_DATA *last = changes_list;
        while (last->next) {
            last = last->next;
        }
        last->next = note;
    }
    return unlink(pending_path) == 0;
}

void announce_deployment_notes(void) {
    const char *dir = getenv("MHS_HANDOFF_DIR");
    if (!dir || !*dir || !build_version) {
        return;
    }
    char path[1024], temp[1024];
    if (snprintf(path, sizeof(path), "%s/deployment-notes-supported", dir) >=
            (int)sizeof(path) ||
        snprintf(temp, sizeof(temp), "%s.XXXXXX", path) >= (int)sizeof(temp)) {
        return;
    }
    int fd = mkstemp(temp);
    if (fd < 0) {
        return;
    }
    FILE *fp = fdopen(fd, "w");
    if (!fp) {
        close(fd);
        unlink(temp);
        return;
    }
    bool written = fprintf(fp, "%s\n", build_version) >= 0;
    if (fclose(fp) != 0) {
        written = false;
    }
    if (!written || rename(temp, path) != 0) {
        unlink(temp);
    }
}

void poll_deployment_note(void) {
    static time_t last_check;
    if (last_check == current_time) {
        return;
    }
    last_check = current_time;
    const char *dir = getenv("MHS_HANDOFF_DIR");
    if (!dir || !*dir || !build_version) {
        return;
    }
    char path[1024];
    if (snprintf(path, sizeof(path), "%s/deployment-note", dir) >=
        (int)sizeof(path)) {
        return;
    }
    if (access(path, F_OK) != 0) {
        return;
    }
    if (!import_deployment_note(path, CHANGES_FILE, build_version)) {
        static time_t last_error;
        if (!last_error || current_time - last_error >= 60) {
            log_error("Could not import the pending deployment change note.");
            last_error = current_time;
        }
    }
}

bool is_note_to(CHAR_DATA *ch, NOTE_DATA *pnote) {
    if (ch->level == MAX_LEVEL - 1)
        return true;
    if (!str_cmp(ch->name, pnote->sender))
        return true;

    if (is_exact_name("all", pnote->to_list))
        return true;

    if (IS_IMMORTAL(ch) && is_name("immortal", pnote->to_list))
        return true;

    if (IS_SET(ch->pcdata->clan_flags, CLAN_PAB) &&
        is_exact_name("pab", pnote->to_list))
        return true;

    if (IS_IMMORTAL(ch) && (is_exact_name("honor", pnote->to_list) ||
                            is_exact_name("posse", pnote->to_list) ||
                            is_exact_name("demise", pnote->to_list) ||
                            is_exact_name("warlock", pnote->to_list) ||
                            is_exact_name("avarice", pnote->to_list) ||
                            is_exact_name("zealot", pnote->to_list)))
        return true;

    if (((is_clan(ch) || IS_IMMORTAL(ch)) &&
         is_exact_name("clans", pnote->to_list)))
        return true;

    if ((ch->clan && is_exact_name(clan_table[ch->clan].name, pnote->to_list)))
        return true;
    if (ch->pcdata->clan_info &&
        is_exact_name(ch->pcdata->clan_info->clan->name, pnote->to_list))
        return true;

    if (is_exact_name(ch->name, pnote->to_list))
        return true;

    if (ch->level > CREATOR)
        return true;

    return false;
}

void note_attach(CHAR_DATA *ch, int type) {
    NOTE_DATA *pnote;

    if (!IS_NPC(ch) && ch->pcdata->edit_str == NULL) {
        if (ch->pnote != NULL)
            bug("Note in progress without edit.", 0);
        if (!start_long_edit(ch, MAX_NOTE_DESC, LONG_EDIT_NOTE, NULL)) {
            send_to_char("Please end your edit before starting a new one.\n\r",
                         ch);
            return;
        }
    }

    if (ch->pnote != NULL)
        return;

    pnote = new_note();

    pnote->next = NULL;
    pnote->sender = str_dup(ch->name);
    pnote->date = str_dup("");
    pnote->to_list = str_dup("");
    pnote->subject = str_dup("");
    pnote->text = str_dup("");
    pnote->type = type;
    ch->pnote = pnote;
    return;
}

void note_remove(CHAR_DATA *ch, NOTE_DATA *pnote, bool delete) {
    char to_new[MAX_INPUT_LENGTH];
    char to_one[MAX_INPUT_LENGTH];
    NOTE_DATA *prev;
    NOTE_DATA **list;
    char *to_list;

    if (!delete) {
        /* make a new list */
        to_new[0] = '\0';
        to_list = pnote->to_list;
        while (*to_list != '\0') {
            to_list = one_argument(to_list, to_one);
            if (to_one[0] != '\0' && str_cmp(ch->name, to_one)) {
                strcat(to_new, " ");
                strcat(to_new, to_one);
            }
        }
        /* Just a simple recipient removal? */
        if (str_cmp(ch->name, pnote->sender) && to_new[0] != '\0') {
            free_string(pnote->to_list);
            pnote->to_list = str_dup(to_new + 1);
            return;
        }
    }
    /* nuke the whole note */

    switch (pnote->type) {
    default:
        return;
    case NOTE_NOTE:
        list = &note_list;
        break;
    case NOTE_IMMORTAL:
        list = &immortal_list;
        break;
    case NOTE_CLAN:
        list = &clan_list;
        break;
    case NOTE_IDEA:
        list = &idea_list;
        break;
    case NOTE_PENALTY:
        list = &penalty_list;
        break;
    case NOTE_NEWS:
        list = &news_list;
        break;
    case NOTE_CHANGES:
        list = &changes_list;
        break;
    case NOTE_OOC:
        list = &ooc_list;
        break;
    case NOTE_BUG:
        list = &bug_list;
        break;
    case NOTE_QUEST:
        list = &quest_list;
        break;
    }

    /*
     * Remove note from linked list.
     */
    if (pnote == *list) {
        *list = pnote->next;
    } else {
        for (prev = *list; prev != NULL; prev = prev->next) {
            if (prev->next == pnote)
                break;
        }

        if (prev == NULL) {
            bug("Note_remove: pnote not found.", 0);
            return;
        }

        prev->next = pnote->next;
    }

    save_notes(pnote->type);
    free_note(pnote);
    return;
}

bool hide_note(CHAR_DATA *ch, NOTE_DATA *pnote) {
    time_t last_read;

    if (IS_NPC(ch))
        return true;

    switch (pnote->type) {
    default:
        return true;
    case NOTE_NOTE:
        last_read = ch->pcdata->last_note;
        break;
    case NOTE_IMMORTAL:
        last_read = ch->pcdata->last_immnote;
        break;
    case NOTE_CLAN:
        last_read = ch->pcdata->last_cnote;
        break;
    case NOTE_IDEA:
        last_read = ch->pcdata->last_idea;
        break;
    case NOTE_PENALTY:
        last_read = ch->pcdata->last_penalty;
        break;
    case NOTE_NEWS:
        last_read = ch->pcdata->last_news;
        break;
    case NOTE_CHANGES:
        last_read = ch->pcdata->last_changes;
        break;
    case NOTE_OOC:
        last_read = ch->pcdata->last_ooc;
        break;
    case NOTE_BUG:
        last_read = ch->pcdata->last_bug;
        break;
    case NOTE_QUEST:
        last_read = ch->pcdata->last_qnote;
        break;
    }

    if (pnote->date_stamp <= last_read)
        return true;

    if (!str_cmp(ch->name, pnote->sender))
        return true;

    if ((!is_note_to(ch, pnote)) && (ch->level < CREATOR))
        return true;

    return false;
}

void update_read(CHAR_DATA *ch, NOTE_DATA *pnote) {
    time_t stamp;

    if (IS_NPC(ch))
        return;

    stamp = pnote->date_stamp;

    switch (pnote->type) {
    default:
        return;
    case NOTE_NOTE:
        ch->pcdata->last_note = UMAX(ch->pcdata->last_note, stamp);
        break;
    case NOTE_IMMORTAL:
        ch->pcdata->last_immnote = UMAX(ch->pcdata->last_immnote, stamp);
        break;
    case NOTE_CLAN:
        ch->pcdata->last_cnote = UMAX(ch->pcdata->last_cnote, stamp);
        break;
    case NOTE_IDEA:
        ch->pcdata->last_idea = UMAX(ch->pcdata->last_idea, stamp);
        break;
    case NOTE_PENALTY:
        ch->pcdata->last_penalty = UMAX(ch->pcdata->last_penalty, stamp);
        break;
    case NOTE_NEWS:
        ch->pcdata->last_news = UMAX(ch->pcdata->last_news, stamp);
        break;
    case NOTE_CHANGES:
        ch->pcdata->last_changes = UMAX(ch->pcdata->last_changes, stamp);
        break;
    case NOTE_OOC:
        ch->pcdata->last_ooc = UMAX(ch->pcdata->last_ooc, stamp);
        break;
    case NOTE_BUG:
        ch->pcdata->last_bug = UMAX(ch->pcdata->last_bug, stamp);
        break;
    case NOTE_QUEST:
        ch->pcdata->last_qnote = UMAX(ch->pcdata->last_qnote, stamp);
        break;
    }
}

void do_text(CHAR_DATA *ch, char *argument) {
    char arg[256];
    if (IS_NPC(ch))
        return;
    if (ch->pcdata->edit_str == NULL) {
        send_to_char(
            "You must have a note or text edit in progress to use text.\n\r",
            ch);
        return;
    }

    argument = one_argument(argument, arg);

    if (arg[0] == '\0') {
        send_to_char("Syntax: text <command> <text>.  See help text edit for "
                     "commands.\n\r",
                     ch);
        return;
    }

    if (!str_prefix(arg, "clear")) {
        ch->pcdata->edit_str[0] = '\0';
        ch->pcdata->edit_count = 0;
        ch->pcdata->edit_len = 0;
        send_to_char("Text cleared.\n\r", ch);
        return;
    }

    if (!str_prefix(arg, "show")) {
        send_to_char("Current text:\n\r", ch);
        send_to_char(ch->pcdata->edit_str, ch);
        send_to_char("\n\r", ch);
        return;
    }

    if (!str_prefix(arg, ">")) {
        if (argument[0] == '\0') {
            send_to_char("You must provide text to append.\n\r", ch);
            return;
        }
        do_long_edit(ch, argument, ch->pcdata->edit_type, LONG_EDIT_EDIT);
        return;
    }

    if (!str_cmp(arg, "+")) {
        do_long_edit(ch, argument, ch->pcdata->edit_type, LONG_EDIT_NEWLINE);
        return;
    }

    if (!str_cmp(arg, "++")) {
        do_long_edit(ch, argument, ch->pcdata->edit_type, LONG_EDIT_PARAGRAPH);
        return;
    }

    if (!str_cmp(arg, "-")) {
        do_long_edit(ch, argument, ch->pcdata->edit_type, LONG_EDIT_DELETE);
        return;
    }
    send_to_char(
        "Invalid command.  Please see 'help text edit' for commands.\n\r", ch);
}

void parse_note(CHAR_DATA *ch, char *argument, int type) {
    char buf[MAX_STRING_LENGTH];
    char buf2[6 * MAX_STRING_LENGTH];
    char arg[MAX_INPUT_LENGTH];
    char tempTo[MAX_INPUT_LENGTH];
    NOTE_DATA *pnote;
    NOTE_DATA **list;
    char *list_name;
    int vnum;
    int anum;
    char Asender[15];

    if (IS_NPC(ch))
        return;
    if (IS_SET(ch->affected_by, AFF_CHARM))
        return;

    switch (type) {
    default:
        return;
    case NOTE_NOTE:
        list = &note_list;
        list_name = "notes";
        break;
    case NOTE_IMMORTAL:
        list = &immortal_list;
        list_name = "gnotes";
        break;
    case NOTE_CLAN:
        list = &clan_list;
        list_name = "cnotes";
        break;
    case NOTE_IDEA:
        list = &idea_list;
        list_name = "ideas";
        break;
    case NOTE_PENALTY:
        list = &penalty_list;
        list_name = "penalties";
        break;
    case NOTE_NEWS:
        list = &news_list;
        list_name = "news";
        break;
    case NOTE_CHANGES:
        list = &changes_list;
        list_name = "changes";
        break;
    case NOTE_OOC:
        list = &ooc_list;
        list_name = "onotes";
        break;
    case NOTE_BUG:
        list = &bug_list;
        list_name = "bugs";
        break;
    case NOTE_QUEST:
        list = &quest_list;
        list_name = "qnotes";
        break;
    }

    argument = one_argument(argument, arg);
    smash_tilde(argument);

    if (arg[0] == '\0' || !str_prefix(arg, "read")) {
        bool fAll;

        if (!str_cmp(argument, "all")) {
            fAll = true;
            anum = 0;
        }

        else if (argument[0] == '\0' || !str_prefix(argument, "next"))
        /* read next unread note */
        {
            vnum = 0;
            for (pnote = *list; pnote != NULL; pnote = pnote->next) {
                if (type == NOTE_CHANGES && ch->level < CREATOR)
                    strcpy(Asender, "Administration");
                else
                    strcpy(Asender, pnote->sender);

                if (!hide_note(ch, pnote)) {
                    sprintf(buf, "[%3d] %s: %s\n\r%s\n\rTo: %s\n\r\n\r", vnum,
                            Asender, pnote->subject, pnote->date,
                            pnote->to_list);
                    send_to_char(buf, ch);
                    page_to_char(pnote->text, ch);
                    update_read(ch, pnote);
                    return;
                } else if (is_note_to(ch, pnote))
                    vnum++;
            }
            sprintf(buf, "You have no unread %s.\n\r", list_name);
            send_to_char(buf, ch);
            return;
        }

        else if (is_number(argument)) {
            fAll = false;
            anum = atoi(argument);
        } else {
            send_to_char("Read which number?\n\r", ch);
            return;
        }

        vnum = 0;
        for (pnote = *list; pnote != NULL; pnote = pnote->next) {
            if (type == NOTE_CHANGES && ch->level < CREATOR)
                strcpy(Asender, "Administration");
            else
                strcpy(Asender, pnote->sender);

            if (is_note_to(ch, pnote) && (vnum++ == anum || fAll)) {
                sprintf(buf, "[%3d] %s: %s\n\r%s\n\rTo: %s\n\r\n\r", vnum - 1,
                        Asender, pnote->subject, pnote->date, pnote->to_list);
                send_to_char(buf, ch);
                page_to_char(pnote->text, ch);
                update_read(ch, pnote);
                return;
            }
        }

        sprintf(buf, "There aren't that many %s.\n\r", list_name);
        send_to_char(buf, ch);
        return;
    }

    if (!str_prefix(arg, "list")) {
        vnum = 0;
        buf2[0] = '\0';
        for (pnote = *list; pnote != NULL; pnote = pnote->next) {
            if (type == NOTE_CHANGES && ch->level < CREATOR)
                strcpy(Asender, "Administration");
            else
                strcpy(Asender, pnote->sender);

            if (is_note_to(ch, pnote)) {
                if ((is_exact_name(ch->name, pnote->to_list) ||
                     ((is_clan(ch) || (ch->clan == nonclan_lookup("matook"))) &&
                      is_exact_name(clan_table[ch->clan].name,
                                    pnote->to_list))) &&
                    IS_SET(ch->display, DISP_COLOR)) {
                    sprintf(buf, "%s[%3d%s]%s %s: %s\n\r", MAGENTA, vnum,
                            hide_note(ch, pnote) ? " " : "N", NORMAL, Asender,
                            pnote->subject);
                } else {
                    sprintf(buf, "%s[%3d%s]%s %s: %s\n\r", "", vnum,
                            hide_note(ch, pnote) ? " " : "N", "", Asender,
                            pnote->subject);
                }

                strcat(buf2, buf);
                vnum++;
            }
        }
        page_to_char(buf2, ch);
        return;
    }

    if (!str_prefix(arg, "remove")) {
        if (!is_number(argument)) {
            send_to_char("Note remove which number?\n\r", ch);
            return;
        }

        anum = atoi(argument);
        vnum = 0;
        for (pnote = *list; pnote != NULL; pnote = pnote->next) {
            if (is_note_to(ch, pnote) && vnum++ == anum) {
                note_remove(ch, pnote, false);
                send_to_char("Ok.\n\r", ch);
                return;
            }
        }

        sprintf(buf, "There aren't that many %s.", list_name);
        send_to_char(buf, ch);
        return;
    }

    if (!str_prefix(arg, "delete") && get_trust(ch) >= MAX_LEVEL - 1) {
        if (!is_number(argument)) {
            send_to_char("Note delete which number?\n\r", ch);
            return;
        }

        anum = atoi(argument);
        vnum = 0;
        for (pnote = *list; pnote != NULL; pnote = pnote->next) {
            if (is_note_to(ch, pnote) && vnum++ == anum) {
                note_remove(ch, pnote, true);
                send_to_char("Ok.\n\r", ch);
                return;
            }
        }

        sprintf(buf, "There aren't that many %s.", list_name);
        send_to_char(buf, ch);
        return;
    }

    if (!str_prefix(arg, "catchup")) {
        switch (type) {
        case NOTE_NOTE:
            ch->pcdata->last_note = current_time;
            break;
        case NOTE_IMMORTAL:
            ch->pcdata->last_immnote = current_time;
            break;
        case NOTE_CLAN:
            ch->pcdata->last_cnote = current_time;
            break;
        case NOTE_IDEA:
            ch->pcdata->last_idea = current_time;
            break;
        case NOTE_PENALTY:
            ch->pcdata->last_penalty = current_time;
            break;
        case NOTE_NEWS:
            ch->pcdata->last_news = current_time;
            break;
        case NOTE_CHANGES:
            ch->pcdata->last_changes = current_time;
            break;
        case NOTE_OOC:
            ch->pcdata->last_ooc = current_time;
            break;
        case NOTE_BUG:
            ch->pcdata->last_bug = current_time;
            break;
        case NOTE_QUEST:
            ch->pcdata->last_qnote = current_time;
            break;
        }
        return;
    }

    if (ch->pcdata && ch->pcdata->edit_flags) {
        send_to_char("Stop your edits before writing a note.\n\r", ch);
        return;
    }

    /* below this point only certain people can edit notes */
    if ((type == NOTE_NEWS && !IS_TRUSTED(ch, ANGEL)) ||
        (type == NOTE_QUEST && !IS_TRUSTED(ch, ANGEL)) ||
        (type == NOTE_CHANGES && !IS_TRUSTED(ch, CREATOR))) {
        sprintf(buf, "You aren't high enough level to write %s.", list_name);
        return;
    }

    if (!str_prefix(arg, ">")) {
        note_attach(ch, type);
        if (ch->pnote->type != type) {
            send_to_char("You already have a different note in progress.\n\r",
                         ch);
            return;
        }
        if (argument[0] == '\0') {
            send_to_char("You must provide text to append.\n\r", ch);
            return;
        }
        do_long_edit(ch, argument, LONG_EDIT_NOTE, LONG_EDIT_EDIT);
        return;
    }

    if (!str_cmp(arg, "+")) {
        note_attach(ch, type);
        if (ch->pnote->type != type) {
            send_to_char("You already have a different note in progress.\n\r",
                         ch);
            return;
        }
        do_long_edit(ch, argument, LONG_EDIT_NOTE, LONG_EDIT_NEWLINE);
        return;
    }

    if (!str_cmp(arg, "++")) {
        note_attach(ch, type);
        if (ch->pnote->type != type) {
            send_to_char("You already have a different note in progress.\n\r",
                         ch);
            return;
        }
        do_long_edit(ch, argument, LONG_EDIT_NOTE, LONG_EDIT_PARAGRAPH);
        return;
    }

    if (!str_cmp(arg, "-")) {

        note_attach(ch, type);
        if (ch->pnote->type != type) {
            send_to_char("You already have a different note in progress.\n\r",
                         ch);
            return;
        }
        do_long_edit(ch, argument, LONG_EDIT_NOTE, LONG_EDIT_DELETE);
        return;
    }

    if (!str_prefix(arg, "subject")) {
        note_attach(ch, type);
        if (ch->pnote->type != type) {
            send_to_char("You already have a different note in progress.\n\r",
                         ch);
            return;
        }

        free_string(ch->pnote->subject);
        ch->pnote->subject = str_dup(argument);
        send_to_char("Ok.\n\r", ch);
        return;
    }

    if (!str_prefix(arg, "to")) {
        note_attach(ch, type);
        if (ch->pnote->type != type) {
            send_to_char("You already have a different note in progress.\n\r",
                         ch);
            return;
        }

        if (ch->pnote->type == NOTE_BUG) {
            send_to_char(
                "You do not need to fill in the TO field on bug notes.\n\r",
                ch);
            return;
        }
        free_string(ch->pnote->to_list);
        ch->pnote->to_list = str_dup(argument);
        send_to_char("Ok.\n\r", ch);
        return;
    }

    if (!str_prefix(arg, "clear")) {
        if (ch->pnote != NULL) {
            free_note(ch->pnote);
            ch->pnote = NULL;
        }
        end_long_edit(ch, NULL);
        send_to_char("Ok.\n\r", ch);
        return;
    }

    if (!str_prefix(arg, "show")) {
        if (ch->pnote == NULL) {
            send_to_char("You have no note in progress.\n\r", ch);
            return;
        }

        if (ch->pnote->type != type) {
            send_to_char("You aren't working on that kind of note.\n\r", ch);
            return;
        }

        sprintf(buf, "%s: %s\n\rTo: %s\n\r\n\r", ch->pnote->sender,
                ch->pnote->subject, ch->pnote->to_list);
        send_to_char(buf, ch);
        //  send_to_char( ch->pnote->text, ch );
        if (ch->pcdata && ch->pcdata->edit_str)
            send_to_char(ch->pcdata->edit_str, ch);
        send_to_char("\n\r", ch);
        return;
    }

    if (!str_prefix(arg, "post") || !str_prefix(arg, "send")) {
        char *strtime;

        /*
      if( ch->level <= 2)
	{
	 send_to_char("You must be level 3 to post notes.\n\r",ch);
	 return;
	}
 */
        if (IS_SET(ch->comm, COMM_NONOTES)) {
            send_to_char("The gods don't wish to hear from you.\n\r", ch);
            return;
        }

        if (ch->pnote == NULL) {
            send_to_char("You have no note in progress.\n\r", ch);
            return;
        }

        if (ch->pnote->type != type) {
            send_to_char("You aren't working on that kind of note.\n\r", ch);
            return;
        }

        if (ch->pnote->type == NOTE_BUG) {
            free_string(ch->pnote->to_list);
            sprintf(tempTo, "%s immortal", ch->name);
            ch->pnote->to_list = str_dup(tempTo);
        }

        if (!str_cmp(ch->pnote->to_list, "")) {
            send_to_char("You need to provide a recipient (name, all, clan or "
                         "immortal).\n\r",
                         ch);
            return;
        }

        if (is_exact_name(ch->pnote->to_list, "imm")) {
            clear_string(&ch->pnote->to_list, "immortal");
            send_to_char("Note to has been updated to 'immortal'.\n\r", ch);
            //send_to_char("Notes to 'IMM' don't go anywhere, genius.\n\r",ch);
            return;
        }

        if (strchr(ch->pnote->to_list, '@') != NULL && ch->level < 15) {
            send_to_char("You need to be at least level 15 to send notes to "
                         "other muds.\n\r",
                         ch);
            return;
        }

        if (!str_cmp(ch->pnote->subject, "")) {
            send_to_char("You need to provide a subject.\n\r", ch);
            return;
        }

        end_long_edit(ch, &ch->pnote->text);

        ch->pnote->next = NULL;
        strtime = ctime(&current_time);
        strtime[strlen(strtime) - 1] = '\0';
        ch->pnote->date = str_dup(strtime);
        ch->pnote->date_stamp = current_time;

        /* handle IMC notes

       if (strchr(ch->pnote->to_list, '@')!=NULL)
         imc_post_mail(ch, ch->pnote->sender,
                       ch->pnote->to_list,
                       ch->pnote->date,
                       ch->pnote->subject,
                       ch->pnote->text);
	*/

        append_note(ch->pnote);

        if (is_exact_name("all", ch->pnote->to_list)) {
            pnet("New post by $N.", ch, NULL, PNET_NOTES, 0, get_trust(ch));
        }
        ch->pnote = NULL;

        wiznet("New post by $N.", ch, NULL, WIZ_NOTES, 0, get_trust(ch));
        send_to_char("Thank you for contributing.\n\r", ch);
        return;
    }

    send_to_char("You can't do that.\n\r", ch);
    return;
}

/* Long editing is tracked per character, only one long edit allowed */
bool start_long_edit(CHAR_DATA *ch, int limit, int type, char *base_str) {
    if (IS_NPC(ch))
        return false;
    if (type < 0 || type > EDIT_TYPES) {
        bug("Bad long edit type.", 0);
        send_to_char(
            "Sorry, the type of field you want to edit could not be found.\n\r",
            ch);
        return false;
    }
    if (ch->pcdata->edit_str != NULL) { /* Already editing */
        send_to_char(
            "Please finish your current edit before starting a new one.\n\r",
            ch);
        switch (ch->pcdata->edit_type) {
        case LONG_EDIT_DESC:
            send_to_char("You are currently editing a description.\n\r", ch);
            break;
        case LONG_EDIT_NOTE:
            send_to_char("You are currently editing a note.\n\r", ch);
            break;
        }
        return false;
    }
    if (limit <= 0) {
        bug("Long edit: Limit too short.", 0);
        return false;
    }
    if (limit > 65535) {
        bug("Long edit: Limit too long.", 0);
        return false;
    }
    ch->pcdata->edit_type = type;
    ch->pcdata->edit_limit = limit;
    ch->pcdata->edit_count = 0;
    ch->pcdata->edit_str = GC_MALLOC(limit + 2);
    if (base_str != NULL &&
        (ch->pcdata->edit_len = strlen(base_str)) <= limit) {
        int i;
        strcpy(ch->pcdata->edit_str, base_str);
        if (ch->pcdata->edit_str[ch->pcdata->edit_len - 1] != '\n' &&
            ch->pcdata->edit_str[ch->pcdata->edit_len - 1] != '\r') {
            for (i = ch->pcdata->edit_len; i > 0; i--) {
                if (base_str[i] == '\r' || base_str[i] == '\n')
                    break;
            }
            for (; i < ch->pcdata->edit_len; i++) {
                if (base_str[i] == '{') {
                    if (ch->pcdata->edit_str[i + 1] ==
                        '\0') { /* Cover a bad { ending */
                        ch->pcdata->edit_str[i + 1] = 'x';
                        ch->pcdata->edit_str[i + 2] = '\0';
                        ch->pcdata->edit_len++;
                    }
                    if (base_str[i + 1] == '{') {
                        i++;
                        ch->pcdata->edit_count++;
                    } else {
                        i++;
                    }
                } else
                    ch->pcdata->edit_count++;
            }
        }
    } else {
        ch->pcdata->edit_str[0] = '\0';
        ch->pcdata->edit_len = 0;
        ch->pcdata->edit_count = 0;
    }
    return true;
}

void do_long_edit(CHAR_DATA *ch, char *arg, int type, int edit_type) {
    int i;
    char gap = ' ';
    if (IS_NPC(ch))
        return;
    if (ch->pcdata->edit_str == NULL) {
        bug("No long edit allocated.", 0);
        send_to_char("You have not begun an edit.\n\r", ch);
        return;
    }
    if (type != ch->pcdata->edit_type) {
        send_to_char("You are making a different edit.\n\r", ch);
        return;
    }
    if (arg[0] != '\0') { /* Trim trailing spaces */
        i = strlen(arg);
        i--;
        while (arg[i] == ' ')
            i--;
        arg[i + 1] = '\0'; /* Don't eat the last character */
    }

    if (edit_type == LONG_EDIT_DELETE) { /* Delete one line */
        if (ch->pcdata->edit_len <= 0) {
            send_to_char("No lines left to remove.\n\r", ch);
            if (arg[0] == '\0')
                return;
        } else {
            for (i = ch->pcdata->edit_len; i > 0; i--) {
                if (ch->pcdata->edit_str[i] == '\n' ||
                    ch->pcdata->edit_str[i] == '\r') {
                    if (ch->pcdata->edit_str[i] == '\r' &&
                        ch->pcdata->edit_str[i - 1] == '\n')
                        i--;
                    break;
                }
            }
            if (i == 0) { /* Clear the whole thing */
                ch->pcdata->edit_str[0] = '\0';
                ch->pcdata->edit_count = 0;
                ch->pcdata->edit_len = 0;
            } else {
                ch->pcdata->edit_str[i] = '\0';
                /* Copy the shortened form in */
                ch->pcdata->edit_len = i;
                for (; i > 0; i--) {
                    if (ch->pcdata->edit_str[i] == '\n' ||
                        ch->pcdata->edit_str[i] == '\r') {
                        break;
                    }
                }
                i++; /* Move off of the newline */
                /* i is now at the new line, count from there back out to get edit_count */
                ch->pcdata->edit_count = 0;
                for (; i < ch->pcdata->edit_len; i++) {
                    if (ch->pcdata->edit_str[i] == '{') {
                        if (ch->pcdata->edit_str[i + 1] ==
                            '\0') { /* Cover a bad { ending */
                            ch->pcdata->edit_str[i + 1] = 'x';
                            ch->pcdata->edit_str[i + 2] = '\0';
                            ch->pcdata->edit_len++;
                        }
                        if (ch->pcdata->edit_str[i + 1] ==
                            '{') /* Escape character */
                        {
                            ch->pcdata->edit_count++;
                            i++;
                        } else {
                            i++;
                        }
                    } else
                        ch->pcdata->edit_count++;
                }
            }
            if (arg[0] == '\0') {
                send_to_char("Line removed.\n\r", ch);
                return;
            } else
                send_to_char("Line replaced.\n\r", ch);
        }
        edit_type = LONG_EDIT_NEWLINE;
    }
    if (edit_type == LONG_EDIT_NEWLINE) { /* Line break */
        if (ch->pcdata->edit_len > 0) {   /* Can't use if there is no text */
            if (ch->pcdata->edit_len + 2 >= ch->pcdata->edit_limit) {
                send_to_char("Text too long.\n\r", ch);
                return;
            }
            ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\n';
            ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\r';
            ch->pcdata->edit_str[ch->pcdata->edit_len] = '\0';
            ch->pcdata->edit_count = 0;
            //send_to_char("Line break added.\n\r", ch);
        } else if (arg[0] == '\0') {
            send_to_char(
                "You can't add empty lines without text above them.\n\r", ch);
            return;
        }
        if (arg[0] == '\0') {
            send_to_char("Ok.\n\r", ch);
            return;
        }
    } else if (edit_type == LONG_EDIT_PARAGRAPH) { /* New paragraph */
        if (ch->pcdata->edit_len > 0) { /* Can't use if there is no text */
            if (ch->pcdata->edit_len + 4 >= ch->pcdata->edit_limit) {
                send_to_char("Text too long.\n\r", ch);
                return;
            }
            ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\n';
            ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\r';
            ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\n';
            ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\r';
            ch->pcdata->edit_str[ch->pcdata->edit_len] = '\0';
            ch->pcdata->edit_count = 0;
        } else if (arg[0] == '\0') {
            send_to_char(
                "You can't add empty lines without text above them.\n\r", ch);
            return;
        }
        if (arg[0] == '\0') {
            send_to_char("Ok.\n\r", ch);
            return;
        }
    }
    /* Now continue */
    { /* Add on the text, format for line length as we go */
        int wrapped = 0;
        int count = ch->pcdata->edit_count;
        int word = 0;
        if (ch->pcdata->edit_len + 1 >=
            ch->pcdata->edit_limit) { /* No room for anything */
            send_to_char("Text too long.\n\r", ch);
            return;
        } else if (ch->pcdata->edit_count > 0) {
            if (count <
                79) { /* If it's 79, even though it wouldn't normally wrap, the space pushes it over */
                ch->pcdata->edit_str[ch->pcdata->edit_len++] = gap;
                count++;
                ch->pcdata->edit_count++;
            } else {
                ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\n';
                ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\r';
                count = 0;
                ch->pcdata->edit_count = 0;
            }
            ch->pcdata->edit_str[ch->pcdata->edit_len] = '\0';
        }
        /* We know there's a space here */
        for (i = 0;; i++) {
            if (arg[i] == '{') {
                if (arg[i + 1] == '\0') { /* Cover a bad { ending */
                    arg[i] = '\0';
                    count++;
                } else if (arg[i + 1] == '{') /* Escape character */
                {
                    count++;
                    i++;
                } else {
                    int j = i;
                    while (
                        arg[j + 2] == '{' && arg[j + 3] != '\0' &&
                        arg[j + 3] !=
                            '{') { /* Multiple color codes, keep only the last */
                        arg[i] = arg[j];
                        arg[i + 1] = arg[j + 1];
                        j += 2;
                    }
                    i++;
                }
            } else
                count++;
            if (arg[i] == gap ||
                arg[i] == '\0') { /* Copy from the last word up to this one */
                if (ch->pcdata->edit_len + i - word >=
                    ch->pcdata->edit_limit) { /* No room */
                    send_to_char("Text too long.\n\r", ch);
                    return;
                }
                while (word < i) {
                    ch->pcdata->edit_str[ch->pcdata->edit_len++] = arg[word++];
                }
                ch->pcdata->edit_count = count;
                ch->pcdata->edit_str[ch->pcdata->edit_len] = '\0';
                if (arg[i] == '\0') {
                    break;
                }
            }
            if (count >
                79) { /* Check the word value for backing up to it, then insert \n\r */
                if (ch->pcdata->edit_len + 2 >=
                    ch->pcdata->edit_limit) { /* No room */
                    send_to_char("Text too long.\n\r", ch);
                    return;
                }
                if (ch->pcdata->edit_count) { /* There's a word to transfer */
                    ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\n';
                    ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\r';
                    ch->pcdata->edit_str[ch->pcdata->edit_len] = '\0';
                    count -=
                        ch->pcdata
                            ->edit_count; /* The current word going on to the new line */
                    ch->pcdata->edit_count = 0;
                    if (arg[word] == ' ') {
                        word++; /* Don't transfer its space to the next line */
                    }
                } else { /* We have to make our own word break */
                    while (word < i)
                        ch->pcdata->edit_str[ch->pcdata->edit_len++] =
                            arg[word++];
                    ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\n';
                    ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\r';
                    ch->pcdata->edit_str[ch->pcdata->edit_len] = '\0';
                    count =
                        1; /* This letter is wrapping to the next line from this */
                    ch->pcdata->edit_count = 0;
                }
                wrapped = ch->pcdata->edit_len;
            }
        }
        if (!wrapped)
            send_to_char("Ok.\n\r", ch);
        else {
            char buf[256];
            sprintf(buf, "Ok. Line wrapped to:\n\r%s\n\r",
                    ch->pcdata->edit_str + wrapped);
            send_to_char(buf, ch);
        }
    }
    return;
}

/* Clean up the edit data - result of NULL acts as a cancel edit */
void end_long_edit(
    CHAR_DATA *ch,
    char **result) { // It is assumed buf is big enough to handle the set limit
    if (IS_NPC(ch))
        return;
    if (ch->pcdata->edit_str == NULL)
        return; /* Not editing, nothing to end - may be called for unloading*/
    if (result != NULL &&
        ch->pcdata->edit_len > 0) { /* Allocate and copy in to result */
        /* Ensure no memory leaks since result is freed elsewhere based on strlen */
        if (ch->pcdata->edit_len > 0) { /* Can't use if there is no text */
            if (ch->pcdata->edit_len + 2 <
                ch->pcdata
                    ->edit_limit) { /* Insert a break at the end so normal editing works properly. */
                ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\n';
                ch->pcdata->edit_str[ch->pcdata->edit_len++] = '\r';
                ch->pcdata->edit_str[ch->pcdata->edit_len] = '\0';
            }
        }
        ch->pcdata->edit_count = 0;
        ch->pcdata->edit_str[ch->pcdata->edit_len] = '\0';
        ch->pcdata->edit_len = strlen(ch->pcdata->edit_str);
        if (*result != NULL) /* Allows cancel to function */
            free_string(*result);
        *result = str_dup(ch->pcdata->edit_str);
    }
    /* Release string and clear edit data */
    GC_FREE(ch->pcdata->edit_str);
    ch->pcdata->edit_str = NULL;
    ch->pcdata->edit_limit = 0;
    ch->pcdata->edit_type = 0;
    ch->pcdata->edit_len = 0;
    ch->pcdata->edit_count = 0;
}
