/* ifdump - every interface address as the requests give it, one by one:
 * SIOCGIFCONF for which there are, SIOCGIFFLAGS, SIOCGIFNETMASK and
 * SIOCGIFBRDADDR/SIOCGIFDSTADDR (_IN6) of each - in the form
 * fault/inventory-dump.patch gives the stack's own list, whose dump it asks
 * for last (if_nameindex()). Adds two IPv4 addresses with different other
 * ends to sit0 first, when there is one. */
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
#include <netinet/in.h>
#include <netinet/in_var.h>
#include <defines/miami.h>

#ifndef AF_LINK
#define AF_LINK 18
#endif

struct Library *SocketBase, *MiamiBase;

static void show(const struct sockaddr *sa, int len)
{
    int i, from = 4, to = 8;

    printf(" | ");
    if (sa == NULL) {
        printf("-");
        return;
    }
    printf("%d.%d ", sa->sa_family, len);
    if (sa->sa_family == AF_INET6)
        from = 8, to = 24;
    else if (sa->sa_family == AF_LINK)
        from = 2, to = 4;
    for (i = from; i < to; i++)
        printf("%02x", ((const unsigned char *)sa)[i]);
}

int main(void)
{
    static union { char b[16384]; struct ifreq r; } all;
    struct ifconf ifc = { 0 };
    int s, s6, at, i;

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    MiamiBase = OpenLibrary("miami.library", 0);
    s = socket(AF_INET, SOCK_DGRAM, 0);
    s6 = socket(AF_INET6, SOCK_DGRAM, 0);
    for (i = 0; i < 2; i++) {
        struct in_aliasreq r;

        bzero(&r, sizeof(r));
        strcpy(r.ifra_name, "sit0");
        r.ifra_addr.sin_len = r.ifra_broadaddr.sin_len = r.ifra_mask.sin_len = sizeof(struct sockaddr_in);
        r.ifra_addr.sin_family = r.ifra_broadaddr.sin_family = r.ifra_mask.sin_family = AF_INET;
        r.ifra_addr.sin_addr.s_addr = htonl(0x0a630002 + (i << 8));     /* 10.99.i.2 */
        r.ifra_broadaddr.sin_addr.s_addr = htonl(0x0a630001 + (i << 8));
        r.ifra_mask.sin_addr.s_addr = htonl(i ? 0xffffff80 : 0xffffff00);
        printf("10.99.%d.2 on sit0: %d\n", i, (int)IoctlSocket(s, SIOCAIFADDR, (char *)&r));
    }
    ifc.ifc_len = sizeof(all);
    ifc.ifc_buf = all.b;
    IoctlSocket(s, SIOCGIFCONF, (char *)&ifc);
    for (at = 0; at < ifc.ifc_len; ) {
        struct ifreq *e = (struct ifreq *)(all.b + at), f, m, d;
        struct in6_ifreq m6, d6;
        int len = e->ifr_addr.sa_len, fam = e->ifr_addr.sa_family;

        f = *e;
        IoctlSocket(s, SIOCGIFFLAGS, (char *)&f);
        printf("[INVENTORY] %s flags %04x", e->ifr_name, (unsigned short)f.ifr_flags);
        show(&e->ifr_addr, fam == AF_INET6 ? (int)sizeof(struct sockaddr_in6) : len);
        if (fam == AF_INET) {
            int p2p = f.ifr_flags & IFF_POINTOPOINT;

            m = d = *e;
            m.ifr_addr.sa_family = AF_INET;
            IoctlSocket(s, SIOCGIFNETMASK, (char *)&m);
            m.ifr_addr.sa_family = AF_INET;
            show(&m.ifr_addr, sizeof(struct sockaddr_in));
            show(IoctlSocket(s, p2p ? SIOCGIFDSTADDR : SIOCGIFBRDADDR, (char *)&d) == 0 ? &d.ifr_addr : NULL,
                 sizeof(struct sockaddr_in));
        } else if (fam == AF_INET6) {
            bzero(&m6, sizeof(m6));
            strcpy(m6.ifr_name, e->ifr_name);
            memcpy(&m6.ifr6_addr, &e->ifr_addr, sizeof(m6.ifr6_addr));
            d6 = m6;
            IoctlSocket(s6, SIOCGIFNETMASK_IN6, (char *)&m6);
            show((struct sockaddr *)&m6.ifr6_addr, m6.ifr6_addr.sin6_len);
            show(IoctlSocket(s6, SIOCGIFDSTADDR_IN6, (char *)&d6) == 0 && d6.ifr6_addr.sin6_family == AF_INET6
                 ? (struct sockaddr *)&d6.ifr6_addr : NULL, sizeof(struct sockaddr_in6));
        } else {
            show(NULL, 0);
            show(NULL, 0);
        }
        printf("\n");
        at += sizeof(e->ifr_name) + (len > (int)sizeof(e->ifr_addr) ? len : (int)sizeof(e->ifr_addr));
    }
    if_freenameindex(if_nameindex());
    return 0;
}
