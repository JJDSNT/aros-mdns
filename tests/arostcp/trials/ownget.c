#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <ifaddrs.h>
int getifaddrs(struct ifaddrs **p) { *p = calloc(1, sizeof(**p)); (*p)->ifa_next = calloc(1, sizeof(**p)); return 0; }
int main(void) { struct ifaddrs *l; getifaddrs(&l); freeifaddrs(l); printf("own get, library's free: no crash, 2nd entry left\n"); return 0; }
