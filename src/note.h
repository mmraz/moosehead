#pragma once

#include <time.h>
#include "types.h"

#include "paths.h"
/*
 * Data structure for notes.
 */

#define NOTE_NOTE 0
#define NOTE_IDEA 1
#define NOTE_PENALTY 2
#define NOTE_NEWS 3
#define NOTE_CHANGES 4
#define NOTE_OOC 5
#define NOTE_BUG 6
#define NOTE_CLAN 7
#define NOTE_IMMORTAL 8
#define NOTE_QUEST 9

struct note_data {
    NOTE_DATA *next;
    bool valid;
    sh_int type;
    char *sender;
    char *date;
    char *to_list;
    char *subject;
    char *text;
    time_t date_stamp;
};

/*
 * Various note files
 */
#define NOTE_FILE DATA_DIR "/area/notes.not"
#define IDEA_FILE DATA_DIR "/area/ideas.not"
#define PENALTY_FILE DATA_DIR "/area/penal.not"
#define CLAN_FILE DATA_DIR "/area/clan.not"
#define IMMORTAL_FILE DATA_DIR "/area/immortal.not"
#define NEWS_FILE DATA_DIR "/area/news.not"
#define CHANGES_FILE DATA_DIR "/area/chang.not"
#define OOC_FILE DATA_DIR "/area/ooc.not"
#define QUEST_FILE DATA_DIR "/area/quest.not"
#define BUG_FILE DATA_DIR "/area/bugs.not"

void do_unread(CHAR_DATA *ch, char *argument);
void do_text(CHAR_DATA *ch, char *argument);
void append_note(NOTE_DATA *pnote);
bool import_deployment_note(const char *pending_path, const char *notes_path,
                            const char *version);
void announce_deployment_notes(void);
void poll_deployment_note(void);
bool start_long_edit(CHAR_DATA *ch, int limit, int type, char *base_str);
void do_long_edit(CHAR_DATA *ch, char *arg, int type, int edit_type);
void end_long_edit(CHAR_DATA *ch, char **result);

#define MAX_NOTE_DESC 4096
