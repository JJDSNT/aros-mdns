/*
 * fault-sana - AT-M08 without chance: the replies to the requests an
 * interface had when it was taken down reach the stack late, in either order
 * and with either error drivers give (IOERR_ABORTED, S2ERR_OUTOFSERVICE), and
 * the interface is what the last SIOCSIFFLAGS said, its requests and buffers
 * accounted for. Needs a stack built with the hook (sana-fault.patch).
 */
#include <proto/exec.h>
#include <proto/dos.h>
#include "socktest.h"
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include "sanafault.h"

struct Library *SocketBase;
static struct sanafault fa;
static int s, icmp;
static struct in_addr ours, peer;
static unsigned short seq;
static int failed;

static int flags(int set, int up)
{
	struct ifreq r;

	memset(&r, 0, sizeof(r));
	strcpy(r.ifr_name, "eth0");
	if (IoctlSocket(s, SIOCGIFFLAGS, (char *)&r) != 0)
		return -1;
	if (set) {
		r.ifr_flags = up ? r.ifr_flags | IFF_UP : r.ifr_flags & ~IFF_UP;
		if (IoctlSocket(s, SIOCSIFFLAGS, (char *)&r) != 0)
			return -1;
	}
	return r.ifr_flags & IFF_UP;
}

static int ping(void)
{
	union { struct icmp h; unsigned short w[32]; } p;
	struct sockaddr_in d;
	unsigned long sum = 0;
	int i;

	memset(&p, 0, sizeof(p));
	p.h.icmp_type = ICMP_ECHO;
	p.h.icmp_id = htons(0x5346);
	p.h.icmp_seq = htons(++seq);
	for (i = 0; i < 32; i++)
		sum += p.w[i];
	sum = (sum >> 16) + (sum & 0xffff);
	sum += sum >> 16;
	p.h.icmp_cksum = (unsigned short)~sum;
	memset(&d, 0, sizeof(d));
	d.sin_len = sizeof(d);
	d.sin_family = AF_INET;
	d.sin_addr = peer;
	return sendto(icmp, &p, sizeof(p), 0, (struct sockaddr *)&d, sizeof(d)) < 0 ? Errno() : 0;
}

/* answers to pings since the last call */
static int answers(void)
{
	unsigned char b[256];
	int n, c = 0;

	while ((n = recv(icmp, b, sizeof(b), MSG_DONTWAIT)) > 0)
		if (n >= 28 && b[20] == ICMP_ECHOREPLY && !memcmp(b + 12, &peer, 4))
			c++;
	return c;
}

static int alive(void)
{
	int i, n = 0;

	answers();
	for (i = 0; i < 10; i++) {
		ping();
		Delay(5);
		n += answers();
	}
	return n;
}

static int give_back(int lifo)
{
	struct Node *n;
	int c = 0;

	fa.hold_reads = fa.hold_online = 0;
	Delay(2);
	while ((n = lifo ? RemTail(&fa.list) : RemHead(&fa.list)) != NULL) {
		ReplyMsg((struct Message *)n);
		c++;
	}
	return c;
}

static int renew;		/* down and up after each check: every read sent anew */

static void check(const char *what, int rep, int up, int base)
{
	int isup, n, bad;

	Delay(10);
	isup = flags(0, 0) != 0;
	n = up ? alive() : (Delay(10), 0);
	/* at rest: every read is with the driver, every other request idle */
	bad = isup != up || (up && (n < 9 || fa.sent != fa.wanted)) || (!up && fa.sent != 0) ||
	      fa.sent + fa.idle + fa.events != fa.total || fa.events != 0 || fa.drv_off != 0 ||
	      (up && fa.clusters > base + 2);
	printf("%s: %s #%d: %s, %d of 10 answered, reads %d of %d, idle %d, events %d, requests %d, clusters %d (%d), taken down by an error %d\n",
	       bad ? "FAIL" : "PASS", what, rep, isup ? "up" : "down", n, (int)fa.sent,
	       (int)fa.wanted, (int)fa.idle, (int)fa.events, (int)fa.total, (int)fa.clusters, base,
	       (int)fa.drv_off);
	fflush(stdout);
	failed += bad;
	fa.drv_off = 0;
	if (!up || bad || renew) {
		flags(1, 0); Delay(25); flags(1, 1); Delay(25);
		alive();
		fa.drv_off = 0;
	}
}

int main(void)
{
	struct ifreq r;
	int i, oos, lifo, late, base;

	SocketBase = OpenLibrary((void *)"bsdsocket.library", 3);
	if (!SocketBase)
		return 20;
	s = socket(AF_INET, SOCK_DGRAM, 0);
	icmp = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	memset(&r, 0, sizeof(r));
	strcpy(r.ifr_name, "eth0");
	if (s < 0 || icmp < 0 || IoctlSocket(s, SIOCGIFADDR, (char *)&r) != 0) {
		printf("SKIP: no eth0\n");
		return 0;
	}
	ours = peer = ((struct sockaddr_in *)&r.ifr_addr)->sin_addr;
	((unsigned char *)&peer)[3] = 1;
	st_ready_wait("eth0", ours);
	fa.port.mp_Node.ln_Name = (char *)SANAFAULT_NAME;
	fa.port.mp_Node.ln_Type = NT_MSGPORT;
	fa.port.mp_Flags = PA_IGNORE;
	NEWLIST(&fa.port.mp_MsgList);
	NEWLIST(&fa.list);
	AddPort(&fa.port);
	i = alive();
	if (!fa.present) {
		printf("SKIP: the stack has no hook\n");
		RemPort(&fa.port);
		return 0;
	}
	base = fa.clusters;
	printf("start: %d of 10 answered, reads %d of %d, requests %d, clusters %d\n", i,
	       (int)fa.sent, (int)fa.wanted, (int)fa.total, base);

	for (oos = 0; oos < 2; oos++)
		for (lifo = 0; lifo < 2; lifo++)
			for (late = 0; late < 2; late++)
				for (i = 0; i < 3; i++) {
					char what[80];
					int n = 0;

					fa.oos = oos;
					fa.held = 0;
					fa.hold_reads = 1;
					flags(1, 0);
					Delay(3);	/* the stack has them: held */
					if (!late)
						n = give_back(lifo);
					flags(1, 1);
					if (late) {
						Delay(3);
						n = give_back(lifo);
					}
					sprintf(what, "%s, %s first, %s up (%d)", oos ? "OUTOFSERVICE" : "ABORTED",
						lifo ? "last" : "oldest", late ? "after" : "just before", n);
					check(what, i, 1, base);
				}

	/* half before, half after the interface is up again */
	for (i = 0; i < 3; i++) {
		struct Node *n;
		int k = 0;

		fa.oos = 1; fa.held = 0; fa.hold_reads = 1;
		flags(1, 0);
		Delay(3);
		while (k++ < fa.held / 2 && (n = RemHead(&fa.list)) != NULL)
			{ fa.hold_reads = 0; ReplyMsg((struct Message *)n); }
		flags(1, 1);
		give_back(1);
		check("half before, half after up", i, 1, base);
	}

	renew = 1;
	/* the device went offline by itself and is back; before the stack has
	 * the event, the interface is taken down: it stays down */
	for (i = 0; i < 3; i++) {
		fa.oos = 0;
		fa.held = 0;
		fa.hold_online = 1;
		fa.fail_reads = 1;
		ping();
		Delay(10);
		flags(1, 0);
		printf("held %d events; ", (int)fa.held);
		Delay(3);
		give_back(0);
		fa.drv_off = 0;
		check("ONLINE event from before the interface was taken down", i, 0, base);
	}
	/* the same, and it is put up before the event is seen */
	for (i = 0; i < 3; i++) {
		fa.held = 0;
		fa.hold_online = 1;
		fa.fail_reads = 1;
		ping();
		Delay(10);
		flags(1, 1);
		printf("held %d events; ", (int)fa.held);
		Delay(3);
		give_back(0);
		fa.drv_off = 0;
		check("ONLINE event after SIOCSIFFLAGS put it up", i, 1, base);
	}
	/* and by the event alone, as always */
	fa.fail_reads = 1;
	ping();
	Delay(10);
	fa.drv_off = 0;
	check("the event brings it back", 0, 1, base);

	RemPort(&fa.port);
	printf("%d failed\n", failed);
	CloseSocket(icmp);
	CloseSocket(s);
	CloseLibrary(SocketBase);
	return failed ? 5 : 0;
}
