/* getifa-bsd - FreeBSD's own getifaddrs() (lib/libc/net/getifaddrs.c of
 * stable/8, the last to ask for NET_RT_IFLIST; not kept here: -DBSD='"path"')
 * reading this stack's sysctl, beside libnet.a's: the two lists must be the
 * same, field by field. An empty namespace.h and un-namespace.h are needed. */
#include <sys/types.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <net/if_dl.h>
#include <net/route.h>
#include <sys/sysctl.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ifaddrs.h>
#include <proto/exec.h>
#include <defines/miami.h>

static struct Library *MiamiBase;

static int sysctl(int *name, unsigned n, void *old, size_t *oldlen, void *new, size_t newlen)
{
    LONG len = old != NULL ? (LONG)*oldlen : 0;
    int e = MiamiSysCtl((LONG *)name, n, old, &len, new, newlen, 0);

    *oldlen = len;
    errno = e;
    return e != 0 ? -1 : 0;
}

#define ALIGNBYTES (sizeof(long) - 1)
#define getifaddrs bsd_getifaddrs
#define freeifaddrs bsd_freeifaddrs
#define __FreeBSD__ 8         /* it fills in ifa_data then */
#include BSD
#undef __FreeBSD__
#undef getifaddrs
#undef freeifaddrs

static int same(const struct sockaddr *a, const struct sockaddr *b)
{
    return a == NULL || b == NULL ? a == b : a->sa_len == b->sa_len && memcmp(a, b, a->sa_len) == 0;
}

int main(void)
{
    struct ifaddrs *ours, *theirs, *a, *b;
    int n = 0, bad = 0;

    MiamiBase = OpenLibrary((CONST_STRPTR)"miami.library", 0);
    if (getifaddrs(&ours) != 0 || bsd_getifaddrs(&theirs) != 0) {
        printf("FAIL errno %d\n", errno);
        return 20;
    }
    for (a = ours, b = theirs; a != NULL && b != NULL; a = a->ifa_next, b = b->ifa_next, n++) {
        int ok = strcmp(a->ifa_name, b->ifa_name) == 0 && a->ifa_flags == b->ifa_flags &&
                 same(a->ifa_addr, b->ifa_addr) && same(a->ifa_netmask, b->ifa_netmask) &&
                 same(a->ifa_dstaddr, b->ifa_dstaddr) && (a->ifa_data == NULL) == (b->ifa_data == NULL) &&
                 (a->ifa_data == NULL || ((struct if_data *)a->ifa_data)->ifi_mtu ==
                                         ((struct if_data *)b->ifa_data)->ifi_mtu);

        printf("%s family %d flags %x mask %s other %s data %s: %s\n", a->ifa_name, a->ifa_addr->sa_family,
               a->ifa_flags, a->ifa_netmask ? "yes" : "-", a->ifa_dstaddr ? "yes" : "-",
               a->ifa_data ? "yes" : "-", ok ? "same" : "DIFFERENT");
        bad += !ok;
    }
    printf("%s: %d entries, %d different, %s\n", n > 0 && !bad && a == b ? "PASS" : "FAIL", n, bad,
           a == b ? "same length" : "NOT the same length");
    freeifaddrs(ours);
    bsd_freeifaddrs(theirs);
    CloseLibrary(MiamiBase);
    return 0;
}
