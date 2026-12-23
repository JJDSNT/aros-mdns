/* fionread - AT-M06: what FIONREAD and SIOCATMARK write, by IoctlSocket() (a
 * long, its contract) and by ioctl() (an int), given a 32-bit variable. */
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <proto/exec.h>
#include <proto/bsdsocket.h>

#include "work.h"

struct Library *SocketBase;

static void show(const char *what, int r, const LONG *v)
{
    printf("%-26s result %2d, value %d, the 4 bytes after it %s\n", what, r, (int)v[0],
           v[1] == 0x5a5a5a5a ? "kept" : "OVERWRITTEN");
}

int main(void)
{
    LONG v[2];
    int s;

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    s = socket(AF_INET, SOCK_STREAM, 0);
    WORK_NEED("a socket", s >= 0);
    WORK_PLAN("requests", 4);
#define TRY(what, call) v[0] = v[1] = 0x5a5a5a5a; show(what, call, v)
    TRY("IoctlSocket(FIONREAD)", IoctlSocket(s, FIONREAD, (char *)v));
    TRY("IoctlSocket(SIOCATMARK)", IoctlSocket(s, SIOCATMARK, (char *)v));
    TRY("ioctl(FIONREAD)", ioctl(s, FIONREAD, v));
    TRY("ioctl(SIOCATMARK)", ioctl(s, SIOCATMARK, v));
    printf("sizeof(long) %d\n", (int)sizeof(long));
    CloseSocket(s);
    CloseLibrary(SocketBase);
    WORK_DONE("requests", 4);
    WORK_END();
    return 0;
}
