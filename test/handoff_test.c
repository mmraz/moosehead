#include <sys/stat.h>
#include <stdio.h>
#include "../src/character.h"
#include "../src/comm.h"
#include <sys/wait.h>
#include <unistd.h>
#include "../src/handoff.h"
#include "../src/db.h"

static int handoff_test_case(int mode) {
    bool fail_save = mode == 1 || mode == 2;
    char dir[] = "/tmp/mhs-handoff-XXXXXX", request[128], result[128],
         line[128] = {0};
    if (!mkdtemp(dir) || setenv("MHS_HANDOFF_DIR", dir, 1) != 0)
        return 2;
    snprintf(request, sizeof(request), "%s/request", dir);
    FILE *fp = fopen(request, "w");
    if (!fp)
        return 2;
    fclose(fp);
    DESCRIPTOR_DATA descriptor = {0};
    CHAR_DATA invalid_character = {0};
    descriptor.port = 12345;
    descriptor.proxy_port = mode == 3 ? 0 : 12345;
    descriptor.connected = mode == 1 ? CON_PLAYING : CON_GET_NAME;
    descriptor.character = mode == 1 ? &invalid_character : NULL;
    descriptor_list = &descriptor;
    char_list = NULL;
    object_list = NULL;
    char missing[160];
    snprintf(missing, sizeof(missing), "%s/missing", dir);
    bool frozen = handoff_poll(mode == 2 ? missing : dir);
    snprintf(result, sizeof(result), "%s/%s", dir,
             fail_save ? "failed" : "sessions");
    fp = fopen(result, "r");
    bool exists = fp != NULL;
    if (fp) {
        if (!fail_save && !fgets(line, sizeof(line), fp))
            line[0] = '\0';
        fclose(fp);
    }
    bool ok = fail_save
                  ? !frozen && exists
                  : frozen && exists &&
                        (mode == 3 ? !*line : !strcmp(line, "12345 - -\n"));
    unlink(request);
    unlink(result);
    char pits[128];
    snprintf(pits, sizeof(pits), "%s/pits.save", dir);
    unlink(pits);
    rmdir(dir);
    return ok ? 0 : 1;
}

static int run_handoff_case(int mode) {
    fflush(stdout);
    fflush(stderr);
    pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        if (!freopen("/dev/null", "w", stderr))
            _exit(3);
        _exit(handoff_test_case(mode));
    }
    int status;
    if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
        return -1;
    return WEXITSTATUS(status);
}

static int client_address_case(void) {
    char dir[] = "/tmp/mhs-peer-XXXXXX", peers[128], record[192];
    if (!mkdtemp(dir) || setenv("MHS_HANDOFF_DIR", dir, 1) != 0)
        return 2;
    snprintf(peers, sizeof(peers), "%s/peers", dir);
    if (mkdir(peers, 0700) != 0)
        return 2;
    snprintf(record, sizeof(record), "%s/192.0.2.2_12345", peers);
    FILE *fp = fopen(record, "w");
    if (!fp)
        return 2;
    fputs("198.51.100.12 54321\n", fp);
    fclose(fp);
    DESCRIPTOR_DATA d = {0};
    d.host = str_dup("192.0.2.2");
    d.port = 12345;
    handoff_client_address(&d);
    bool ok = !strcmp(d.host, "198.51.100.12") && d.port == 54321 &&
              d.proxy_port == 12345 && access(record, F_OK) != 0;
    free_string(d.host);
    rmdir(peers);
    rmdir(dir);
    return ok ? 0 : 1;
}

static int run_client_address_case(void) {
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0)
        _exit(client_address_case());
    int status;
    if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
        return -1;
    return WEXITSTATUS(status);
}

void run_handoff_tests(void) {
    ok(run_client_address_case() == 0,
       "proxy connections retain the player address for site rules");
    ok(run_handoff_case(0) == 0,
       "handoff restarts a character-creation session at login");
    ok(run_handoff_case(1) == 0,
       "handoff does not freeze the game when a player save fails");
    ok(run_handoff_case(2) == 0,
       "handoff does not freeze the game when storage cannot be saved");
    ok(run_handoff_case(3) == 0,
       "direct connections cannot be confused with proxy sessions");
}
