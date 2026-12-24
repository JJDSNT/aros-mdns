#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <ifaddrs.h>
void rust_consume(struct ifaddrs *);
int main(void) { struct ifaddrs *l; if (getifaddrs(&l)) return 1; printf("C got %s; ", l->ifa_name ? l->ifa_name : "?"); rust_consume(l); return 0; }
