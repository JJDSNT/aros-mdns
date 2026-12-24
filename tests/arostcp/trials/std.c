struct ifaddrs; int getifaddrs(struct ifaddrs **p){ *p = 0; return 42; } void freeifaddrs(struct ifaddrs *p){} int stdother(void){ return 1; }
