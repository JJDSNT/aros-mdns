/*
 * fault-send - AT-M07 without chance: every mbuf allocation of a write
 * fails in turn (mbfault.h), and what the write returned is compared with
 * what the peer gets, by content. Needs a stack built with the hook.
 *
 *  write/N   the write's own allocations: one fails, or all from it on
 *  blocking  the same with a blocking send() of more than the send buffer
 *            holds: it hands its data over in several pieces, and a later
 *            one fails when the peer has the first (AT-M07 itself)
 *  close/N   one allocation of anybody's fails between the write and the
 *            end of the stream: shutdown(), what was waiting, the FIN
 *  datagram  sent whole or not at all
 */
#include "socktest.h"
#include <proto/dos.h>
#include <unistd.h>
#include "mbfault.h"

struct Library *SocketBase;
static struct mbfault fa;
static unsigned char out[300000], in[300000];
#define STALL 4		/* s; an RTO without a round trip measured is 1 s */
#define LIMIT 8		/* wrong cases of a sweep before it is given up */

static unsigned char pattern(long o) { return o * 7 + (o >> 8) * 13 + (o >> 16) * 31; }
static void arm(struct Task *t, long skip, long fail)
{
	fa.task = t; fa.skip = skip; fa.fail = fail; fa.count = fa.hits = 0; fa.armed = 1;
}
static long now(void)
{
	struct DateStamp d;
	DateStamp(&d);
	return (d.ds_Days * 1440 + d.ds_Minute) * 3000 + d.ds_Tick;
}

static long put(int fd, long len, int how, int *err)
{
	struct iovec v[3];
	struct msghdr mh;
	long n;

	*err = 0;
	if (how == 2)
		n = write(fd, out, len);
	else if (how == 1) {
		memset(&mh, 0, sizeof(mh));
		v[0].iov_base = (void *)out; v[0].iov_len = 77777;
		v[1].iov_base = NULL; v[1].iov_len = 0;
		v[2].iov_base = (void *)(out + 77777); v[2].iov_len = len - 77777;
		mh.msg_iov = v; mh.msg_iovlen = 3;
		n = sendmsg(fd, &mh, 0);
	} else
		n = send(fd, out, len, 0);
	if (n < 0 && how != 2)
		*err = Errno();
	return n;
}

/* 0 right; 1 lost or extra bytes; 2 wrong bytes; 3 stalled */
static int drain(int s, long want, long *got)
{
	long t = now(), n, j;

	*got = 0;
	for (;;) {
		n = recv(s, in, sizeof(in), MSG_DONTWAIT);
		if (n == 0)
			return *got == want ? 0 : 1;
		if (n > 0) {
			for (j = 0; j < n; j++)
				if (in[j] != pattern(*got + j))
					return 2;
			*got += n;
			t = now();
		} else if (now() - t > STALL * 50)
			return 3;
		else
			Delay(1);
	}
}

static int sweep(const char *name, int how, long len, long fail, int closing, int step)
{
	static const char *what[4] = { "", "count", "content", "stall" };
	int wrong[4] = { 0 }, cases = 0, bad = 0, partial = 0, refused = 0, on = 1;
	long k, sites = 0;

	for (k = 0; bad < LIMIT; k += step) {
		int c, s, e, r;
		long n, got, seen, hits;

		if (st_tcp_pair(AF_INET, &c, &s) != 0) {
			printf("%s: no connection\n", name);
			return 1;
		}
		if (how == 3) {		/* never for good, whatever is wrong */
			struct timeval tv = { STALL, 0 };

			setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
		} else
			IoctlSocket(c, FIONBIO, (char *)&on);
		if (!closing)
			arm(FindTask(NULL), k, fail);
		n = put(c, len, how, &e);
		if (closing)
			arm(NULL, k, fail);
		else
			fa.armed = 0;
		if (n < 0)
			refused++;
		else if (n < len)
			partial++;
		seen = fa.count; hits = fa.hits;
		shutdown(c, 1);
		r = drain(s, n > 0 ? n : 0, &got);
		fa.armed = 0;
		if (closing) {
			seen = fa.count;
			hits = fa.hits;
		}
		if (seen > sites)
			sites = seen;
		cases++;
		if (r) {
			wrong[r]++;
			if (bad++ < 3)
				printf("  %s, allocation %ld: %s: returned %ld (errno %d), arrived %ld\n",
				       name, k, what[r], n, e, got);
		}
		CloseSocket(c);
		CloseSocket(s);
		if (hits == 0)
			break;		/* past the last one */
	}
	printf("%s %s: %d cases of %ld allocations, %d partial, %d refused; wrong: %d count, %d content, %d stall%s\n",
	       bad ? "FAIL" : "PASS", name, cases, sites, partial, refused,
	       wrong[1], wrong[2], wrong[3], bad >= LIMIT ? " (given up)" : "");
	fflush(stdout);
	return bad != 0;
}

static int datagram(void)
{
	struct sockaddr_storage d;
	unsigned short port;
	int r = st_bound(AF_INET, SOCK_DGRAM, &port), s = socket(AF_INET, SOCK_DGRAM, 0), bad = 0, k, sent = 0, refused = 0;
	socklen_t l = st_loopback(AF_INET, &d, port);

	for (k = 0; k < 200; k++) {
		int n, g, e;

		arm(FindTask(NULL), k, 1);
		n = sendto(s, out, 8000, 0, (struct sockaddr *)&d, l);
		e = n < 0 ? Errno() : 0;
		fa.armed = 0;
		g = sock_wait(r, 0, 1) > 0 ? recv(r, in, sizeof(in), MSG_DONTWAIT) : 0;
		/* an accepted datagram may be lost, never cut; a refused one never comes */
		if ((n != 8000 && !(n == -1 && e == ENOBUFS)) || (g != 0 && g != 8000) || (n < 0 && g > 0)) {
			printf("  datagram, allocation %d: returned %d (errno %d), arrived %d\n", k, n, e, g);
			bad++;
		}
		if (n < 0) refused++; else sent++;
		if (!fa.hits)
			break;
	}
	printf("%s datagram: %d sent, %d refused\n", bad ? "FAIL" : "PASS", sent, refused);
	CloseSocket(r); CloseSocket(s);
	return bad != 0;
}

int main(int argc, char **argv)
{
	int bad = 0, s, which = argc > 1 ? argv[1][0] - '0' : -1;
	long i;

	SocketBase = OpenLibrary((void *)"bsdsocket.library", 3);
	if (!SocketBase)
		return 20;
	for (i = 0; i < (long)sizeof(out); i++)
		out[i] = pattern(i);
	fa.port.mp_Node.ln_Type = NT_MSGPORT;
	fa.port.mp_Node.ln_Name = (char *)MBFAULT_NAME;
	fa.port.mp_Flags = PA_IGNORE;
	NEWLIST(&fa.port.mp_MsgList);
	AddPort(&fa.port);
	/* anything that takes an mbuf: the hook says it is there */
	if ((s = socket(AF_INET, SOCK_DGRAM, 0)) >= 0) {
		struct sockaddr_storage d;
		socklen_t l = st_loopback(AF_INET, &d, htons(9));

		sendto(s, out, 1, 0, (struct sockaddr *)&d, l);
		CloseSocket(s);
	}
	if (!fa.present) {
		printf("SKIP: this stack has no allocation faults\n");
		goto end;
	}
#define RUN(n, x) if (which < 0 || which == n) bad += x
	RUN(0, sweep("send/one", 0, sizeof(out), 1, 0, 1));
	RUN(1, sweep("send/all-from", 0, sizeof(out), 1000000, 0, 1));
	RUN(2, sweep("sendmsg/all-from", 1, sizeof(out), 1000000, 0, 1));
	RUN(3, sweep("write/all-from", 2, sizeof(out), 1000000, 0, 1));
	RUN(4, sweep("small/one", 0, 3000, 1, 0, 1));
	RUN(4, sweep("small/all-from", 0, 3000, 1000000, 0, 1));
	RUN(6, sweep("blocking/one", 3, 200000, 1, 0, 1));
	RUN(6, sweep("blocking/all-from", 3, 200000, 1000000, 0, 1));
	RUN(5, sweep("close/one", 0, 200000, 1, 1, 1));
	RUN(4, datagram());
	printf("%s\n", bad ? "FAULT-SEND FAILED" : "FAULT-SEND PASSED");
end:
	RemPort(&fa.port);
	CloseLibrary(SocketBase);
	return bad ? 10 : 0;
}
