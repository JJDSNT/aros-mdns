/* rtolife [LIMIT] - how long a connection holds out that gets no answer (AT-M36;
 * RFC 1122, 4.2.3.5: 100 s at the least). Over the loopback, whose host route
 * is made to reject; looked at each second, for LIMIT (140) seconds. Then the
 * route is put back: does what was sent arrive? Asks the stack for nothing newer
 * than SO_ERROR, so that it runs on old ones too (no TCP_INFO before #2155). */
#include "socktest.h"
#include "work.h"
#include <net/route.h>
#include <proto/dos.h>
#include <stdlib.h>

struct Library *SocketBase;

static int route(int type, int flags)
{
	struct { struct rt_msghdr h; struct sockaddr_in dst, gate; } m;
	int s = socket(PF_ROUTE, SOCK_RAW, 0), r = 0;

	if (s < 0)
		return Errno();
	memset(&m, 0, sizeof(m));
	m.h.rtm_msglen = sizeof(m);
	m.h.rtm_version = RTM_VERSION;
	m.h.rtm_type = type;
	m.h.rtm_flags = RTF_UP | RTF_HOST | flags;
	m.h.rtm_addrs = RTA_DST | RTA_GATEWAY;
	m.h.rtm_seq = 1;
	m.dst.sin_len = m.gate.sin_len = sizeof(m.dst);
	m.dst.sin_family = m.gate.sin_family = AF_INET;
	m.dst.sin_addr.s_addr = m.gate.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (send(s, (char *)&m, sizeof(m), 0) < 0)
		r = Errno();
	CloseSocket(s);
	return r;
}

static long now(void)
{
	struct DateStamp d;

	DateStamp(&d);
	return (d.ds_Days * 1440L + d.ds_Minute) * 60 + d.ds_Tick / TICKS_PER_SECOND;
}

int main(int argc, char **argv)
{
	int limit = argc > 1 ? atoi(argv[1]) : 140, c, s, i, moved = 0, err = 0, shut, got;
	socklen_t len = sizeof(err);
	char b = 'x';
	long t0, t;

	if ((SocketBase = OpenLibrary("bsdsocket.library", 3)) == NULL)
		return 20;
	WORK_PLAN("roundtrips", 20);
	WORK_PLAN("shut", 1);
	WORK_PLAN("silent", 1);
	WORK_PLAN("reopened", 1);
	if (st_tcp_pair(AF_INET, &c, &s) != 0)
		return 20;
	for (i = 0; i < 20; i++)
		moved += send(c, &b, 1, 0) == 1 && recv(s, &b, 1, 0) == 1 &&
			 send(s, &b, 1, 0) == 1 && recv(c, &b, 1, 0) == 1;
	WORK_DONE("roundtrips", moved);
	shut = route(RTM_DELETE, 0) == 0 && route(RTM_ADD, RTF_REJECT) == 0;
	WORK_DONE("shut", shut);
	send(c, &b, 1, 0);
	Delay(50);
	WORK_DONE("silent", sock_wait(s, 0, 0) == 0);
	for (t0 = now() - 1; (t = now() - t0) < limit; Delay(50))
		if (getsockopt(c, SOL_SOCKET, SO_ERROR, &err, &len) == 0 && err != 0)
			break;
	if (err)
		printf("given up after %ld s, error %d\n", t, err);
	else
		printf("still there after %ld s\n", t);
	WORK_DONE("reopened", route(RTM_DELETE, RTF_REJECT) == 0 && route(RTM_ADD, 0) == 0);
	got = sock_wait(s, 0, 70) > 0 && recv(s, &b, 1, 0) == 1;
	printf("the way open again: %s, %ld s after the start\n", got ? "the data arrives" : "nothing arrives", now() - t0);
	CloseSocket(c);
	CloseSocket(s);
	WORK_END();
	CloseLibrary(SocketBase);
	return 0;
}
