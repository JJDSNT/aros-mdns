/* getifa [stop] - what the public getifaddrs() gives, and its errno, on
 * whatever stack there is, or on none. No library base is opened here.
 * stop: with the list in hand end the stack (CTRL-C to the owner of its
 * port), check the list has not changed, and ask again. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if_dl.h>
#include <ifaddrs.h>
#include <exec/types.h>
#include <dos/dos.h>
#include <exec/ports.h>
#include <proto/exec.h>
#include <proto/dos.h>

static unsigned sum(const struct ifaddrs *ifa, int *n)
{
    unsigned h = 5381;
    const unsigned char *p;
    int i;

    for (*n = 0; ifa != NULL; ifa = ifa->ifa_next, ++*n) {
        for (p = (const unsigned char *)ifa->ifa_name; *p; p++)
            h = h * 33 + *p;
        for (i = 0, p = (const unsigned char *)ifa->ifa_addr; i < ifa->ifa_addr->sa_len; i++)
            h = h * 33 + p[i];
        if (ifa->ifa_netmask != NULL)
            for (i = 0, p = (const unsigned char *)ifa->ifa_netmask; i < ifa->ifa_netmask->sa_len; i++)
                h = h * 33 + p[i];
        h = h * 33 + ifa->ifa_flags;
    }
    return h;
}

static struct ifaddrs *get(void)
{
    struct ifaddrs *l = (struct ifaddrs *)1;
    int r, n;
    unsigned h;

    errno = 0;
    r = getifaddrs(&l);
    h = r == 0 ? sum(l, &n) : (n = 0);
    printf("getifaddrs %d errno %d list %s entries %d sum %08x\n", r, errno, l ? "yes" : "NULL", n, h);
    return l;
}

int main(int argc, char **argv)
{
    struct ifaddrs *l = get();

    if (argc > 1 && strcmp(argv[1], "stop") == 0) {
        struct MsgPort *p;
        struct Task *t = NULL;
        int i, n = 0;
        unsigned h;

        Forbid();
        if ((p = FindPort("AROSTCP")) != NULL && (t = p->mp_SigTask) != NULL)
            Signal(t, SIGBREAKF_CTRL_C);
        Permit();
        for (i = 0; i < 50; i++) {
            Delay(10);
            Forbid();
            p = FindPort("AROSTCP");
            Permit();
            if (p == NULL)
                break;
        }
        h = sum(l, &n);
        printf("stack signalled %s, its port %s; the list: entries %d sum %08x\n", t ? "yes" : "NO",
               p ? "STILL THERE" : "gone", n, h);
        freeifaddrs(l);
        l = get();
    }
    freeifaddrs(l);
    return 0;
}
