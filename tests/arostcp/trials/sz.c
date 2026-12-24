#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <net/if_dl.h>
#include <net/route.h>
#include <netinet/in.h>
#include <ifaddrs.h>
#define S(n,v) const int n = (v);
S(l,sizeof(long)) S(ifm,sizeof(struct if_msghdr)) S(ifam,sizeof(struct ifa_msghdr)) S(dat,offsetof(struct if_msghdr,ifm_data)) S(ifd,sizeof(struct if_data)) S(dl,sizeof(struct sockaddr_dl)) S(s6,sizeof(struct sockaddr_in6)) S(ifa,sizeof(struct ifaddrs)) S(al,__alignof__(struct if_data))
