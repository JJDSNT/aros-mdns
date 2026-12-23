/* tcpbench - AT-P01: what a TCP segment and a connection cost, over the
 * loopback, for IPv4 and IPv6: 40000 one-byte messages there and back (a
 * segment each, so the header's cost shows if anywhere), 256 MB one way, and
 * 400 connections opened and closed. Compare stacks of the same build, runs
 * taken in turn; one number alone says nothing. */
#include "socktest.h"
#include "work.h"
#include <devices/timer.h>
#include <proto/timer.h>
#include <sys/time.h>

struct Library *SocketBase;
#define ROUNDS  40000
#define MB      256
#define CONNS   400

static double now(void)
{
    struct timeval t;

    gettimeofday(&t, NULL);
    return t.tv_sec + t.tv_usec / 1e6;
}

int main(void)
{
    static const int family[2] = { AF_INET, AF_INET6 };
    int k, i, c, s, on = 1;
    long rounds = 0, moved = 0, conns = 0;
    char byte = 'x';

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    WORK_PLAN("messages", 2 * ROUNDS);
    WORK_PLAN("megabytes", 2 * MB);
    WORK_PLAN("connections", 2 * CONNS);
    for (k = 0; k < 2; k++) {
        double t;

        if (st_tcp_pair(family[k], &c, &s) != 0)
            break;
        setsockopt(c, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
        setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
        t = now();
        for (i = 0; i < ROUNDS; i++)
            if (send(c, &byte, 1, 0) != 1 || recv(s, &byte, 1, 0) != 1 ||
                send(s, &byte, 1, 0) != 1 || recv(c, &byte, 1, 0) != 1)
                break;
        t = now() - t;
        rounds += i;
        printf("IPv%d messages/s %.0f\n", k ? 6 : 4, i / t);
        t = now();
        for (i = 0; i < MB; i++)
            if (st_oneway(c, s, 1 << 20) != 0)
                break;
        t = now() - t;
        moved += i;
        printf("IPv%d MB/s %.1f\n", k ? 6 : 4, i / t);
        CloseSocket(c);
        CloseSocket(s);
        t = now();
        for (i = 0; i < CONNS && st_tcp_pair(family[k], &c, &s) == 0; i++) {
            CloseSocket(c);
            CloseSocket(s);
        }
        t = now() - t;
        conns += i;
        printf("IPv%d connections/s %.0f\n", k ? 6 : 4, i / t);
    }
    WORK_DONE("messages", rounds);
    WORK_DONE("megabytes", moved);
    WORK_DONE("connections", conns);
    WORK_END();
    CloseLibrary(SocketBase);
    return 0;
}
