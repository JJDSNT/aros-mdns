#include <stdlib.h>
#include <sys/types.h>
#include <ifaddrs.h>
int getifaddrs(struct ifaddrs **p) { *p = calloc(1, sizeof(**p)); return 0; }
