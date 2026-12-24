#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <ifaddrs.h>
int other_thing(void);
int main(void) { struct ifaddrs *l = 0; int r = getifaddrs(&l); printf("%d errno %d first %s; ", r, r ? errno : 0, l && l->ifa_name ? l->ifa_name : "-"); other_thing(); freeifaddrs(l); printf("\n"); return 0; }
