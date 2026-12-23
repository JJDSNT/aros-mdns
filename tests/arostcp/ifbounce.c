/* ifbounce [IFNAME] - minimal reproduction of AT-M08, no CUnit: the
 * interface is taken down and, after n ticks (20 ms), brought up; its flags,
 * the state of its IPv4 address (SIOCGIFAFLAG_IN: 1 tentative) and what a
 * datagram returns are printed as they change, for 9 s. Between the cases an
 * interface left down is recovered with down, 1 s, up. */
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
static const char *name = "eth0";
static int s;

static int set(int up)
{
	struct ifreq r;

	memset(&r, 0, sizeof(r));
	strncpy(r.ifr_name, name, sizeof(r.ifr_name) - 1);
	if (IoctlSocket(s, SIOCGIFFLAGS, (char *)&r) != 0)
		return -1;
	r.ifr_flags = up ? r.ifr_flags | IFF_UP : r.ifr_flags & ~IFF_UP;
	return IoctlSocket(s, SIOCSIFFLAGS, (char *)&r);
}

static void state(int *fl, int *ad, int *er)
{
	struct ifreq r;
	struct sockaddr_in d;

	memset(&r, 0, sizeof(r));
	strncpy(r.ifr_name, name, sizeof(r.ifr_name) - 1);
	*fl = IoctlSocket(s, SIOCGIFFLAGS, (char *)&r) == 0 ? r.ifr_flags & (IFF_UP | IFF_DRV_RUNNING) : -1;
	*ad = -1;
	if (IoctlSocket(s, SIOCGIFADDR, (char *)&r) == 0) {
		d = *(struct sockaddr_in *)&r.ifr_addr;
		if (IoctlSocket(s, SIOCGIFAFLAG_IN, (char *)&r) == 0)
			*ad = r.ifr_addrflags;
		d.sin_port = htons(9);
		((unsigned char *)&d.sin_addr)[3] = 1;
		*er = sendto(s, "x", 1, 0, (struct sockaddr *)&d, sizeof(d)) == 1 ? 0 : Errno();
	}
}

int main(int argc, char **argv)
{
	static const int wait[] = { 0, 1, 2, 5, 50, 0 };
	int i, t, fl, ad, er = 0;

	if (argc > 1)
		name = argv[1];
	SocketBase = OpenLibrary((void *)"bsdsocket.library", 3);
	if (!SocketBase)
		return 20;
	s = socket(AF_INET, SOCK_DGRAM, 0);
	for (t = 0; t < 100; t++, Delay(5)) {	/* the address probed first */
		state(&fl, &ad, &er);
		if (ad == 0)
			break;
	}
	printf("start: flags %x address %d send %d\n", fl, ad, er);
	for (i = 0; i < 6; i++) {
		int lf = -2, la = -2, le = -2;

		set(0);
		if (wait[i])
			Delay(wait[i]);
		set(1);
		printf("down, %d ticks, up:\n", wait[i]);
		for (t = 0; t < 450; t += 2, Delay(2)) {
			state(&fl, &ad, &er);
			if (fl != lf || ad != la || er != le)
				printf("  %4d ms: %s%s, address %d, send errno %d\n", t * 20,
				       fl & IFF_UP ? "UP" : "down", fl & IFF_DRV_RUNNING ? " RUNNING" : "", ad, er);
			lf = fl; la = ad; le = er;
		}
		printf("  => %s\n", (fl & IFF_UP) && er == 0 ? "ok" : "LEFT DOWN");
		fflush(stdout);
		if (!(fl & IFF_UP)) {
			set(0); Delay(50); set(1); Delay(50);
			state(&fl, &ad, &er);
			printf("  recovered: %s\n", fl & IFF_UP ? "yes" : "no");
		}
	}
	CloseSocket(s);
	CloseLibrary(SocketBase);
	return 0;
}
