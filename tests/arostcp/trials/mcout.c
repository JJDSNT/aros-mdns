/* mcout IFNAME... - one datagram to ff02::1 on each interface: what sendto() says. */
#define __CONFIG_ROADSHOW__
#include "socktest.h"
#include <net/if.h>
#include <defines/miami.h>
struct Library *SocketBase, *MiamiBase;
int main(int argc, char **argv)
{
    int i;
    SocketBase = OpenLibrary("bsdsocket.library", 4);
    MiamiBase = OpenLibrary("miami.library", 0);
    for (i = 1; i < argc; i++) {
        struct sockaddr_in6 to;
        int s = socket(AF_INET6, SOCK_DGRAM, 0), n;
        bzero(&to, sizeof(to));
        to.sin6_len = sizeof(to); to.sin6_family = AF_INET6; to.sin6_port = htons(9);
        to.sin6_scope_id = if_nametoindex(argv[i]);
        inet_pton(AF_INET6, "ff02::1", &to.sin6_addr);
        n = sendto(s, "x", 1, 0, (struct sockaddr *)&to, sizeof(to));
        printf("%s index %d: sendto %d, errno %d\n", argv[i], (int)to.sin6_scope_id, n, n < 0 ? (int)Errno() : 0);
        CloseSocket(s);
    }
    return 0;
}
