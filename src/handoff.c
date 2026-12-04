#include <sys/types.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "types.h"
#include "character.h"
#include "comm.h"
#include "handoff.h"
#include "db.h"
#include "string_util.h"
#include "recycle.h"
#include "save.h"

#define HANDOFF_TOKEN_LENGTH 32
#define HANDOFF_MAX_AGE 900

static bool frozen;
static char used_tokens[1024][HANDOFF_TOKEN_LENGTH + 1];
static size_t used_count;

static bool handoff_path(char *path, size_t size, const char *name) {
    const char *dir = getenv("MHS_HANDOFF_DIR");
    if (!dir || !*dir)
        return false;
    int len = snprintf(path, size, "%s/%s", dir, name);
    return len >= 0 && (size_t)len < size;
}

/* The proxy writes the peer record before opening its game connection. */
void handoff_client_address(DESCRIPTOR_DATA *d) {
    char filename[128], path[1024], client[INET6_ADDRSTRLEN];
    unsigned char address[sizeof(struct in6_addr)];
    unsigned int port;
    if (!d->host ||
        snprintf(filename, sizeof(filename), "peers/%s_%d", d->host, d->port) >=
            (int)sizeof(filename) ||
        !handoff_path(path, sizeof(path), filename))
        return;
    FILE *fp = fopen(path, "r");
    if (!fp)
        return;
    bool valid = fscanf(fp, "%45s %u", client, &port) == 2 && port > 0 &&
                 port <= 65535 &&
                 (inet_pton(AF_INET, client, address) == 1 ||
                  inet_pton(AF_INET6, client, address) == 1);
    fclose(fp);
    unlink(path);
    if (!valid)
        return;
    d->proxy_port = d->port;
    d->port = (int)port;
    str_free(d->host);
    d->host = str_dup(client);
}

static bool random_token(char token[HANDOFF_TOKEN_LENGTH + 1]) {
    unsigned char bytes[HANDOFF_TOKEN_LENGTH / 2];
    static const char hex[] = "0123456789abcdef";
    FILE *random = fopen("/dev/urandom", "rb");
    if (!random)
        return false;
    bool ok = fread(bytes, 1, sizeof(bytes), random) == sizeof(bytes);
    if (fclose(random) != 0)
        ok = false;
    if (!ok)
        return false;
    for (size_t i = 0; i < sizeof(bytes); i++) {
        token[2 * i] = hex[bytes[i] >> 4];
        token[2 * i + 1] = hex[bytes[i] & 15];
    }
    token[HANDOFF_TOKEN_LENGTH] = '\0';
    return true;
}

static void mark_failed(const char *directory) {
    char path[1024];
    if (snprintf(path, sizeof(path), "%s/failed", directory) >=
        (int)sizeof(path))
        return;
    FILE *fp = fopen(path, "w");
    if (fp)
        fclose(fp);
}

bool handoff_poll(const char *player_directory) {
    char request[1024], temporary[1024], manifest[1024];
    if (frozen)
        return true;
    if (!handoff_path(request, sizeof(request), "request") ||
        access(request, F_OK) != 0)
        return false;
    const char *directory = getenv("MHS_HANDOFF_DIR");
    unlink(request);
    if (!handoff_path(temporary, sizeof(temporary), "sessions.tmp") ||
        !handoff_path(manifest, sizeof(manifest), "sessions")) {
        mark_failed(directory);
        return false;
    }
    int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) {
        mark_failed(directory);
        return false;
    }
    FILE *fp = fdopen(fd, "w");
    if (!fp) {
        close(fd);
        unlink(temporary);
        mark_failed(directory);
        return false;
    }
    bool ok = true;
    /* Link-dead players remain in the world and can change after disconnecting. */
    for (CHAR_DATA *ch = char_list; ch; ch = ch->next) {
        if (!IS_NPC(ch) && !ch->desc && !save_char_obj(ch)) {
            ok = false;
            break;
        }
    }
    for (DESCRIPTOR_DATA *d = descriptor_list; ok && d; d = d->next) {
        CHAR_DATA *ch = d->original ? d->original : d->character;
        if ((d->connected == CON_PLAYING || d->connected == CON_EDITOR) && ch &&
            !IS_NPC(ch)) {
            if (!save_char_obj(ch)) {
                ok = false;
                break;
            }
            if (d->proxy_port) {
                char token[HANDOFF_TOKEN_LENGTH + 1];
                if (!random_token(token) ||
                    fprintf(fp, "%d %s %s\n", d->proxy_port, token, ch->name) <
                        0) {
                    ok = false;
                    break;
                }
            }
        } else if (d->proxy_port &&
                   fprintf(fp, "%d - -\n", d->proxy_port) < 0) {
            ok = false;
            break;
        }
    }
    if (ferror(fp))
        ok = false;
    if (fclose(fp) != 0)
        ok = false;
    if (ok && !save_pits_for_handoff(player_directory))
        ok = false;
    if (ok && rename(temporary, manifest) != 0)
        ok = false;
    if (!ok) {
        unlink(temporary);
        mark_failed(directory);
        return false;
    }
    frozen = true;
    return true;
}

bool handoff_restore(DESCRIPTOR_DATA *d, const char *token) {
    char path[1024], name[MAX_INPUT_LENGTH],
        saved_token[HANDOFF_TOKEN_LENGTH + 1];
    struct stat info;
    int port;
    if (strlen(token) != HANDOFF_TOKEN_LENGTH || used_count >= 1024 ||
        !handoff_path(path, sizeof(path), "sessions") ||
        stat(path, &info) != 0 || time(NULL) - info.st_mtime > HANDOFF_MAX_AGE)
        return false;
    for (size_t i = 0; i < used_count; i++)
        if (!strcmp(used_tokens[i], token))
            return false;
    FILE *fp = fopen(path, "r");
    if (!fp)
        return false;
    bool found = false;
    while (fscanf(fp, "%d %32s %255s", &port, saved_token, name) == 3) {
        if (!strcmp(token, saved_token)) {
            found = true;
            break;
        }
    }
    fclose(fp);
    if (!found)
        return false;
    for (CHAR_DATA *ch = char_list; ch; ch = ch->next)
        if (!IS_NPC(ch) && str_cmp(ch->name, name))
            return false;
    if (!load_char_obj(d, name)) {
        if (d->character) {
            free_char(d->character);
            d->character = NULL;
        }
        return false;
    }
    strcpy(used_tokens[used_count++], token);
    return true;
}
