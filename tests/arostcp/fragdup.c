/* fragdup - does a UDP datagram of 24 bytes, in 3 fragments to ::1, arrive: as
 * it is; out of order; with the second fragment twice, as a network may
 * deliver it; and with one that overlaps, which has to be discarded
 * (RFC 8200 section 4.5). And one whose fragments end beyond 65535 bytes,
 * which must not; then one as it is again. */
#include "socktest.h"
#include "work.h"
#include <netinet/in_systm.h>
#include <netinet/ip6.h>
#include <proto/dos.h>

struct Library *SocketBase;
static struct sockaddr_in6 lo;
static int raw, sent;
static unsigned long id = 0x4d550000;

static void frag(const unsigned char *data, int off, int len, int more)
{
    static struct { struct ip6_frag f; unsigned char data[1200]; } p;

    bzero(&p.f, sizeof(p.f));
    p.f.ip6f_nxt = IPPROTO_UDP;
    p.f.ip6f_offlg = htons(off) | (more ? IP6F_MORE_FRAG : 0);
    p.f.ip6f_ident = htonl(id);
    memcpy(p.data, data, len);
    sent += sendto(raw, (char *)&p, sizeof(p.f) + len, 0, (struct sockaddr *)&lo, sizeof(lo)) == (int)sizeof(p.f) + len;
}

int main(void)
{
    static const char *const names[] = { "in order", "out of order", "one of them twice", "one that overlaps",
                                         "past 65535", "in order again" };
    static unsigned char big[1200];
    struct sockaddr_in6 a;
    socklen_t l = sizeof(a);
    unsigned char d[24], got[2000];
    unsigned long sum;
    int s, i, k, n;

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    lo.sin6_len = sizeof(lo);
    lo.sin6_family = AF_INET6;
    lo.sin6_addr.s6_addr[15] = 1;
    raw = socket(AF_INET6, SOCK_RAW, IPPROTO_FRAGMENT);
    s = socket(AF_INET6, SOCK_DGRAM, 0);
    a = lo;
    bind(s, (struct sockaddr *)&a, sizeof(a));
    getsockname(s, (struct sockaddr *)&a, &l);
    WORK_NEED("the sockets", raw >= 0 && s >= 0);
    WORK_PLAN("cases", 6);
    WORK_ATLEAST("fragments", 3 * 5 + 2);
    for (k = 0; k < 6; k++) {
        for (i = 8; i < 24; i++)
            d[i] = i + k;
        d[0] = 0x12, d[1] = 0x34;
        memcpy(d + 2, &a.sin6_port, 2);
        d[4] = 0, d[5] = 24, d[6] = d[7] = 0;
        for (sum = 1 + 1 + 24 + IPPROTO_UDP, i = 0; i < 24; i += 2)
            sum += d[i] << 8 | d[i + 1];
        while (sum >> 16)
            sum = (sum & 0xffff) + (sum >> 16);
        d[6] = ~sum >> 8, d[7] = ~sum;
        id++;
        switch (k) {
        case 1:
            frag(d + 16, 16, 8, 0), frag(d, 0, 8, 1), frag(d + 8, 8, 8, 1);
            break;
        case 2:
            frag(d, 0, 8, 1), frag(d + 8, 8, 8, 1), frag(d + 8, 8, 8, 1), frag(d + 16, 16, 8, 0);
            break;
        case 3:
            frag(d, 0, 16, 1), frag(d + 8, 8, 8, 1), frag(d + 16, 16, 8, 0);
            break;
        case 4:     /* every place up to the last, 1200 bytes each */
            for (i = 0; i < 54; i++)
                frag(big, i * 1200, 1200, 1);
            frag(big, 54 * 1200, 1200, 0);
            break;
        default:
            frag(d, 0, 8, 1), frag(d + 8, 8, 8, 1), frag(d + 16, 16, 8, 0);
        }
        n = sock_wait(s, 0, 2) > 0 ? recv(s, (char *)got, sizeof(got), 0) : -1;
        printf("%s: %s\n", names[k], n < 0 ? "did not arrive" : n == 16 && memcmp(got, d + 8, 16) == 0 ? "arrived" : "WRONG DATA");
        fflush(stdout);
    }
    WORK_DONE("cases", k);
    WORK_DONE("fragments", sent);
    WORK_END();
    CloseSocket(raw);
    CloseSocket(s);
    CloseLibrary(SocketBase);
    return 0;
}
