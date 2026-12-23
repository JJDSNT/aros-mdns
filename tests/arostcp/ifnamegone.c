/* ifnamegone - AT-M03: the name and the index of an interface that was removed,
 * asked of SIOCGIFNAME and of libnet.a (link with it): ENXIO from both. */
#define main ifgone_main
#include "cunit-net-ifgone.c"
#undef main
#include <errno.h>

int main(void)
{
    char name[IFNAMSIZ];
    unsigned index;
    int s, i;

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    MiamiBase = OpenLibrary("miami.library", 0);
    load_config();
    s = socket(AF_INET, SOCK_DGRAM, 0);
    configure("sit8");
    index = (if_nametoindex)("sit8");
    for (i = 0; i < 2; i++) {
        struct ifreq ifr;
        int r;

        bzero(&ifr, sizeof(ifr));
        ifr.ifr_index = index;
        r = IoctlSocket(s, SIOCGIFNAME, (char *)&ifr);
        printf("%s: SIOCGIFNAME(%u) %d \"%s\" errno %d", i ? "removed" : "there", index, r, r ? "" : ifr.ifr_name, r ? (int)Errno() : 0);
        errno = 0;
        printf("; if_indextoname %s", (if_indextoname)(index, name) ? name : "NULL");
        printf(" errno %d", errno);
        errno = 0;
        r = (if_nametoindex)("sit8");
        printf("; if_nametoindex %d errno %d\n", r, errno);
        configure(NULL);
    }
    CloseSocket(s);
    CloseLibrary(MiamiBase);
    CloseLibrary(SocketBase);
    return 0;
}
