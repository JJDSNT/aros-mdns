/* TEST ONLY (aros-mdns tests/arostcp/fault): see racelist.c */
#ifndef NET_RACEPOINT_H
#define NET_RACEPOINT_H
#include <aros/debug.h>
#include <sys/time.h>
#include <sys/synch.h>

static inline void race_point(const char *who, struct ifaddr *ifa)
{
    static const unsigned char pfx[8] = { 0x20, 0x01, 0x0d, 0xb8, 0x4d, 0x54, 0x00, 0xec };
    struct timeval t0, t;
    struct MsgPort *port;
    struct ifnet *ifp;
    struct ifaddr *p;

    if(ifa->ifa_addr->sa_family != AF_INET6 || bcmp((char *)ifa->ifa_addr + 8, pfx, 8) != 0)
        return;
    Forbid();
    port = FindPort("AROSTCP.racepoint");
    Permit();
    if(port == NULL)
        return;
    GetUpTime(&t0);
    do {
        spl_t s = splimp();     /* for this look alone: a reader without spl stays without */

        for(ifp = ifnet_list, p = NULL; ifp && p != ifa; ifp = ifp->if_next)
            for(p = ifp->if_addrlist; p && p != ifa; p = p->ifa_next)
                ;
        splx(s);
        GetUpTime(&t);
        if(p != ifa) {
            bug("[RACE] %s: the address was FREED while it was being read, after %ld s\n", who,
                (long)(t.tv_sec - t0.tv_sec));
            return;
        }
    } while(t.tv_sec - t0.tv_sec < 6);
    bug("[RACE] %s: the address stayed for the 6 s\n", who);
}
#endif
