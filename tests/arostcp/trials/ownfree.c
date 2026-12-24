#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <ifaddrs.h>
void freeifaddrs(struct ifaddrs *p) { int n = 0; for (; p; p = p->ifa_next) n++; printf("own free, %d entries; ", n); }
int main(void) { struct ifaddrs *l = 0; int r = getifaddrs(&l); printf("%d errno %d; ", r, r ? errno : 0); freeifaddrs(l); printf("\n"); return 0; }
