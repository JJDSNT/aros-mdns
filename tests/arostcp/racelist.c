/* racelist conf|lif|names|del - is an address freed while it is being listed?
 * For a stack built with fault/race-point*.patch: there a reader that meets
 * an address of 2001:db8:4d54:ec::/64 while the port below exists stays on it
 * for up to 6 s and says in the log if it went away meanwhile. The address is
 * made by a Router Advertisement with a valid lifetime of 3 s, so the stack's
 * own task takes it away - or (del) it is lo0's, and another task deletes it.
 * racelist load SECONDS - no patch needed: lists as fast as it can while other
 * tasks add, delete and advertise addresses; every list must be well formed
 * and have what does not change. */
#define __CONFIG_ROADSHOW__     /* inet_pton() */
#include "socktest.h"
#include <proto/dos.h>
#include <dos/dostags.h>
#include <stdlib.h>
#include <net/if.h>
#include <netinet/in_var.h>
#include <netinet/icmp6.h>
#include <defines/miami.h>

struct Library *SocketBase, *MiamiBase;
static struct in6_addr linklocal;
static volatile int stop, running;
static volatile unsigned long added, deleted, sent, refused;

static void alias(struct Library *SocketBase, int s, int add, const char *ifname, const char *prefix, int n)
{
    struct in6_aliasreq r;

    bzero(&r, sizeof(r));
    strcpy(r.ifra_name, ifname);
    r.ifra_addr.sin6_len = r.ifra_prefixmask.sin6_len = sizeof(r.ifra_addr);
    r.ifra_addr.sin6_family = r.ifra_prefixmask.sin6_family = AF_INET6;
    inet_pton(AF_INET6, (char *)prefix, &r.ifra_addr.sin6_addr);
    r.ifra_addr.sin6_addr.s6_addr[15] = n;
    memset(&r.ifra_prefixmask.sin6_addr, 0xff, 8);
    r.ifra_lifetime.ia6t_vltime = r.ifra_lifetime.ia6t_pltime = 0xffffffff;
    if (IoctlSocket(s, add ? SIOCAIFADDR_IN6 : SIOCDIFADDR_IN6, (char *)&r) != 0)
        refused++;
    else if (add)
        added++;
    else
        deleted++;
}

static int send_ra(struct Library *SocketBase, const struct in6_addr *prefix, unsigned valid)
{
    u_char pkt[sizeof(struct nd_router_advert) + sizeof(struct nd_opt_prefix_info)];
    struct nd_opt_prefix_info *pi = (struct nd_opt_prefix_info *)(pkt + sizeof(struct nd_router_advert));
    struct sockaddr_in6 a;
    int s = socket(AF_INET6, SOCK_RAW, IPPROTO_ICMPV6), hops = 255, n;

    bzero(pkt, sizeof(pkt));
    ((struct nd_router_advert *)pkt)->nd_ra_type = ND_ROUTER_ADVERT;
    pi->nd_opt_pi_type = ND_OPT_PREFIX_INFORMATION;
    pi->nd_opt_pi_len = 4;
    pi->nd_opt_pi_prefix_len = 64;
    pi->nd_opt_pi_flags_reserved = ND_OPT_PI_FLAG_ONLINK | ND_OPT_PI_FLAG_AUTO;
    pi->nd_opt_pi_valid_time = pi->nd_opt_pi_preferred_time = htonl(valid);
    pi->nd_opt_pi_prefix = *prefix;
    bzero(&a, sizeof(a));
    a.sin6_len = sizeof(a);
    a.sin6_family = AF_INET6;
    a.sin6_addr = linklocal;
    a.sin6_scope_id = if_nametoindex("eth0");
    bind(s, (struct sockaddr *)&a, sizeof(a));
    setsockopt(s, IPPROTO_IPV6, IPV6_UNICAST_HOPS, &hops, sizeof(hops));
    n = sendto(s, (char *)pkt, sizeof(pkt), 0, (struct sockaddr *)&a, sizeof(a));
    CloseSocket(s);
    return n == (int)sizeof(pkt);
}

/* how many of prefix/64; the first link-local of eth0 into linklocal */
static int count(const char *prefix)
{
    static struct in6_ifreq req[512];
    struct in6_ifconf ifc;
    struct in6_addr p;
    int s = socket(AF_INET6, SOCK_DGRAM, 0), i, n = 0;

    bzero(&ifc, sizeof(ifc));
    ifc.ifc6_len = sizeof(req);
    ifc.ifc6_req = req;
    IoctlSocket(s, SIOCGLIFADDR, (char *)&ifc);
    CloseSocket(s);
    inet_pton(AF_INET6, (char *)prefix, &p);
    for (i = 0; i < (int)(ifc.ifc6_len / sizeof(req[0])); i++) {
        if (!strcmp(req[i].ifr_name, "eth0") && IN6_IS_ADDR_LINKLOCAL(&req[i].ifr6_addr.sin6_addr))
            linklocal = req[i].ifr6_addr.sin6_addr;
        n += !memcmp(&req[i].ifr6_addr.sin6_addr, &p, 8);
    }
    return n;
}

static void deleter(void)
{
    struct Library *SocketBase = OpenLibrary("bsdsocket.library", 4);
    int s = socket(AF_INET6, SOCK_DGRAM, 0);

    Delay(50);
    alias(SocketBase, s, 0, "lo0", "2001:db8:4d54:ec::", 1);
    CloseSocket(s);
    CloseLibrary(SocketBase);
    running--;
}

/* adds and deletes on lo0 (nothing is probed there) */
static void churner(void)
{
    struct Library *SocketBase = OpenLibrary("bsdsocket.library", 4);
    int s = socket(AF_INET6, SOCK_DGRAM, 0), i;

    while (!stop) {
        for (i = 1; i <= 12; i++)
            alias(SocketBase, s, 1, "lo0", "2001:db8:4d54:aa::", i);
        for (i = 1; i <= 12; i++)
            alias(SocketBase, s, 0, "lo0", "2001:db8:4d54:aa::", i);
    }
    CloseSocket(s);
    CloseLibrary(SocketBase);
    running--;
}

/* eight new prefixes at a time, each address good for 1 s: the stack ends them */
static void advertiser(void)
{
    struct Library *SocketBase = OpenLibrary("bsdsocket.library", 4);
    struct in6_addr p;
    unsigned n = 0;

    inet_pton(AF_INET6, "2001:db8:5000::", &p);
    while (!stop) {
        p.s6_addr[6] = n >> 8;
        p.s6_addr[7] = n;
        n++;
        sent += send_ra(SocketBase, &p, 1);
        Delay(n % 8 ? 1 : 15);
    }
    CloseLibrary(SocketBase);
    running--;
}

static void start(void (*fn)(void), const char *name)
{
    running++;
    if (CreateNewProcTags(NP_Entry, (IPTR)fn, NP_Name, (IPTR)name, NP_StackSize, 65536, TAG_DONE) == NULL)
        running--;
}

static int readwith(const char *how)
{
    static char buf[32768];
    int s = socket(AF_INET6, SOCK_DGRAM, 0), r = 0;

    if (!strcmp(how, "names")) {
        struct if_nameindex *n = if_nameindex();

        r = n == NULL;
        if_freenameindex(n);
    } else if (!strcmp(how, "lif")) {
        struct in6_ifconf ifc;

        ifc.ifc6_len = sizeof(buf);
        ifc.ifc6_req = (struct in6_ifreq *)buf;
        r = IoctlSocket(s, SIOCGLIFADDR, (char *)&ifc);
    } else {
        struct ifconf ifc;

        ifc.ifc_len = sizeof(buf);
        ifc.ifc_buf = buf;
        r = IoctlSocket(s, SIOCGIFCONF, (char *)&ifc);
    }
    CloseSocket(s);
    return r;
}

static int load(int secs)
{
    static union { char b[65536]; struct ifreq r; } all;
    unsigned long lists = 0, bad = 0, missing = 0, most = 0, vanished = 0, last = 0, lif = 0;
    struct DateStamp t0, t;
    int s = socket(AF_INET, SOCK_DGRAM, 0), s6 = socket(AF_INET6, SOCK_DGRAM, 0);

    start(churner, "churner");
    start(advertiser, "advertiser");
    DateStamp(&t0);
    do {
        struct ifconf ifc;
        struct in6_ifconf ifc6;
        struct if_nameindex *ni, *n;
        unsigned long link = 0, inet = 0, own = 0, slaac = 0, entries = 0, i;
        int at;

        ifc.ifc_len = sizeof(all);
        ifc.ifc_buf = all.b;
        IoctlSocket(s, SIOCGIFCONF, (char *)&ifc);
        for (at = 0; at < ifc.ifc_len; entries++) {
            struct ifreq *e = (struct ifreq *)(all.b + at);
            int len = e->ifr_addr.sa_len, fam = e->ifr_addr.sa_family;
            const struct in6_addr *a = &((struct sockaddr_in6 *)&e->ifr_addr)->sin6_addr;

            if (strncmp(e->ifr_name, "eth", 3) && strncmp(e->ifr_name, "lo0", 3))
                bad++;
            if (fam == AF_INET6 && len == 32) {
                if (IN6_IS_ADDR_LINKLOCAL(a) || IN6_IS_ADDR_LOOPBACK(a))
                    own++;
                else if (a->s6_addr[0] != 0x20 || a->s6_addr[1] != 1)
                    bad++;
                else if (a->s6_addr[4] == 0x50)
                    slaac++;
            } else if (fam == AF_INET && len == 16)
                inet++;
            else if (fam == 18 && len == 56)
                link++;
            else {
                bad++;
                break;
            }
            at += sizeof(e->ifr_name) + (len > 16 ? len : 16);
        }
        missing += link != 3 || inet != 3 || own < 3;
        if (entries > most)
            most = entries;
        if (slaac < last)
            vanished += last - slaac;
        last = slaac;
        ifc6.ifc6_len = sizeof(all);
        ifc6.ifc6_req = (struct in6_ifreq *)all.b;
        IoctlSocket(s6, SIOCGLIFADDR, (char *)&ifc6);
        for (own = i = 0; i < ifc6.ifc6_len / sizeof(struct in6_ifreq); i++, lif++) {
            const struct sockaddr_in6 *a = &((struct in6_ifreq *)all.b)[i].ifr6_addr;

            bad += a->sin6_family != AF_INET6 || a->sin6_len != 28;
            own += IN6_IS_ADDR_LINKLOCAL(&a->sin6_addr) || IN6_IS_ADDR_LOOPBACK(&a->sin6_addr);
        }
        missing += own < 3;
        ni = if_nameindex();
        for (i = 0, n = ni; n && n->if_index; n++)
            i++;
        if_freenameindex(ni);
        missing += i != 3;
        lists++;
        DateStamp(&t);
    } while ((t.ds_Minute - t0.ds_Minute) * 60 + (t.ds_Tick - t0.ds_Tick) / 50 < secs);
    stop = 1;
    while (running)
        Delay(5);
    printf("%lu rounds of three lists, at most %lu entries; %lu added, %lu deleted, %lu advertised, "
           "%lu seen to expire, %lu refused\n%lu bad entries, %lu lists with something missing: %s\n",
           lists, most, added, deleted, sent, vanished, refused, bad, missing, bad || missing ? "FAILED" : "passed");
    CloseSocket(s);
    CloseSocket(s6);
    return bad || missing ? 20 : 0;
}

int main(int argc, char **argv)
{
    const char *how = argc > 1 ? argv[1] : "conf";
    struct in6_addr p;
    struct MsgPort *port;
    int s, r, before, i;

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    MiamiBase = OpenLibrary("miami.library", 0);
    for (i = 0; i < 50 && IN6_IS_ADDR_UNSPECIFIED(&linklocal); i++) {
        count("::");
        Delay(10);
    }
    Delay(150);                 /* the link-local's detection */
    if (!strcmp(how, "load"))
        return load(argc > 2 ? atoi(argv[2]) : 40);
    s = socket(AF_INET6, SOCK_DGRAM, 0);
    if (!strcmp(how, "del")) {
        alias(SocketBase, s, 1, "lo0", "2001:db8:4d54:ec::", 1);
        how = "conf";
    } else {
        inet_pton(AF_INET6, "2001:db8:4d54:ec::", &p);
        send_ra(SocketBase, &p, 3);
        Delay(10);
    }
    before = count("2001:db8:4d54:ec::");
    port = CreateMsgPort();
    port->mp_Node.ln_Name = "AROSTCP.racepoint";
    AddPort(port);
    if (argc > 1 && !strcmp(argv[1], "del"))
        start(deleter, "deleter");
    r = readwith(how);
    RemPort(port);
    while (running)
        Delay(5);
    Delay(100);
    printf("%s: address there before %d, listing returned %d, there 2 s after %d\n", argv[1], before, r,
           count("2001:db8:4d54:ec::"));
    DeleteMsgPort(port);
    CloseSocket(s);
    return 0;
}
