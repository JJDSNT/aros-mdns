/* ifaown - AT-M25: getifaddrs() with and without the guard of
 * getifa-guard.patch: the guard and who owns the memory: 200 lists made and freed, NULL freed, a list
 * freed by another task, memory at the end; if_nameindex() beside a foreign pair */
#include <stdio.h>
#include "work.h"
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dostags.h>
static struct ifaddrs *volatile given; static volatile int done;
static void other(void) { freeifaddrs(given); done = 1; }

#ifdef OWNGET                   /* the program has its own getifaddrs(), and our freeifaddrs() */
#include <stdlib.h>
int getifaddrs(struct ifaddrs **p) { *p = calloc(1, sizeof(**p)); (*p)->ifa_next = calloc(1, sizeof(**p)); return 0; }
#endif
#ifdef OWNPAIR                  /* and both of its own */
void freeifaddrs(struct ifaddrs *p) { while (p) { struct ifaddrs *n = p->ifa_next; free(p); p = n; } }
#endif
#ifdef OWNFREE                  /* its own freeifaddrs() only */
static int freed;
void freeifaddrs(struct ifaddrs *p) { if (p) freed++; }
#endif
int main(void)
{
    struct ifaddrs *l; struct if_nameindex *ni; int i, bad = 0; ULONG m;
    freeifaddrs(NULL);
    for (i = 0; i < 20; i++) { if (getifaddrs(&l)) bad++; else freeifaddrs(l); }
    m = AvailMem(MEMF_ANY);
    for (i = 0; i < 200; i++) { if (getifaddrs(&l)) bad++; else freeifaddrs(l); }
    WORK_PLAN("lists", 200);
    WORK_DONE("lists", i);
    printf("200 lists, %d failed, memory less by %ld; ", bad, (long)m - (long)AvailMem(MEMF_ANY));
    if (getifaddrs(&l) == 0) {
        given = l;
        CreateNewProcTags(NP_Entry, (IPTR)other, NP_Name, (IPTR)"freer", TAG_DONE);
        for (i = 0; i < 100 && !done; i++) Delay(2);
        printf("freed by another task %d; ", done);
    } else printf("errno %d; ", errno);
    ni = if_nameindex(); printf("if_nameindex %s; ", ni ? ni[0].if_name : "none"); if (ni) if_freenameindex(ni);
    printf("if_nametoindex(lo0) %d\n", (int)if_nametoindex("lo0"));
    WORK_END();
    return 0;
}
