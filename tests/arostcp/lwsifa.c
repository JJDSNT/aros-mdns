/* lwsifa - AT-M06: libwebsockets' own getifaddrs() (lib/misc/getifaddrs.c, not
 * kept here), which lists interfaces with ioctl(), unchanged but for its
 * allocator, which refuses more than 1 MB. Built with
 * LWS_HAVE_STRUCT_SOCKADDR_SA_LEN, which its configuration finds here. */
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <proto/exec.h>
#include "getifaddrs.h"

struct Library *SocketBase;
int largest;

int main(void)
{
    struct ifaddrs *l = NULL, *p;
    int r;

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    r = getifaddrs(&l);
    printf("getifaddrs() %d, errno %d, largest buffer asked for %d\n", r, r ? errno : 0, largest);
    if (r == 0)
        for (p = l; p != NULL; p = p->ifa_next)
            printf("  %s flags %x family %d\n", p->ifa_name, p->ifa_flags, p->ifa_addr->sa_family);
    CloseLibrary(SocketBase);
    return 0;
}
