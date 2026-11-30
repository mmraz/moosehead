#include "../src/dns.h"
#include <stdio.h>
#include "../src/recycle.h"
extern DNS_DATA *dns_list;

void run_dns_tests(void) {
    DNS_DATA *old = dns_list;
    dns_list = NULL;
    FILE *fp = tmpfile();
    if (!fp) {
        fail("DNS cache entries load through the end of the file");
        dns_list = old;
        return;
    }
    fputs("first.example\nsecond.example", fp);
    rewind(fp);
    load_dns_file(fp);
    ok(dns_list && dns_list->next && !dns_list->next->next &&
           !strcmp(dns_list->name, "first.example") &&
           !strcmp(dns_list->next->name, "second.example"),
       "DNS cache entries load through the end of the file");
    fclose(fp);
    while (dns_list) {
        DNS_DATA *next = dns_list->next;
        free_dns(dns_list);
        dns_list = next;
    }
    dns_list = old;
}
