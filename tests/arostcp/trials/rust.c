#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
struct ifaddrs { struct ifaddrs *ifa_next; char *ifa_name; };
int getifaddrs(struct ifaddrs **p) { *p = calloc(1, sizeof(**p)); (*p)->ifa_name = "other"; return 0; }
void freeifaddrs(struct ifaddrs *p) { int n = 0; for (; p; p = p->ifa_next) n++; printf("other's free, %d entries\n", n); }
void rust_consume(struct ifaddrs *p) { printf("consumer got %s; ", p->ifa_name); freeifaddrs(p); }
