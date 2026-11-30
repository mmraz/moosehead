#include <pthread.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <string.h>
#include "../src/comm.h"

void handle_client(int client_fd);

static void *serve_test_client(void *arg) {
    int fd = *(int *)arg;
    handle_client(fd);
    return NULL;
}

static void http_test_request(const char *request, char *response,
                              size_t size) {
    int pair[2];
    pthread_t thread;
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, pair) != 0)
        return;
    pthread_create(&thread, NULL, serve_test_client, &pair[1]);
    if (write(pair[0], request, strlen(request)) < 0) {
        close(pair[0]);
        pthread_join(thread, NULL);
        return;
    }
    shutdown(pair[0], SHUT_WR);
    size_t used = 0;
    ssize_t n;
    while (used < size - 1 &&
           (n = read(pair[0], response + used, size - 1 - used)) > 0)
        used += (size_t)n;
    response[used] = '\0';
    close(pair[0]);
    pthread_join(thread, NULL);
}

void test_http_help_missing_query_value() {
    char response[2048] = {0};
    http_test_request("GET /help?query HTTP/1.1\r\n\r\n", response,
                      sizeof(response));
    ok(strstr(response, "Must have only one query parameter") != NULL,
       "help query without a value returns an error");
}

void test_http_build_response() {
    char response[2048] = {0};
    build_version = "test-build";
    http_test_request("GET /build HTTP/1.1\r\n\r\n", response,
                      sizeof(response));
    ok(strstr(response, "test-build") != NULL,
       "build endpoint returns the build version");
}

void test_http_waits_for_fragmented_headers() {
    int pair[2];
    pthread_t thread;
    char response[2048] = {0};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, pair) != 0) {
        fail("create fragmented HTTP connection");
        return;
    }
    pthread_create(&thread, NULL, serve_test_client, &pair[1]);
    const char *first = "GET /build HTTP/1.1\r\n";
    const char *second = "Host: localhost\r\n\r\n";
    bool success =
        write(pair[0], first, strlen(first)) == (ssize_t)strlen(first);
    struct pollfd pfd = {.fd = pair[0], .events = POLLIN};
    success = success && poll(&pfd, 1, 150) == 0;
    if (success) {
        success =
            write(pair[0], second, strlen(second)) == (ssize_t)strlen(second);
        if (success) {
            ssize_t n = read(pair[0], response, sizeof(response) - 1);
            success = n > 0 && strstr(response, "test-build") != NULL;
        }
    }
    close(pair[0]);
    pthread_join(thread, NULL);
    ok(success, "HTTP waits for fragmented headers before responding");
}

void test_http_idle_connection_times_out() {
    int pair[2];
    pthread_t thread;
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, pair) != 0) {
        fail("create idle HTTP connection");
        return;
    }
    pthread_create(&thread, NULL, serve_test_client, &pair[1]);
    struct pollfd pfd = {.fd = pair[0], .events = POLLIN};
    int ready = poll(&pfd, 1, 4000);
    ok(ready > 0, "an idle HTTP connection is closed within the deadline");
    close(pair[0]);
    pthread_join(thread, NULL);
}

void run_http_tests() {
    test_http_help_missing_query_value();
    test_http_build_response();
    test_http_waits_for_fragmented_headers();
    test_http_idle_connection_times_out();
}
