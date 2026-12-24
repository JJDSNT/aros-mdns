import sys
B='workbench/network/stacks/AROSTCP/bsdsocket/'
open(B+'net/racepoint.h','w').write('''/* TEST ONLY (aros-mdns tests/arostcp/fault): see lookrace.c */
#ifndef NET_RACEPOINT_H
#define NET_RACEPOINT_H
#include <aros/debug.h>
#include <sys/time.h>
#include <sys/synch.h>

void race_point_if(const char *who, struct ifnet *held)
{
    struct timeval t0, t;
    struct MsgPort *port;
    struct ifnet *ifp;

    if(held == NULL || strcmp(held->if_name, "sit") != 0)
        return;
    Forbid();
    port = FindPort("AROSTCP.racepoint");
    Permit();
    if(port == NULL)
        return;
    GetUpTime(&t0);
    do {
        spl_t s = splimp();     /* for this look alone */

        for(ifp = ifnet; ifp && ifp != held; ifp = ifp->if_next)
            ;
        splx(s);
        GetUpTime(&t);
        if(ifp == NULL) {
            bug("[RACE] %s: the interface was REMOVED while it was in use, after %ld s\\n", who,
                (long)(t.tv_sec - t0.tv_sec));
            return;
        }
    } while(t.tv_sec - t0.tv_sec < 6);
    bug("[RACE] %s: the interface stayed for the 6 s\\n", who);
}
#endif
''')
p=B+'api/miami_api.c'; s=open(p,encoding='latin-1').read()
for a,b in (("        ifp = ifunit(name);\n        if(ifp)\n            online","MiamiIsOnline"),("    ifp = ifunit(name);\n    if(ifp)\n        ifupdown","MiamiOnOffline")):
    assert s.count(a)==1
    l=a.split("\n"); ind=l[0][:len(l[0])-len(l[0].lstrip())]
    s=s.replace(a,l[0]+"\n"+ind+'race_point_if("%s", ifp);\n'%b+"\n".join(l[1:]))
a="AROS_LH1(int, MiamiIsOnline,"; assert s.count(a)==1
s=s.replace(a,"void race_point_if(const char *who, struct ifnet *held); /* TEST ONLY */\n"+a)
open(p,'w',encoding='latin-1').write(s)
p=B+'net/if.c'; s=open(p,encoding='latin-1').read()
a="void ifupdown(struct ifnet *ifp, int up)"; assert s.count(a)==1
open(p,'w',encoding='latin-1').write(s.replace(a,"#include <net/racepoint.h>\n"+a))
