/* getifa-fault - the public getifaddrs() (its source is compiled in here:
 * -DSRC='"path"' -D__BSD_VISIBLE=1) with its malloc() failing, one call after the other, and
 * with addresses added to lo0 between the size and the list, a few times and
 * without end. Every way out must leave NULL, an errno and no memory. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static int calls, live, failat, grow, grown, retries;
static void more(void);

static void *t_malloc(size_t n)
{
    void *p;

    calls++;
    if (calls == failat)
        return NULL;
    if (grow > 0) {
        grow--;
        more();
    }
    if ((p = malloc(n)) != NULL)
        live++;
    return p;
}

static void t_free(void *p)
{
    live -= p != NULL;
    free(p);
}

#define malloc t_malloc
#define free t_free
#include SRC
#undef malloc
#undef free

#include <proto/bsdsocket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/in_var.h>

struct Library *SocketBase;
static int s6;

static int alias(int add, int n)
{
    struct in6_aliasreq r;

    bzero(&r, sizeof(r));
    strcpy(r.ifra_name, "lo0");
    r.ifra_addr.sin6_len = r.ifra_prefixmask.sin6_len = sizeof(r.ifra_addr);
    r.ifra_addr.sin6_family = r.ifra_prefixmask.sin6_family = AF_INET6;
    r.ifra_addr.sin6_addr.s6_addr[0] = 0x20;
    r.ifra_addr.sin6_addr.s6_addr[1] = 0x01;
    r.ifra_addr.sin6_addr.s6_addr[2] = 0x0d;
    r.ifra_addr.sin6_addr.s6_addr[3] = 0xb8;
    r.ifra_addr.sin6_addr.s6_addr[14] = n >> 8;
    r.ifra_addr.sin6_addr.s6_addr[15] = n;
    memset(&r.ifra_prefixmask.sin6_addr, 0xff, 16);
    r.ifra_lifetime.ia6t_vltime = r.ifra_lifetime.ia6t_pltime = 0xffffffff;
    return IoctlSocket(s6, add ? SIOCAIFADDR_IN6 : SIOCDIFADDR_IN6, (char *)&r);
}

/* a quarter more than there is: more than the slack in the size */
static void more(void)
{
    int i, n = 4 + grown / 4;

    for (i = 0; i < n; i++)
        if (alias(1, ++grown) != 0)
            printf("alias %d refused\n", grown);
}

static void run(const char *what, int fail, int growths, int want)
{
    struct ifaddrs *l = (struct ifaddrs *)1, *i;
    int r, n = 0, e;

    calls = live = 0;
    failat = fail;
    grow = growths;
    errno = 0;
    r = getifaddrs(&l);
    e = errno;
    for (i = l; r == 0 && i != NULL; i = i->ifa_next)
        n++;
    if (r == 0)
        freeifaddrs(l);
    printf("%s %s: %d errno %d list %s entries %d mallocs %d left %d\n",
           (r == 0 ? 0 : e) == want && live == 0 && (r == 0 || l == NULL) ? "PASS" : "FAIL",
           what, r, r ? e : 0, l ? "yes" : "NULL", n, calls, live);
}

int main(void)
{
    SocketBase = OpenLibrary((CONST_STRPTR)"bsdsocket.library", 4);
    s6 = socket(AF_INET6, SOCK_DGRAM, 0);
    run("plain", 0, 0, 0);
    run("first malloc fails", 1, 0, ENOMEM);
    run("second malloc fails", 2, 0, ENOMEM);
    run("grows once", 0, 1, 0);
    run("grows 4 times", 0, 4, 0);
    run("grows every time", 0, 5, ENOMEM);
    run("plain", 0, 0, 0);
    while (grown > 0)
        alias(0, grown--);
    run("plain", 0, 0, 0);
    CloseSocket(s6);
    CloseLibrary(SocketBase);
    return 0;
}
