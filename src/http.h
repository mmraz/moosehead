#pragma once

void start_http_thread(int port);
void close_http_socket();

void lock_http_world(void);
void unlock_http_world(void);
