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
#include <stdio.h>
#include <string.h>
#include <gc.h>
#include <stdlib.h>

#include "types.h"
#include "util.h"
#include "olc.h"
#include "description.h"
#include "character.h"
#include "room.h"
#include "area.h"
#include "affect.h"
#include "fight.h"
#include "macro.h"
#include "editor.h"
#include "clan.h"
#include "object.h"
#include "note.h"
#include "ban.h"
#include "dns.h"
#include "trade.h"
#include "comm.h"
#include "db.h"
#include "handler.h"
#include "live_edit.h"
#include "recycle.h"

/* stuff for recyling notes */
NOTE_DATA *note_free = NULL;

NOTE_DATA *new_note() {
    NOTE_DATA *note;

    if (note_free == NULL)
        note = GC_MALLOC(sizeof(*note));
    else {
        note = note_free;
        note_free = note_free->next;
    }
    VALIDATE(note);
    return note;
}

void free_note(NOTE_DATA *note) {
    if (!IS_VALID(note))
        return;

    free_string(note->text);
    free_string(note->subject);
    free_string(note->to_list);
    free_string(note->date);
    free_string(note->sender);
    INVALIDATE(note);

    note->next = note_free;
    note_free = note;
}

/* stuff for recycling dns structures */
DNS_DATA *dns_free = NULL;

DNS_DATA *new_dns(void) {
    static DNS_DATA dns_zero;
    DNS_DATA *dns;

    if (dns_free == NULL)
        dns = GC_MALLOC(sizeof(*dns));
    else {
        dns = dns_free;
        dns_free = dns_free->next;
    }

    *dns = dns_zero;
    VALIDATE(dns);
    dns->name = &str_empty[0];
    return dns;
}

void free_dns(DNS_DATA *dns) {
    if (!IS_VALID(dns))
        return;

    free_string(dns->name);
    INVALIDATE(dns);

    dns->next = dns_free;
    dns_free = dns;
}

/* stuff for recycling ban structures */
BAN_DATA *ban_free = NULL;

BAN_DATA *new_ban(void) {
    static BAN_DATA ban_zero;
    BAN_DATA *ban;

    if (ban_free == NULL)
        ban = GC_MALLOC(sizeof(*ban));
    else {
        ban = ban_free;
        ban_free = ban_free->next;
    }

    *ban = ban_zero;
    VALIDATE(ban);
    ban->name = &str_empty[0];
    return ban;
}

void free_ban(BAN_DATA *ban) {
    if (!IS_VALID(ban))
        return;

    free_string(ban->name);
    INVALIDATE(ban);

    ban->next = ban_free;
    ban_free = ban;
}

/* stuff for recycling descriptors */
DESCRIPTOR_DATA *descriptor_free = NULL;

DESCRIPTOR_DATA *new_descriptor(void) {
    static DESCRIPTOR_DATA d_zero;
    DESCRIPTOR_DATA *d;

    if (descriptor_free == NULL)
        d = GC_MALLOC(sizeof(*d));
    else {
        d = descriptor_free;
        descriptor_free = descriptor_free->next;
    }

    *d = d_zero;
    VALIDATE(d);
    return d;
}

void free_descriptor(DESCRIPTOR_DATA *d) {
    DESCRIPTOR_DATA *desc;
    extern DESCRIPTOR_DATA *descriptor_list;

    if (!IS_VALID(d))
        return;

    for (desc = descriptor_list; desc != NULL; desc = desc->next) {
        if (d == desc) {
            bug("free_descriptor: multiple descriptor", 0);
            return;
        }
    }

    free_string(d->host);
    free_string(d->name);
    if (d->showstr_head) {
        GC_FREE(d->showstr_head);
        d->showstr_head = NULL;
        d->showstr_point = NULL;
    }
    GC_FREE(d->outbuf);
    INVALIDATE(d);
    d->next = descriptor_free;
    descriptor_free = d;
}

/* stuff for recycling gen_data */
GEN_DATA *gen_data_free = NULL;

GEN_DATA *new_gen_data(void) {
    static GEN_DATA gen_zero;
    GEN_DATA *gen;

    if (gen_data_free == NULL)
        gen = GC_MALLOC(sizeof(*gen));
    else {
        gen = gen_data_free;
        gen_data_free = gen_data_free->next;
    }
    *gen = gen_zero;
    VALIDATE(gen);
    return gen;
}

void free_gen_data(GEN_DATA *gen) {
    if (!IS_VALID(gen))
        return;

    INVALIDATE(gen);

    gen->next = gen_data_free;
    gen_data_free = gen;
}

/* stuff for recycling extended descs */
EXTRA_DESCR_DATA *extra_descr_free = NULL;

EXTRA_DESCR_DATA *new_extra_descr(void) {
    EXTRA_DESCR_DATA *ed;

    if (extra_descr_free == NULL)
        ed = GC_MALLOC(sizeof(*ed));
    else {
        ed = extra_descr_free;
        extra_descr_free = extra_descr_free->next;
    }

    ed->keyword = &str_empty[0];
    ed->description = &str_empty[0];
    VALIDATE(ed);
    return ed;
}

void free_extra_descr(EXTRA_DESCR_DATA *ed) {
    if (!IS_VALID(ed))
        return;

    free_string(ed->keyword);
    free_string(ed->description);
    INVALIDATE(ed);

    ed->next = extra_descr_free;
    extra_descr_free = ed;
}

/* stuff for recycling clan data */
CLAN_DATA *clan_free = NULL;

CLAN_DATA *new_clan(void) {
    static CLAN_DATA clan_zero;
    CLAN_DATA *clan;

    if (clan_free == NULL) {
        clan = GC_MALLOC(sizeof(*clan));
    } else {
        clan = clan_free;
        clan_free = clan_free->next;
    }

    *clan = clan_zero;

    VALIDATE(clan);

    return clan;
}

void free_clan(CLAN_DATA *clan) {
    if (!IS_VALID(clan))
        return;

    clear_string(&clan->name, NULL);
    clear_string(&clan->charter, NULL);
    clear_string(&clan->rules, NULL);
    INVALIDATE(clan);
    clan->next = clan_free;
    clan_free = clan;
    while (clan->to_match) {
        MERIT_TRACKER *temp = clan->to_match->next;
        free_merit(clan->to_match);
        clan->to_match = temp;
    }
}

/* stuff for recycling damage tracking */
CLAN_CHAR *clan_char_free = NULL;

CLAN_CHAR *new_clan_char(void) {
    static CLAN_CHAR cc_zero;
    CLAN_CHAR *cchar;

    if (clan_char_free == NULL)
        cchar = GC_MALLOC(sizeof(*cchar));
    else {
        cchar = clan_char_free;
        clan_char_free = clan_char_free->next;
    }

    *cchar = cc_zero;

    VALIDATE(cchar);

    return cchar;
}

void free_clan_char(CLAN_CHAR *cchar) {
    if (!IS_VALID(cchar))
        return;

    INVALIDATE(cchar);
    cchar->next = clan_char_free;
    clan_char_free = cchar;
    clear_string(&cchar->messages, NULL);
    while (cchar->delay_merit) {
        MERIT_TRACKER *temp = cchar->delay_merit->next;
        free_merit(cchar->delay_merit);
        cchar->delay_merit = temp;
    }
}

/* stuff for recycling damage tracking */
ALLIANCE_DATA *ally_free = NULL;

ALLIANCE_DATA *new_ally(void) {
    static ALLIANCE_DATA ad_zero;
    ALLIANCE_DATA *ally;

    if (ally_free == NULL)
        ally = GC_MALLOC(sizeof(*ally));
    else {
        ally = ally_free;
        ally_free = ally_free->next;
    }

    *ally = ad_zero;

    VALIDATE(ally);

    return ally;
}

void free_ally(ALLIANCE_DATA *ally) {
    if (!IS_VALID(ally))
        return;

    INVALIDATE(ally);
    ally->next = ally_free;
    ally_free = ally;
}

/* stuff for recycling damage tracking */
MERIT_TRACKER *merit_free = NULL;

MERIT_TRACKER *new_merit(void) {
    static MERIT_TRACKER mt_zero;
    MERIT_TRACKER *merit;

    if (merit_free == NULL)
        merit = GC_MALLOC(sizeof(*merit));
    else {
        merit = merit_free;
        merit_free = merit_free->next;
    }

    *merit = mt_zero;

    VALIDATE(merit);

    return merit;
}

void free_merit(MERIT_TRACKER *merit) {
    if (!IS_VALID(merit))
        return;

    INVALIDATE(merit);
    merit->next = merit_free;
    merit_free = merit;
}

/* stuff for recycling plan data */
PLAN_DATA *plan_free = NULL;

PLAN_DATA *new_plan(void) {
    static PLAN_DATA plan_zero;
    PLAN_DATA *plan;

    if (plan_free == NULL)
        plan = GC_MALLOC(sizeof(*plan));
    else {
        plan = plan_free;
        plan_free = plan_free->next;
    }

    *plan = plan_zero;

    VALIDATE(plan);
    plan->label = NULL;
    return plan;
}

void free_plan(PLAN_DATA *plan) {
    if (!IS_VALID(plan))
        return;

    clear_string(&plan->label, NULL);
    clear_string(&plan->name, NULL);
    clear_string(&plan->short_d, NULL);
    clear_string(&plan->long_d, NULL);
    clear_string(&plan->desc, NULL);
    clear_string(&plan->previewer, NULL);

    if (plan->exits != NULL) {
        free_p_exit(plan->exits);
        plan->exits = NULL;
    }

    INVALIDATE(plan);
    plan->next = plan_free;
    plan_free = plan;
}

/* stuff for recycling plan exit data */
PLAN_EXIT_DATA *p_exit_free = NULL;

PLAN_EXIT_DATA *new_p_exit(void) {
    int i;
    static PLAN_EXIT_DATA p_exit_zero;
    PLAN_EXIT_DATA *p_exit;

    if (p_exit_free == NULL)
        p_exit = GC_MALLOC(sizeof(*p_exit) * 6);
    else {
        p_exit = p_exit_free;
        p_exit_free = p_exit_free->next;
    }
    for (i = 0; i < 6; i++)
        p_exit[i] = p_exit_zero;

    VALIDATE(p_exit);
    return p_exit;
}

void free_p_exit(PLAN_EXIT_DATA *p_exit) {
    if (!IS_VALID(p_exit))
        return;

    INVALIDATE(p_exit);
    p_exit->next = p_exit_free;
    p_exit_free = p_exit;
}

/* stuff for recycling damage tracking */
DAMAGE_DATA *damage_free = NULL;

DAMAGE_DATA *new_damage(void) {
    static DAMAGE_DATA da_zero;
    DAMAGE_DATA *da;

    if (damage_free == NULL)
        da = GC_MALLOC(sizeof(*da));
    else {
        da = damage_free;
        damage_free = damage_free->next;
    }

    *da = da_zero;

    VALIDATE(da);
    return da;
}

void free_damage(DAMAGE_DATA *da) {
    if (!IS_VALID(da))
        return;

    INVALIDATE(da);
    clear_string(&da->source, NULL);
    da->next = damage_free;
    damage_free = da;
}

/* stuff for recycling affects */
AFFECT_DATA *affect_free = NULL;

AFFECT_DATA *new_affect(void) {
    static AFFECT_DATA af_zero;
    AFFECT_DATA *af;

    if (affect_free == NULL)
        af = GC_MALLOC(sizeof(*af));
    else {
        af = affect_free;
        affect_free = affect_free->next;
    }

    *af = af_zero;

    VALIDATE(af);
    return af;
}

void free_affect(AFFECT_DATA *af) {
    if (!IS_VALID(af))
        return;

    INVALIDATE(af);
    af->next = affect_free;
    affect_free = af;
}

/* MudTrader
*/

TRADE_DATA *trade_free = NULL;

TRADE_DATA *new_trade(void) {
    static TRADE_DATA trade_zero;
    TRADE_DATA *trade;

    if (trade_free == NULL)
        trade = GC_MALLOC(sizeof(*trade));
    else {
        trade = trade_free;
        trade_free = trade_free->next;
    }
    *trade = trade_zero;
    VALIDATE(trade);

    return trade;
}

void free_trade(TRADE_DATA *trade) {
    INVALIDATE(trade);

    trade->next = trade_free;
    trade_free = trade;
}

/* stuff for recycling objects */
OBJ_DATA *obj_free = NULL;

OBJ_DATA *new_obj(void) {
    static OBJ_DATA obj_zero;
    OBJ_DATA *obj;

    if (obj_free == NULL)
        obj = GC_MALLOC(sizeof(*obj));
    else {
        obj = obj_free;
        obj_free = obj_free->next;
    }
    *obj = obj_zero;
    VALIDATE(obj);

    return obj;
}

void free_obj(OBJ_DATA *obj) {
    AFFECT_DATA *paf, *paf_next;
    EXTRA_DESCR_DATA *ed, *ed_next;
    DAMAGE_DATA *ddata;

    if (!IS_VALID(obj))
        return;

    for (paf = obj->affected; paf != NULL; paf = paf_next) {
        paf_next = paf->next;
        free_affect(paf);
    }
    obj->affected = NULL;

    for (ed = obj->extra_descr; ed != NULL; ed = ed_next) {
        ed_next = ed->next;
        free_extra_descr(ed);
    }
    obj->extra_descr = NULL;

    for (ddata = obj->loot_track; ddata; ddata = obj->loot_track) {
        obj->loot_track = obj->loot_track->next;
        free_damage(ddata);
    }
    obj->loot_track = NULL;

    clear_string(&obj->name, NULL);
    clear_string(&obj->description, NULL);
    clear_string(&obj->short_descr, NULL);
    clear_string(&obj->owner, NULL);
    clear_string(&obj->material, NULL);
    if (obj->link_name) {
        free_string(obj->link_name);
        obj->link_name = NULL;
    }
    INVALIDATE(obj);

    obj->next = obj_free;
    obj_free = obj;
}

/* stuff for recyling characters */
CHAR_DATA *char_free = NULL;

CHAR_DATA *new_char(void) {
    static CHAR_DATA ch_zero;
    CHAR_DATA *ch;
    int i;

    if (char_free == NULL)
        ch = GC_MALLOC(sizeof(*ch));
    else {
        ch = char_free;
        char_free = char_free->next;
    }

    *ch = ch_zero;
    VALIDATE(ch);
    ch->name = str_dup("");        //&str_empty[0];
    ch->short_descr = str_dup(""); //&str_empty[0];
    ch->long_descr = str_dup("");  //&str_empty[0];
    ch->description = str_dup(""); //&str_empty[0];
    ch->prompt = NULL;             //str_dup("");//&str_empty[0];
    ch->logon = current_time;
    ch->lines = PAGELEN;
    for (i = 0; i < 4; i++)
        ch->armor[i] = 100;
    ch->position = POS_STANDING;
    ch->hit = 20;
    ch->max_hit = 20;
    ch->mana = 100;
    ch->max_mana = 100;
    ch->move = 100;
    ch->max_move = 100;
    for (i = 0; i < MAX_STATS; i++) {
        ch->perm_stat[i] = 13;
        ch->mod_stat[i] = 0;
    }

    return ch;
}

void free_char(CHAR_DATA *ch) {
    OBJ_DATA *obj;
    OBJ_DATA *obj_next;
    AFFECT_DATA *paf;
    AFFECT_DATA *paf_next;

    if (!IS_VALID(ch))
        return;

    if (IS_NPC(ch))
        mobile_count--;

    for (obj = ch->carrying; obj != NULL; obj = obj_next) {
        obj_next = obj->next_content;
        extract_obj(obj);
    }

    while (ch->flash_affected)
        flash_affect_remove(ch, ch->flash_affected, APPLY_BOTH);

    for (paf = ch->affected; paf != NULL; paf = paf_next) {
        paf_next = paf->next;
        affect_remove(ch, paf, APPLY_BOTH);
    }

    free_string(ch->name);
    free_string(ch->short_descr);
    free_string(ch->long_descr);
    free_string(ch->description);
    free_string(ch->prompt);

    if (ch->pnote != NULL)
        free_note(ch->pnote);

    if (ch->pcdata != NULL)
        free_pcdata(ch->pcdata);

    ch->next = char_free;
    char_free = ch;

    INVALIDATE(ch);
    return;
}

PC_DATA *pcdata_free = NULL;

PC_DATA *new_pcdata(void) {
    int alias;

    static PC_DATA pcdata_zero;
    PC_DATA *pcdata;
    static EDIT_DATA edit_zero;

    if (pcdata_free == NULL)
        pcdata = GC_MALLOC(sizeof(*pcdata));
    else {
        pcdata = pcdata_free;
        pcdata_free = pcdata_free->next;
    }

    *pcdata = pcdata_zero;
    pcdata->macro = NULL;

    for (alias = 0; alias < MAX_ALIAS; alias++) {
        pcdata->alias[alias] = NULL;
        pcdata->alias_sub[alias] = NULL;
    }

    pcdata->buffer = new_buf();

    pcdata->edit = edit_zero;
    pcdata->edit.per_flags =
        EDIT_DEFAULT_ROOM | EDIT_DEFAULT_OBJ | EDIT_DEFAULT_MOB |
        EDIT_CREATE_MINIMAL |
        EDIT_DOUBLE_DOOR; /* kris - take out after saving to char file */

    VALIDATE(pcdata);
    return pcdata;
}

void free_pcdata(PC_DATA *pcdata) {
    MACRO_DATA *macro, *temp;
    int alias;

    if (!IS_VALID(pcdata))
        return;

    free_string(pcdata->pwd);
    free_string(pcdata->bamfin);
    free_string(pcdata->bamfout);
    free_string(pcdata->title);
    free_string(pcdata->who_name);
    free_buf(pcdata->buffer);

    macro = pcdata->macro;

    while (macro) {
        temp = macro->next;
        free_macro(macro);
        macro = temp;
    }

    pcdata->macro = NULL;

    for (alias = 0; alias < MAX_ALIAS; alias++) {
        free_string(pcdata->alias[alias]);
        free_string(pcdata->alias_sub[alias]);
    }

    INVALIDATE(pcdata);
    pcdata->next = pcdata_free;
    pcdata_free = pcdata;

    return;
}

/* stuff for setting ids */
long last_pc_id;
long last_mob_id;

long get_pc_id(void) {
    int val;

    val = (current_time <= last_pc_id) ? last_pc_id + 1 : current_time;
    last_pc_id = val;
    return val;
}

long get_mob_id(void) {
    last_mob_id++;
    return last_mob_id;
}

/* procedures and constants needed for buffering */

BUFFER *buf_free = NULL;

/* buffer sizes */
const int buf_size[MAX_BUF_LIST] = {16,   32,   64,   128,  256,
                                    1024, 2048, 4096, 8192, 16384};

/* local procedure for finding the next acceptable size */
/* -1 indicates out-of-boundary error */
int get_size(int val) {
    int i;

    for (i = 0; i < MAX_BUF_LIST; i++)
        if (buf_size[i] >= val) {
            return buf_size[i];
        }

    return -1;
}

BUFFER *new_buf() {
    BUFFER *buffer;

    if (buf_free == NULL)
        buffer = GC_MALLOC(sizeof(*buffer));
    else {
        buffer = buf_free;
        buf_free = buf_free->next;
    }

    buffer->next = NULL;
    buffer->state = BUFFER_SAFE;
    buffer->size = get_size(BASE_BUF);

    buffer->string = GC_MALLOC(buffer->size);
    buffer->string[0] = '\0';
    VALIDATE(buffer);

    return buffer;
}

BUFFER *new_buf_size(int size) {
    BUFFER *buffer;

    if (buf_free == NULL)
        buffer = GC_MALLOC(sizeof(*buffer));
    else {
        buffer = buf_free;
        buf_free = buf_free->next;
    }

    buffer->next = NULL;
    buffer->state = BUFFER_SAFE;
    buffer->size = get_size(size);
    if (buffer->size == -1) {
        bug("new_buf: buffer size %d too large.", size);
        exit(1);
    }
    buffer->string = GC_MALLOC(buffer->size);
    buffer->string[0] = '\0';
    VALIDATE(buffer);

    return buffer;
}

void free_buf(BUFFER *buffer) {
    if (!IS_VALID(buffer))
        return;

    GC_FREE(buffer->string);
    buffer->string = NULL;
    buffer->size = 0;
    buffer->state = BUFFER_FREED;
    INVALIDATE(buffer);

    buffer->next = buf_free;
    buf_free = buffer;
}

bool add_buf(BUFFER *buffer, char *string) {
    int len;
    char *oldstr;
    int oldsize;

    oldstr = buffer->string;
    oldsize = buffer->size;

    if (buffer->state == BUFFER_OVERFLOW) /* don't waste time on bad strings! */
        return false;

    len = strlen(buffer->string) + strlen(string) + 1;

    while (len >= buffer->size) /* increase the buffer size */
    {
        buffer->size = get_size(buffer->size + 1);
        {
            if (buffer->size == -1) /* overflow */
            {
                buffer->size = oldsize;
                buffer->state = BUFFER_OVERFLOW;
                bug("buffer overflow past size %d", buffer->size);
                return false;
            }
        }
    }

    if (buffer->size != oldsize) {
        buffer->string = GC_MALLOC(buffer->size);

        strcpy(buffer->string, oldstr);
        GC_FREE(oldstr);
    }

    strcat(buffer->string, string);
    return true;
}

void clear_buf(BUFFER *buffer) {
    buffer->string[0] = '\0';
    buffer->state = BUFFER_SAFE;
}

char *buf_string(BUFFER *buffer) { return buffer->string; }

EXIT_DATA *exit_free = NULL;

EXIT_DATA *new_exit() {
    EXIT_DATA *exit;
    static EXIT_DATA z_exit;

    if (exit_free == NULL) {
        exit = GC_MALLOC(sizeof(*exit));
    } else {
        exit = exit_free;
        exit_free = exit_free->next;
    }

    exit->u1.to_room = NULL;
    *exit = z_exit;
    return exit;
}

void free_exit(EXIT_DATA *exit) {
    exit->next = exit_free;
    exit_free = exit;
}

RESET_DATA *reset_free = NULL;

RESET_DATA *new_reset() {
    RESET_DATA *reset;
    static RESET_DATA z_reset;

    if (reset_free == NULL) {
        reset = GC_MALLOC(sizeof(RESET_DATA));
    } else {
        reset = reset_free;
        reset_free = reset_free->next;
    }

    *reset = z_reset;
    return reset;
}

void free_reset(RESET_DATA *reset) {
    reset->next = reset_free;
    reset_free = reset;
}

AREA_DATA *new_area() {
    AREA_DATA *area;
    static AREA_DATA z_area;

    area = GC_MALLOC(sizeof(AREA_DATA));

    *area = z_area;
    return area;
}

LINE_EDIT_DATA *edit_free = NULL;

LINE_EDIT_DATA *new_edit() {
    LINE_EDIT_DATA *edit;

    if (edit_free == NULL) {
        edit = GC_MALLOC(sizeof(LINE_EDIT_DATA));
    } else {
        edit = edit_free;
        edit_free = edit_free->next;
    }

    return edit;
}

void free_edit(LINE_EDIT_DATA *edit) {
    edit->next = edit_free;
    edit_free = edit;
}

LINE_DATA *line_free = NULL;

LINE_DATA *new_line_data() {
    LINE_DATA *line;

    if (line_free == NULL) {
        line = GC_MALLOC(sizeof(LINE_DATA));
    } else {
        line = line_free;
        line_free = line_free->next;
    }

    return line;
}

void free_line_data(LINE_DATA *line) {
    line->next = line_free;
    line_free = line;
}

MACRO_DATA *macro_free;

MACRO_DATA *new_macro() {
    MACRO_DATA *macro;
    static MACRO_DATA z_macro;

    if (macro_free == NULL) {
        macro = GC_MALLOC(sizeof(MACRO_DATA));
    } else {
        macro = macro_free;
        macro_free = macro_free->next;
    }

    *macro = z_macro;
    return macro;
}

void free_macro(MACRO_DATA *macro) {
    if (macro->name)
        free_string(macro->name);
    if (macro->text)
        free_string(macro->text);

    macro->name = NULL;
    macro->text = NULL;

    macro->next = macro_free;
    macro_free = macro;
}

VNUM_RANGE_DATA *range_free;

VNUM_RANGE_DATA *new_range() {
    VNUM_RANGE_DATA *range;
    static VNUM_RANGE_DATA z_range;

    if (range_free == NULL) {
        range = GC_MALLOC(sizeof(VNUM_RANGE_DATA));
    } else {
        range = range_free;
        range_free = range_free->next;
    }

    *range = z_range;
    return range;
}

void free_range(VNUM_RANGE_DATA *range) {
    range->min = 0;
    range->max = 0;

    range->next = range_free;
    range_free = range;
}
