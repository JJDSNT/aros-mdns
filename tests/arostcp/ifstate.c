/* ifstate [SECONDS] - what a test finds in the stack, every 100 ms (default
 * 12 s), printed when it changes: every address of eth0 and eth1 with its
 * state, the interfaces' indices, and whether an IPv6 address can be bound
 * (errno). Run before and after a program to see what it leaves behind;
 * netstat -rn of the pair's C: shows the routes. */
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/socket.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/errno.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/in_var.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Library *SocketBase;

static void name6(const struct in6_addr *a, char *o)
{
	int i;

	for (i = 0; i < 16; i += 2)
		o += sprintf(o, i ? ":%x" : "%x", a->s6_addr[i] << 8 | a->s6_addr[i + 1]);
}

static void state(char *o, size_t n)
{
	struct in6_ifreq req[32];
	struct in6_ifconf ifc;
	char a[64];
	int s6 = socket(AF_INET6, SOCK_DGRAM, 0), s4 = socket(AF_INET, SOCK_DGRAM, 0), i;

	o[0] = 0;
	for (i = 0; i < 2; i++) {
		struct ifreq ifr;
		int idx = 0;

		memset(&ifr, 0, sizeof(ifr));
		sprintf(ifr.ifr_name, "eth%d", i);
		if (IoctlSocket(s4, SIOCGIFINDEX, (char *)&ifr) == 0)
			idx = ifr.ifr_index;
		snprintf(o + strlen(o), n - strlen(o), "  eth%d index %d", i, idx);
		if (IoctlSocket(s4, SIOCGIFADDR, (char *)&ifr) == 0 && IoctlSocket(s4, SIOCGIFAFLAG_IN, (char *)&ifr) == 0)
			snprintf(o + strlen(o), n - strlen(o), ", IPv4 flags %d", (int)ifr.ifr_addrflags);
	}
	memset(req, 0, sizeof(req));
	memset(&ifc, 0, sizeof(ifc));
	ifc.ifc6_len = sizeof(req);
	ifc.ifc6_req = req;
	if (IoctlSocket(s6, SIOCGLIFADDR, (char *)&ifc) == 0)
		for (i = 0; i < (int)(ifc.ifc6_len / sizeof(req[0])); i++) {
			struct in6_ifreq f;
			struct sockaddr_in6 b = req[i].ifr_ifru.ifru_addr;
			int fl = -1, e = 0, s;

			if (strncmp(req[i].ifr_name, "eth", 3) != 0)
				continue;
			memset(&f, 0, sizeof(f));
			strcpy(f.ifr_name, req[i].ifr_name);
			f.ifr_ifru.ifru_addr = b;
			if (IoctlSocket(s6, SIOCGIFAFLAG_IN6, (char *)&f) == 0)
				fl = f.ifr_ifru.ifru_flags6;
			b.sin6_len = sizeof(b); b.sin6_family = AF_INET6; b.sin6_port = 0;
			if (IN6_IS_ADDR_LINKLOCAL(&b.sin6_addr)) {
				struct ifreq x;
				memset(&x, 0, sizeof(x)); strcpy(x.ifr_name, req[i].ifr_name);
				IoctlSocket(s4, SIOCGIFINDEX, (char *)&x);
				b.sin6_scope_id = x.ifr_index;
			}
			s = socket(AF_INET6, SOCK_DGRAM, 0);
			if (bind(s, (struct sockaddr *)&b, sizeof(b)) != 0)
				e = Errno();
			CloseSocket(s);
			name6(&b.sin6_addr, a);
			snprintf(o + strlen(o), n - strlen(o), "\n     %s %s flags %#x, bind errno %d", req[i].ifr_name, a, fl, e);
		}
	CloseSocket(s6);
	CloseSocket(s4);
}

int main(int argc, char **argv)
{
	static char now[4096], last[4096];
	int t, end = (argc > 1 ? atoi(argv[1]) : 12) * 10;

	SocketBase = OpenLibrary((void *)"bsdsocket.library", 3);
	if (!SocketBase)
		return 20;
	for (t = 0; t <= end; t++, Delay(5)) {
		state(now, sizeof(now));
		if (strcmp(now, last) != 0) {
			printf("%2d.%d s:%s\n", t / 10, t % 10, now);
			strcpy(last, now);
		}
	}
	CloseLibrary(SocketBase);
	return 0;
}
