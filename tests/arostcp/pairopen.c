/* pairopen ROUNDS [PAIRS] - ROUNDS times PAIRS (160) loopback connections opened as
 * st_tcp_pair() does, all kept open, then closed; for each that fails, the step it
 * failed at, errno and how long it waited. */
#include "socktest.h"
#include "work.h"
#include <proto/dos.h>
#include <stdlib.h>
#include <bsdsocket/socketbasetags.h>

struct Library *SocketBase;
static int fds[800];

static long ticks(void)
{
	struct DateStamp d;

	DateStamp(&d);
	return d.ds_Minute * 3000L + d.ds_Tick;
}

int main(int argc, char **argv)
{
	int rounds = argc > 1 ? atoi(argv[1]) : 10, pairs = argc > 2 ? atoi(argv[2]) : 160, r, i, n, tried = 0, failed = 0;
	

	if ((SocketBase = OpenLibrary("bsdsocket.library", 3)) == NULL)
		return 20;
	SocketBaseTags(SBTM_SETVAL(SBTC_DTABLESIZE), 2 * pairs + 16, TAG_DONE);
	WORK_PLAN("opens", rounds * pairs);
	for (r = 0; r < rounds; r++) {
		for (i = n = 0; i < pairs; i++) {
			struct sockaddr_storage ss, own;
			unsigned short port = 0;
			socklen_t len;
			const char *step = "listen";
			int l, c = -1, a = -1, on = 1, e = 0;
			long t0 = ticks();

			tried++;
			l = st_bound(AF_INET, SOCK_STREAM, &port);
			if (l >= 0 && listen(l, 5) == 0) {
				step = "socket";
				if ((c = socket(AF_INET, SOCK_STREAM, 0)) >= 0) {
					IoctlSocket(c, FIONBIO, (char *)&on);
					len = st_loopback(AF_INET, &ss, port);
					step = "connect";
					if (connect(c, (struct sockaddr *)&ss, len) == 0 || Errno() == EINPROGRESS) {
						step = "wait for the listener";
						if (sock_wait(l, 0, 3) > 0) {
							step = "accept";
							len = sizeof(ss);
							if ((a = accept(l, (struct sockaddr *)&ss, &len)) >= 0) {
								step = "wait for the client";
								if (sock_wait(c, 1, 3) > 0)
									step = NULL;
							}
						}
					}
				}
			}
			if (step) {
				int so = -1;

				e = Errno();
				len = sizeof(so);
				if (c >= 0) getsockopt(c, SOL_SOCKET, SO_ERROR, &so, &len);
				memset(&own, 0, sizeof(own));
				len = sizeof(own);
				if (c >= 0) getsockname(c, (struct sockaddr *)&own, &len);
				printf("round %d, connection %d: %s, errno %d, SO_ERROR %d, %ld ticks; port %d, own %d\n", r, i, step, e, so,
				       ticks() - t0, ntohs(port), ntohs(((struct sockaddr_in *)&own)->sin_port));
				failed++;
			}
			if (l >= 0) CloseSocket(l);
			if (c >= 0) fds[n++] = c;
			if (a >= 0) fds[n++] = a;
		}
		while (n > 0) CloseSocket(fds[--n]);
	}
	printf("%d opened, %d failed\n", tried, failed);
	WORK_DONE("opens", tried);
	WORK_END();
	CloseLibrary(SocketBase);
	return 0;
}
