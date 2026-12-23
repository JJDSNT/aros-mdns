/* ifindex mtu N | rs | tables | frag | reuse | wrap - what an interface's index does when it grows (AT-M14).
 * mtu N: eth1 (GUEST_NET=2) is removed and added again after N other
 *        interfaces came and went; a Router Advertisement with an MTU of 1400
 *        and a retransmission time of 4 s, sent to eth1's own link-local
 *        address, has to set both. The second is measured: how long until a
 *        neighbour that does not exist is given up (3 tries).
 * rs:    eth1 is recreated; the Router Solicitations it sends in 20 s, nobody
 *        answering. It counts what passes, the host's own at the other end of
 *        the tap too: cunit-net-ndstate6 tells them apart (AT-M24).
 * tables: an RA with 20 prefixes to eth1, 20 RAs with one each, then one with
 *        1 to eth0 (GUEST_NET=2): does one link use up the other's places?
 * frag:  60 fragments of datagrams that never complete, then 65 (the limit is
 *        64): does a whole one pass at once, while they last, and after?
 * wire:  HOST="ra-send.py aros0": announcements from the host's end of eth0,
 *        one with 3 prefixes and one with 20 (16 fit in the table).
 * reuse: with fault/index-next-free.patch, which gives the next free of 8
 *        numbers: a filter hook stays on sit8 after it is gone, and sit9 comes
 *        and goes until it has sit8's number. index-serial.patch is that and a
 *        generation in the hook.
 * wrap:  with a stack built with fault/index-wrap.patch, whose counter jumps to
 *        65533 after lo0: sit8 is added and removed past the end of 16 bits. */
#define main ifgone_main
#include "cunit-net-ifgone.c"
#undef main
#include <sys/time.h>
#include <netinet/in_var.h>
#include <netinet/ip6.h>
#include <netinet/icmp6.h>
#include "work.h"

static int ask(ULONG req, const char *name, struct ifreq *ifr)
{
    int s = socket(AF_INET, SOCK_DGRAM, 0), r;

    bzero(ifr, sizeof(*ifr));
    strcpy(ifr->ifr_name, name);
    r = IoctlSocket(s, req, (char *)ifr);
    CloseSocket(s);
    return r;
}

/* by request: a stack without AT-M05 has no list for libnet's function */
static int idx(const char *name)
{
    struct ifreq r;

    return ask(SIOCGIFINDEX, name, &r) == 0 ? (unsigned short)r.ifr_index : 0;
}

static int linklocal(const char *name, struct in6_addr *a)
{
    struct in6_ifreq req[16];
    struct in6_ifconf ifc;
    int s = socket(AF_INET6, SOCK_DGRAM, 0), i, found = 0;

    ifc.ifc_len = sizeof(req);
    ifc.ifc_req = req;
    if (IoctlSocket(s, SIOCGLIFADDR, (char *)&ifc) == 0)
        for (i = 0; i < (int)(ifc.ifc_len / sizeof(req[0])); i++) {
            struct in6_ifreq f = req[i];

            if (strcmp(f.ifr_name, name) == 0 && IN6_IS_ADDR_LINKLOCAL(&f.ifr_addr.sin6_addr) &&
                IoctlSocket(s, SIOCGIFAFLAG_IN6, (char *)&f) == 0 &&
                !(f.ifr_ifru.ifru_flags6 & IN6_IFF_TENTATIVE)) {
                *a = req[i].ifr_addr.sin6_addr;
                found = 1;
            }
        }
    CloseSocket(s);
    return found;
}

static int advertise(const char *name, int mtu, int retrans)
{
    unsigned char pkt[sizeof(struct nd_router_advert) + sizeof(struct nd_opt_mtu)];
    struct nd_opt_mtu *o = (struct nd_opt_mtu *)(pkt + sizeof(struct nd_router_advert));
    struct sockaddr_in6 a;
    int s, hops = 255, n, i;

    bzero(pkt, sizeof(pkt));
    ((struct nd_router_advert *)pkt)->nd_ra_type = ND_ROUTER_ADVERT;
    ((struct nd_router_advert *)pkt)->nd_ra_retransmit = htonl(retrans);
    o->nd_opt_mtu_type = ND_OPT_MTU;
    o->nd_opt_mtu_len = 1;
    o->nd_opt_mtu_mtu = htonl(mtu);
    bzero(&a, sizeof(a));
    a.sin6_len = sizeof(a);
    a.sin6_family = AF_INET6;
    a.sin6_scope_id = idx(name);
    for (i = 0; i < 50 && !linklocal(name, &a.sin6_addr); i++)
        Delay(10);
    s = socket(AF_INET6, SOCK_RAW, IPPROTO_ICMPV6);
    bind(s, (struct sockaddr *)&a, sizeof(a));
    setsockopt(s, IPPROTO_IPV6, IPV6_UNICAST_HOPS, &hops, sizeof(hops));
    n = sendto(s, (char *)pkt, sizeof(pkt), 0, (struct sockaddr *)&a, sizeof(a));
    CloseSocket(s);
    Delay(50);
    return n == (int)sizeof(pkt);
}

/* Seconds/10 until a UDP socket hears that the neighbour is not there; -1 if never in 25 s. */
static int unreachable(const char *name, int last)
{
    struct sockaddr_in6 a;
    struct timeval t0, t;
    long on = 1;
    char c;
    int s = socket(AF_INET6, SOCK_DGRAM, 0), i, r = -1;

    bzero(&a, sizeof(a));
    a.sin6_len = sizeof(a);
    a.sin6_family = AF_INET6;
    a.sin6_port = htons(9);
    a.sin6_scope_id = idx(name);
    a.sin6_addr.s6_addr[0] = 0xfe;
    a.sin6_addr.s6_addr[1] = 0x80;
    a.sin6_addr.s6_addr[14] = 0xde;
    a.sin6_addr.s6_addr[15] = last;
    connect(s, (struct sockaddr *)&a, sizeof(a));
    IoctlSocket(s, FIONBIO, (char *)&on);
    gettimeofday(&t0, NULL);
    send(s, "x", 1, 0);
    for (i = 0; i < 250 && r < 0; i++) {
        Delay(5);
        if (recv(s, &c, 1, 0) < 0 && Errno() != EWOULDBLOCK) {
            gettimeofday(&t, NULL);
            r = (t.tv_sec - t0.tv_sec) * 10 + (t.tv_usec - t0.tv_usec) / 100000;
            printf("(errno %d) ", (int)Errno());
        }
    }
    CloseSocket(s);
    return r;
}

/* The Router Solicitations and Advertisements that pass on an interface. */
static volatile ULONG rs, ra;

static void ndhook_fn(struct Hook *hook, APTR handle, struct MiamiPFBuffer *pfb)
{
    if (pfb->ptype == MIAMIPFBPT_IP6 && pfb->length > 40 && pfb->data[6] == IPPROTO_ICMPV6) {
        if (pfb->data[40] == ND_ROUTER_SOLICIT)
            rs++;
        else if (pfb->data[40] == ND_ROUTER_ADVERT)
            ra++;
    }
}

/* An RA with n prefixes 2001:db8:NET:i::/64, to autoconfigure from. */
static int advertise_prefixes(const char *name, int net, int first, int n)
{
    static unsigned char pkt[sizeof(struct nd_router_advert) + 40 * sizeof(struct nd_opt_prefix_info)];
    struct nd_opt_prefix_info *o = (struct nd_opt_prefix_info *)(pkt + sizeof(struct nd_router_advert));
    struct sockaddr_in6 a;
    int s, hops = 255, i, len = sizeof(struct nd_router_advert) + n * sizeof(*o);

    bzero(pkt, sizeof(pkt));
    ((struct nd_router_advert *)pkt)->nd_ra_type = ND_ROUTER_ADVERT;
    for (i = 0; i < n; i++, o++) {
        o->nd_opt_pi_type = ND_OPT_PREFIX_INFORMATION;
        o->nd_opt_pi_len = 4;
        o->nd_opt_pi_prefix_len = 64;
        o->nd_opt_pi_flags_reserved = ND_OPT_PI_FLAG_ONLINK | ND_OPT_PI_FLAG_AUTO;
        o->nd_opt_pi_valid_time = htonl(600);
        o->nd_opt_pi_preferred_time = htonl(600);
        o->nd_opt_pi_prefix.s6_addr[0] = 0x20;
        o->nd_opt_pi_prefix.s6_addr[1] = 0x01;
        o->nd_opt_pi_prefix.s6_addr[2] = 0x0d;
        o->nd_opt_pi_prefix.s6_addr[3] = 0xb8;
        o->nd_opt_pi_prefix.s6_addr[5] = net;
        o->nd_opt_pi_prefix.s6_addr[7] = first + i;
    }
    bzero(&a, sizeof(a));
    a.sin6_len = sizeof(a);
    a.sin6_family = AF_INET6;
    a.sin6_scope_id = idx(name);
    for (i = 0; i < 50 && !linklocal(name, &a.sin6_addr); i++)
        Delay(10);
    s = socket(AF_INET6, SOCK_RAW, IPPROTO_ICMPV6);
    bind(s, (struct sockaddr *)&a, sizeof(a));
    setsockopt(s, IPPROTO_IPV6, IPV6_UNICAST_HOPS, &hops, sizeof(hops));
    i = sendto(s, (char *)pkt, len, 0, (struct sockaddr *)&a, sizeof(a));
    CloseSocket(s);
    Delay(100);
    return i == len;
}

/* How many of the prefixes of NET an interface has an address in. */
static int prefixes(const char *name, int net)
{
    static struct in6_ifreq req[200];
    struct in6_ifconf ifc;
    char seen[64] = { 0 };
    int s = socket(AF_INET6, SOCK_DGRAM, 0), i, n = 0;

    ifc.ifc_len = sizeof(req);
    ifc.ifc_req = req;
    if (IoctlSocket(s, SIOCGLIFADDR, (char *)&ifc) == 0)
        for (i = 0; i < (int)(ifc.ifc_len / sizeof(req[0])); i++) {
            const unsigned char *b = req[i].ifr_addr.sin6_addr.s6_addr;

            if (strcmp(req[i].ifr_name, name) == 0 && b[0] == 0x20 && b[3] == 0xb8 && b[5] == net && !seen[b[7]])
                seen[b[7]] = 1, n++;
        }
    CloseSocket(s);
    return n;
}

/* Whether a datagram of 20000 bytes to ::1, which the loopback cuts, arrives. */
static int bigone(void)
{
    static char data[20000];
    struct sockaddr_in6 a;
    struct timeval tv = { 1, 0 };
    socklen_t l = sizeof(a);
    int r = socket(AF_INET6, SOCK_DGRAM, 0), size = 60000, n;

    bzero(&a, sizeof(a));
    a.sin6_len = sizeof(a);
    a.sin6_family = AF_INET6;
    a.sin6_addr.s6_addr[15] = 1;
    bind(r, (struct sockaddr *)&a, sizeof(a));
    getsockname(r, (struct sockaddr *)&a, &l);
    setsockopt(r, SOL_SOCKET, SO_RCVBUF, &size, sizeof(size));
    setsockopt(r, SOL_SOCKET, SO_SNDBUF, &size, sizeof(size));
    setsockopt(r, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    n = sendto(r, data, sizeof(data), 0, (struct sockaddr *)&a, sizeof(a));
    n = n == sizeof(data) ? recv(r, data, sizeof(data), 0) : -2;
    CloseSocket(r);
    return n;
}

/* n first fragments, 8 bytes each, of datagrams whose rest never comes; per for each datagram. */
static int orphans(int n, int per)
{
    struct { struct ip6_frag f; char data[8]; } p;
    struct sockaddr_in6 a;
    int s = socket(AF_INET6, SOCK_RAW, IPPROTO_FRAGMENT), i, ok = 0;

    bzero(&a, sizeof(a));
    a.sin6_len = sizeof(a);
    a.sin6_family = AF_INET6;
    a.sin6_addr.s6_addr[15] = 1;
    for (i = 0; i < n; i++) {
        bzero(&p, sizeof(p));
        p.f.ip6f_nxt = IPPROTO_UDP;
        p.f.ip6f_offlg = htons(((i % per) * 16) | 1);
        p.f.ip6f_ident = htonl(0x1000 + i / per);
        ok += sendto(s, (char *)&p, sizeof(p), 0, (struct sockaddr *)&a, sizeof(a)) == sizeof(p);
    }
    CloseSocket(s);
    Delay(10);
    return ok;
}

int main(int argc, char **argv)
{
    struct ifreq ifr;
    char name[IFNAMSIZ], one[IFNAMSIZ];
    int i, n = argc > 2 ? atoi(argv[2]) : 0;

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    MiamiBase = OpenLibrary("miami.library", 0);
    load_config();
    if (strcmp(argv[1], "tables") == 0 || strcmp(argv[1], "mtu") == 0 || strcmp(argv[1], "rs") == 0) {
        WORK_NEED("eth0", idx("eth0"));
        WORK_NEED("eth1 (GUEST_NET=2)", idx("eth1"));
        if (!idx("eth1"))
            return 20;
    }
    if (strcmp(argv[1], "frag") == 0) {
        /* fragments of a pair of cases: under the limit of 64, and past it */
        static const int count[] = { 60, 65 };
        int k;

        WORK_PLAN("whole-before", 1);
        n = bigone();
        printf("20000 bytes to ::1: %d\n", n);
        WORK_DONE("whole-before", n == 20000);
        WORK_PLAN("orphans-60", 60);
        WORK_PLAN("orphans-65", 65);
        WORK_ATLEAST("recovery", 2);
        for (k = 0; k < 2; k++) {
            i = orphans(count[k], 5);
            printf("%d orphans, 5 for each datagram: ", i);
            WORK_DONE(k ? "orphans-65" : "orphans-60", i);
            printf("at once %d\n", bigone());
            for (i = 5; i <= 90; i += 5) {
                Delay(250);
                printf("%d s later %d\n", i, n = bigone());
                /* both: until the orphans have gone, whether it works or not */
                if (n > 0 && i >= 45)
                    break;
            }
            /* does it go on working? 20 in a row */
            for (i = n = 0; i < 20; i++)
                n += bigone() == 20000;
            printf("then %d of 20\n", n);
        }
        WORK_DONE("recovery", k);
        WORK_END();
        return 0;
    }
    if (strcmp(argv[1], "wire") == 0) {
        /* each: until the addresses are there, or 15 s */
        static const int want[] = { 3, 20 }, net[] = { 5, 4 };
        int k, all = 0;

        WORK_NEED("eth0", idx("eth0"));
        WORK_ATLEAST("one-announcement-taken", 1);
        for (i = 0; i < 15; i++, Delay(50))
            if (prefixes("eth0", 5) == 3 && prefixes("eth0", 4) == 13)
                break;
        for (k = 0; k < 2; k++) {
            n = prefixes("eth0", net[k]);
            all += n > 0;
            printf("from the wire, %d prefixes in one RA: addresses in %d\n", want[k], n);
        }
        WORK_DONE("one-announcement-taken", all);
        WORK_END();
        return 0;
    }
    if (strcmp(argv[1], "tables") == 0) {
        WORK_PLAN("in-one", 1);
        i = advertise_prefixes("eth1", 1, 1, 20);
        printf("eth1: one RA with 20 prefixes, sent %d: addresses in %d\n", i, prefixes("eth1", 1));
        WORK_DONE("in-one", i);
        WORK_PLAN("one-each", 20);
        for (i = n = 0; i < 20; i++)
            n += advertise_prefixes("eth1", 3, 1 + i, 1);
        printf("eth1: 20 RAs with a prefix each: addresses in %d\n", prefixes("eth1", 3));
        WORK_DONE("one-each", n);
        WORK_PLAN("other-interface", 1);
        i = advertise_prefixes("eth0", 2, 1, 1);
        printf("eth0, after that, one RA with a prefix, sent %d: addresses in %d\n", i, prefixes("eth0", 2));
        WORK_DONE("other-interface", i);
        WORK_END();
        return 0;
    }
    if (strcmp(argv[1], "mtu") == 0 || strcmp(argv[1], "rs") == 0) {
        UBYTE *all = saved;
        LONG len = savedLength;
        char *eth1;

        for (i = 0; i < n; i++) {
            configure("sit8");
            configure(NULL);
        }
        saved = AllocVec(len + 1, MEMF_CLEAR);
        memcpy(saved, all, len);
        eth1 = strstr((char *)saved, "eth1 DEV");
        savedLength = (UBYTE *)eth1 - saved;
        i = configure(NULL);
        printf("without eth1 %d, index %d; ", i, (int)idx("eth1"));
        saved = all;
        savedLength = len;
        i = configure(NULL);
        printf("with it %d\n", i);
        if (argv[1][0] == 'r') {
            static struct Hook hook;
            struct TagItem tags[] = { { MIAMITAG_HOOKTYPE, MIAMICPU_PPCV4 }, { MIAMITAG_IPV6, TRUE }, { TAG_DONE, 0 } };
            APTR h;

            hook.h_Entry = (APTR)ndhook_fn;
            h = MiamiPFAddHook(&hook, "eth1", tags);
            WORK_NEED("the packet hook", h != NULL);
            WORK_NEED("eth1 added again", idx("eth1"));
            WORK_PLAN("seconds", 20);
            for (i = 1; i <= 20; i++) {
                Delay(50);
                if (i % 5 == 0)
                    printf("after %d s: %lu Router Solicitations, %lu Advertisements\n", i, (unsigned long)rs, (unsigned long)ra);
            }
            MiamiPFRemoveHook(h);
            WORK_DONE("seconds", i - 1);
            WORK_END();
            return 0;
        }
        ask(SIOCGIFMTU, "eth1", &ifr);
        printf("eth1 index %d, MTU %d", (int)idx("eth1"), (int)ifr.ifr_mtu);
        {
            struct in6_addr a;
            int k;

            for (k = 0; k < 60 && !linklocal("eth1", &a); k++)
                Delay(10);
        }
        i = unreachable("eth1", 1);
        printf(", given up after %d.%d s", i / 10, i % 10);
        i = advertise("eth1", 1400, 4000);
        ask(SIOCGIFMTU, "eth1", &ifr);
        WORK_PLAN("advertisement", 1);
        WORK_DONE("advertisement", i);
        printf(", RA sent %d, MTU then %d", i, (int)ifr.ifr_mtu);
        i = unreachable("eth1", 2);
        printf(", given up after %d.%d s\n", i / 10, i % 10);
        WORK_END();
        return 0;
    }
    if (strcmp(argv[1], "reuse") == 0) {
        APTR h;
        int first, again = 0;

        WORK_PLAN("interfaces", 8);
        WORK_ATLEAST("number-given-again", 1);
        configure("sit8");
        first = if_nametoindex("sit8");
        h = add_hook("sit8");
        traffic("sit8", 5);
        WORK_NEED("the hook on sit8 and traffic through it", h != NULL && calls > 0);
        printf("sit8 index %d, its hook called %lu times\n", first, (unsigned long)calls);
        configure(NULL);
        for (i = 0; i < 8; i++) {
            configure("sit9");
            calls = othername = 0;
            again += (int)if_nametoindex("sit9") == first;
            traffic("sit9", 5);
            printf("sit9 index %d: sit8's old hook called %lu times%s\n", (int)if_nametoindex("sit9"),
                   (unsigned long)calls, calls ? "  <- WRONG" : "");
            configure(NULL);
        }
        MiamiPFRemoveHook(h);
        WORK_DONE("interfaces", i);
        WORK_DONE("number-given-again", again);
        WORK_END();
        return 0;
    }
    {
        APTR h = add_hook("lo0");

        WORK_PLAN("interfaces", 6);

        for (i = 0; i < 6; i++) {
            LONG index;

            configure("sit8");
            index = if_nametoindex("sit8");
            ask(SIOCGIFINDEX, "sit8", &ifr);
            printf("sit8: if_nametoindex %d, SIOCGIFINDEX %d, MiamiIsOnline %d; the name of index 1 is %s, of sit8's %s",
                   (int)index, (unsigned short)ifr.ifr_index, (int)MiamiIsOnline("sit8"),
                   if_indextoname(1, one) ? one : "none", index && if_indextoname(index, name) ? name : "none");
            calls = 0;
            hooked = "lo0";
            othername = 0;
            traffic("sit8", 5);
            printf("; lo0's hook called for others %lu\n", (unsigned long)othername);
            fflush(stdout);
            configure(NULL);
        }
        WORK_DONE("interfaces", i);
        WORK_END();
        MiamiPFRemoveHook(h);
    }
    return 0;
}
