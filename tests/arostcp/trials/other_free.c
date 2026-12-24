/* as Rust's std for AROS: a walk, every entry an allocation of its own */
#include <stdio.h>
#include <sys/types.h>
#include <ifaddrs.h>
int other_thing(void) { return 1; }
void freeifaddrs(struct ifaddrs *p) { int n = 0; for (; p; p = p->ifa_next) n++; printf("the OTHER freeifaddrs(), %d frees of its own\n", n); }
