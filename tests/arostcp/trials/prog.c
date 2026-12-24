#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <ifaddrs.h>
int other_thing(void);
int main(void) { struct ifaddrs *l; int r = getifaddrs(&l); printf("getifaddrs() %d, first %s\n", r, r == 0 && l->ifa_name ? l->ifa_name : "(none: the other's)"); other_thing(); freeifaddrs(l); return 0; }
