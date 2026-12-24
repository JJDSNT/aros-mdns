/* no header: as a foreign function interface declares them */
#include <stdio.h>
extern int getifaddrs(void **); extern void freeifaddrs(void *);
int main(void) { void *l = 0; int r = getifaddrs(&l); printf("ffi %d %s\n", r, l ? "list" : "none"); freeifaddrs(l); return 0; }
