/* routeleft - which route answers RTM_GET for a destination in a prefix, with
 * an address of the prefix on eth0 and after it is deleted: its destination,
 * netmask, gateway and flags. For AT-T09: cunit-net-addr6 takes any answer for
 * the prefix's own route. */
#define __CONFIG_ROADSHOW__     /* inet_pton() */
#include "socktest.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <exec/types.h>
#include <proto/exec.h>
#include <proto/bsdsocket.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <net/route.h>
#include <netinet/in.h>
#include <netinet/in_var.h>
#include <netinet/icmp6.h>
#include <arpa/inet.h>

struct Library *SocketBase;

#define ROUND(n) ((n) > 0 ? (1 + (((n) - 1) | (sizeof(long) - 1))) : sizeof(long))

static void sa6(struct sockaddr_in6 *sa, const char *t)
{
    bzero(sa, sizeof(*sa));
    sa->sin6_len = sizeof(*sa);
    sa->sin6_family = AF_INET6;
    inet_pton(AF_INET6, (char *)t, &sa->sin6_addr);
}

static void get(const char *when, const char *dst)
{
    union { struct rt_msghdr h; char b[512]; } m;
    int s = socket(PF_ROUTE, SOCK_RAW, 0), n, i, j;
    char *p;

    bzero(&m, sizeof(m));
    m.h.rtm_version = RTM_VERSION;
    m.h.rtm_type = RTM_GET;
    m.h.rtm_addrs = RTA_DST;
    m.h.rtm_seq = 77;
    sa6((struct sockaddr_in6 *)(&m.h + 1), dst);
    m.h.rtm_msglen = sizeof(m.h) + ROUND(sizeof(struct sockaddr_in6));
    printf("%s, RTM_GET %s: ", when, dst);
    if (send(s, (char *)&m, m.h.rtm_msglen, 0) < 0) {
        printf("no route (errno %d)\n", (int)Errno());
        CloseSocket(s);
        return;
    }
    do
        n = recv(s, (char *)&m, sizeof(m), 0);
    while (n > 0 && (m.h.rtm_type != RTM_GET || m.h.rtm_seq != 77));
    printf("errno %d, interface %d, flags %x", m.h.rtm_errno, m.h.rtm_index, (int)m.h.rtm_flags);
    p = (char *)(&m.h + 1);
    for (i = 0; i < 3; i++) {
        static const char *const what[3] = { "dst", "gateway", "netmask" };
        struct sockaddr *sa = (struct sockaddr *)p;

        if (!(m.h.rtm_addrs & (1 << i)))
            continue;
        printf(", %s ", what[i]);
        if (sa->sa_len == 0)
            printf("(empty)");
        for (j = 8; j < sa->sa_len && j < 24; j++)
            printf("%02x", ((unsigned char *)sa)[j]);
        p += ROUND(sa->sa_len);
    }
    printf("\n");
    CloseSocket(s);
}

int main(void)
{
    struct in6_aliasreq r;
    int s;

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    s = socket(AF_INET6, SOCK_DGRAM, 0);
    get("before", "fd00:4d54:51::2");
    bzero(&r, sizeof(r));
    strcpy(r.ifra_name, "eth0");
    sa6(&r.ifra_addr, "fd00:4d54:51::1");
    sa6(&r.ifra_prefixmask, "ffff:ffff:ffff:ffff::");
    r.ifra_lifetime.ia6t_vltime = r.ifra_lifetime.ia6t_pltime = 0xffffffff;
    printf("add: %d\n", (int)IoctlSocket(s, SIOCAIFADDR_IN6, (char *)&r));
    get("with the address", "fd00:4d54:51::2");
    printf("delete: %d\n", (int)IoctlSocket(s, SIOCDIFADDR_IN6, (char *)&r));
    get("deleted", "fd00:4d54:51::2");
    get("deleted", "2001:db8:ffff::1");
    CloseSocket(s);
    CloseLibrary(SocketBase);
    return 0;
}
