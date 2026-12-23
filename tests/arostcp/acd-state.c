/* acd-state - from the boot of the stack, every 100 ms for 11 s: the state
 * of eth0's IPv4 address (RFC 5227) and what a datagram to an unused
 * neighbour and one to a group return. Prints the changes, and whether
 * send failures and a tentative address ever part. */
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
#include <string.h>

struct Library *SocketBase;

static int out(int s, unsigned long to)
{
	struct sockaddr_in d;

	memset(&d, 0, sizeof(d));
	d.sin_len = sizeof(d); d.sin_family = AF_INET; d.sin_port = htons(9);
	d.sin_addr.s_addr = htonl(to);
	return sendto(s, "x", 1, 0, (struct sockaddr *)&d, sizeof(d)) == 1 ? 0 : Errno();
}

int main(void)
{
	int t, last = -2, lu = -2, lm = -2, differ = 0;

	SocketBase = OpenLibrary((void *)"bsdsocket.library", 3);
	if (!SocketBase)
		return 20;
	for (t = 0; t < 110; t++, Delay(5)) {
		int s = socket(AF_INET, SOCK_DGRAM, 0), f = -1, u, m;
		struct ifreq ifr;

		memset(&ifr, 0, sizeof(ifr));
		strcpy(ifr.ifr_name, "eth0");
		if (IoctlSocket(s, SIOCGIFADDR, (char *)&ifr) == 0) {
			struct in_addr a = ((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr;

			f = IoctlSocket(s, SIOCGIFAFLAG_IN, (char *)&ifr) == 0 ? ifr.ifr_addrflags : -1;
			setsockopt(s, IPPROTO_IP, IP_MULTICAST_IF, &a, sizeof(a));
		}
		u = out(s, 0xc0a8a6fe);
		m = out(s, 0xef4d0101);
		if (f != last || u != lu || m != lm)
			printf("%2d.%d s: flags %d, unicast errno %d, multicast errno %d\n", t / 10, t % 10, f, u, m);
		if (f >= 0 && (f != 0) != (m != 0))
			differ++;
		last = f; lu = u; lm = m;
		CloseSocket(s);
	}
	printf("samples where state and multicast result disagree: %d\n", differ);
	CloseLibrary(SocketBase);
	return 0;
}
