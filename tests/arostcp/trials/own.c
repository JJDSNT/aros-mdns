#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <ifaddrs.h>
int getifaddrs(struct ifaddrs **p) { *p = 0; return 0; }
void freeifaddrs(struct ifaddrs *p) { }
int main(void) { struct ifaddrs *l; char n[IFNAMSIZ];
 printf("own getifaddrs %d %p; lo0 index %u, name of it %s\n", getifaddrs(&l), l, if_nametoindex("lo0"), if_indextoname(if_nametoindex("lo0"), n)); return 0; }
