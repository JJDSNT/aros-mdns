/* afterclose N [BYTES] - AT-P01, AT-P02: N loopback connections, each carrying
 * BYTES and read whole, are closed; what do the next ones find? A transfer of
 * 1 MB and 50 connections, at once and every 10 s, until all is well. */
#include "socktest.h"
#include "work.h"
#include <stdlib.h>
#include <sys/time.h>

struct Library *SocketBase;

static int connections(int n)
{
    int i, ok = 0;

    for (i = 0; i < n; i++) {
        int c = -1, s = -1;

        if (st_tcp_pair(AF_INET, &c, &s) == 0) {
            ok++;
            CloseSocket(c);
            CloseSocket(s);
        }
    }
    return ok;
}

int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 400, bytes = argc > 2 ? atoi(argv[2]) : 1000, i, made = 0, whole = 0;
    ULONG before;
    struct timeval t0, t;

    SocketBase = OpenLibrary("bsdsocket.library", 3);
    WORK_PLAN("connect", n);
    WORK_PLAN("carry", n);
    WORK_ATLEAST("observe", 1);
    before = AvailMem(MEMF_ANY);
    gettimeofday(&t0, NULL);
    for (i = 0; i < n; i++) {
        int c = -1, s = -1;

        if (st_tcp_pair(AF_INET, &c, &s) != 0)
            continue;
        made++;
        whole += st_oneway(c, s, bytes) == 0;
        CloseSocket(c);
        CloseSocket(s);
    }
    gettimeofday(&t, NULL);
    printf("%d asked, %d made, %d carried %d bytes, in %ld s; memory less by %ld KB\n", n, made, whole, bytes,
           (long)(t.tv_sec - t0.tv_sec), ((long)before - (long)AvailMem(MEMF_ANY)) / 1024);
    fflush(stdout);
    WORK_DONE("connect", made);
    WORK_DONE("carry", whole);
    for (i = 0; i <= 80; i += 10) {
        int c = -1, s = -1, r = -1, k;

        if (st_tcp_pair(AF_INET, &c, &s) == 0) {
            r = st_oneway(c, s, 1000000);
            CloseSocket(c);
            CloseSocket(s);
        }
        k = connections(50);
        printf("%2d s after: 1 MB %s, %d of 50 connections; memory less by %ld KB\n", i, r == 0 ? "whole" : "BROKEN", k,
               ((long)before - (long)AvailMem(MEMF_ANY)) / 1024);
        fflush(stdout);
        if (r == 0 && k == 50)
            break;
        Delay(500);
    }
    WORK_DONE("observe", i / 10 + (i <= 80));
    WORK_END();
    CloseLibrary(SocketBase);
    return 0;
}
