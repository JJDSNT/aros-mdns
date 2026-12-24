struct ifaddrs; int getifaddrs(struct ifaddrs **); void freeifaddrs(struct ifaddrs *); int stdother(void);
int main(void){ struct ifaddrs *l; int r = getifaddrs(&l); freeifaddrs(l); return r + stdother(); }
