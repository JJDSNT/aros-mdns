/*
    Copyright (C) 2026, The AROS Development Team. All rights reserved.

    CUnit tests for send() on a TCP socket while the stack is out of network
    buffers: what it returns is what it took. A write larger than the send
    buffer goes to TCP in several rounds; when the buffers ran out in a later
    one, send() returned ENOBUFS, although the peer got the earlier rounds.
    The caller could not know: sending again duplicated data, giving up cut
    the stream.

    Many connections over the loopback are filled, with nobody reading,
    until the stack has no buffers left; then a little is read here and
    there, so that writes of several sizes and ways fail at different
    points. At the end everything is read, and each connection must have
    delivered exactly the bytes its writes returned, by content, and none
    may stall. A datagram is sent whole or not at all.

    Usage:  cunit-net-sendmem
*/

#include "socktest.h"
#include <sys/mbuf.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/tcp_timer.h>
#include <netinet/tcp_var.h>
#include <devices/timer.h>
#include <proto/timer.h>
#include <proto/miami.h>
struct Library *MiamiBase;

#include <proto/dos.h>
#include <bsdsocket/socketbasetags.h>
#include <stdlib.h>
#include <unistd.h>

struct Library *SocketBase = NULL;

#define PAIRS       160             /* 256 KB each: more than the stack may use */
#define BIG         300000          /* several rounds of the send buffer */
#define STEPS       48              /* writes with only a little memory free */
#define STALL       20              /* seconds without a byte: a stall */

enum { W_SEND, W_SENDMSG, W_WRITE, W_BLOCKING };

struct conn {
    int c, s;
    long accepted, received;
    int bad, eof, rerr, serr; long at;
};

static struct conn conns[PAIRS];
static unsigned char *out, *in;
static long nobufs, shorts;

/* the byte at an offset of a connection's stream; no short period */
static unsigned char pattern(int i, long off)
{
    return (unsigned char)(off * 7 + (off >> 8) * 13 + (off >> 16) * 31 + i);
}

static void nonblocking(int fd, int on)
{
    IoctlSocket(fd, FIONBIO, (char *)&on);
}

/* One write of len bytes, counted as the stack says. 1 for ENOBUFS. */
static int put(int i, long len, int how)
{
    struct conn *k = &conns[i];
    struct msghdr mh;
    struct iovec iov[3];
    long n, j;
    int e = 0;

    for (j = 0; j < len; j++)
        out[j] = pattern(i, k->accepted + j);
    switch (how) {
    case W_SENDMSG:
        bzero(&mh, sizeof(mh));
        iov[0].iov_base = (void *)out;
        iov[0].iov_len = len / 3;
        iov[1].iov_base = (void *)(out + len / 3);
        iov[1].iov_len = 0;
        iov[2].iov_base = (void *)(out + len / 3);
        iov[2].iov_len = len - len / 3;
        mh.msg_iov = iov;
        mh.msg_iovlen = 3;
        n = sendmsg(k->c, &mh, 0);
        break;
    case W_WRITE:
        n = write(k->c, out, len);
        break;
    case W_BLOCKING:                /* SO_SNDTIMEO ends it */
        nonblocking(k->c, 0);
        n = send(k->c, out, len, 0);
        if (n < 0)
            e = Errno();
        nonblocking(k->c, 1);
        break;
    default:
        n = send(k->c, out, len, 0);
        break;
    }
    if (n < 0) {
        if (how != W_BLOCKING)
            e = how == W_WRITE ? ENOBUFS : Errno();
        if (e == ENOBUFS)
            nobufs++;
        return e == ENOBUFS;
    }
    if (n < len)
        shorts++;
    k->accepted += n;
    return 0;
}

/* Read up to max bytes of a connection; how many. */
static long seconds(void);
static long get(int i, long max)
{
    struct conn *k = &conns[i];
    long n, j;

    n = recv(k->s, in, max, 0);
    if (n < 0 && Errno() != EWOULDBLOCK && k->rerr == 0) { k->rerr = Errno(); k->at = seconds(); }
    if (n == 0)
        k->eof = 1;
    if (n <= 0)
        return 0;
    for (j = 0; j < n; j++)
        if (in[j] != pattern(i, k->received + j)) {
            k->bad = 1;
            break;
        }
    k->received += n;
    return n;
}

static long seconds(void)
{
    struct DateStamp ds;

    DateStamp(&ds);
    return (ds.ds_Days * 1440L + ds.ds_Minute) * 60L + ds.ds_Tick / TICKS_PER_SECOND;
}

static struct mbstat *mb;
struct Device *TimerBase;
static struct timerequest tmr;
static unsigned long upms(void)
{
    struct timeval tv;
    if (TimerBase == NULL) { if (OpenDevice("timer.device", UNIT_VBLANK, (struct IORequest *)&tmr, 0)) return 0; TimerBase = tmr.tr_node.io_Device; }
    GetUpTime(&tv);
    return tv.tv_sec * 1000UL + tv.tv_usec / 1000;
}
static struct tcpstat *ts, was;
static void tcpnow(const char *when)
{
    if (ts == NULL && (ts = FindKernelVar("_tcpstat")) == NULL) { printf("\n    no _tcpstat"); return; }
#define D(f) (unsigned long)(ts->f - was.f)
    printf("\n    tcp %s up %lu ms date %ld s: rexmt timeouts %lu, timeoutdrop %lu, keepdrop %lu, keeptimeo %lu, persist %lu, drops %lu, ackwar %lu, paws %lu, rexmit pkts %lu, sndacks %lu, rcvpack %lu, dup %lu", when, upms(), seconds(),
        D(tcps_rexmttimeo), D(tcps_timeoutdrop), D(tcps_keepdrops), D(tcps_keeptimeo), D(tcps_persisttimeo), D(tcps_drops), D(tcps_rcvackwar), D(tcps_pawsdrop), D(tcps_sndrexmitpack), D(tcps_sndacks), D(tcps_rcvpack), D(tcps_rcvduppack));
    was = *ts;
}
static void pool(const char *when, long t)
{
    unsigned long used = 0; int i;

    if (mb == NULL && (mb = FindKernelVar("_mbstat")) == NULL) { printf("\n    no _mbstat"); return; }
    for (i = 1; i < MTCOUNT; i++) used += mb->m_mtypes[i];
    printf("\n    pool %s %ld s: mbufs %lu free %ld, clusters %lu free %lu, %lu KB, data %u header %u", when, t,
           (unsigned long)mb->m_mbufs, (long)(mb->m_mbufs - used), (unsigned long)mb->m_clusters,
           (unsigned long)mb->m_clfree, (unsigned long)mb->m_memused / 1024, mb->m_mtypes[MT_DATA], mb->m_mtypes[MT_HEADER]);
}

static void exhaust(int how)
{
    long lastpool = 0, moved = 0;
    struct sockaddr_storage dst;
    socklen_t dlen;
    unsigned short port;
    struct timeval tv = { 0, 200000 };
    int i, u, r, made = 0, partial = 0, wrong = 0, bad = 0, stalled = 0, left;
    long last, t0;

    nobufs = shorts = 0;
    bzero(conns, sizeof(conns));
    for (i = 0; i < PAIRS; i++) {
        if (st_tcp_pair(st_any_family(), &conns[i].c, &conns[i].s) != 0)
            break;
        nonblocking(conns[i].c, 1);
        nonblocking(conns[i].s, 1);
        setsockopt(conns[i].c, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
        made++;
    }
    CU_ASSERT_EQUAL(made, PAIRS);
    r = st_bound(st_any_family(), SOCK_DGRAM, &port);
    u = socket(st_any_family(), SOCK_DGRAM, 0);
    dlen = st_loopback(st_any_family(), &dst, port);

    /* nobody reads: until there are no buffers */
    for (i = 0; i < made && nobufs < 4; i++)
        put(i, BIG, how == W_BLOCKING ? W_SEND : how);
    CU_ASSERT(nobufs > 0 || shorts > 0);

    /* a little is free each time, more and more of it */
    for (i = 0; i < STEPS && made > 0; i++) {
        int n;

        if (i % 12 == 0) { tcpnow("writing"); pool("writing", i); }
        get(i % made, 1500L * (i + 1));
        put((i * 7 + 3) % made, i & 1 ? BIG : 1000L * (i + 1), how);
        n = sendto(u, out, 8000, 0, (struct sockaddr *)&dst, dlen);
        if (n != 8000 && n != -1)
            partial++;
    }
    CU_ASSERT_EQUAL(partial, 0);

    /* everything is read; what was taken arrives, and nothing else */
    CloseSocket(u);
    CloseSocket(r);
    for (i = 0; i < made; i++)
        shutdown(conns[i].c, 1);
    last = t0 = seconds();
    tcpnow("at the end of the writes"); pool("at the end of the writes", 0);
    do {
        long got = 0; int q; static int pass;
        if (pass++ < 6) { unsigned long lo = ~0UL, hi = 0, bo = 0, gone = 0; for (q = 0; q < made; q++) { struct tcp_info ti; socklen_t tl = sizeof(ti); bzero(&ti, sizeof(ti)); getsockopt(conns[q].c, IPPROTO_TCP, TCP_INFO, &ti, &tl); if (ti.tcpi_state == 0) { gone++; continue; } if (ti.tcpi_rto < lo) lo = ti.tcpi_rto; if (ti.tcpi_rto > hi) hi = ti.tcpi_rto; bo += ti.tcpi_snd_rexmitpack; } printf("\n    pass %d: rto %lu..%lu us, rexmitted %lu, gone %lu", pass, lo, hi, bo, gone); tcpnow("pass"); }

        left = 0;
        for (i = 0; i < made; i++)
            if (!conns[i].eof) {
                got += get(i, BIG);
                left += !conns[i].eof;
            }
        moved += got;
        if (seconds() - t0 >= lastpool + 3) { long owed = 0; int q; lastpool = seconds() - t0; tcpnow("draining"); for (q = 0; q < made; q++) owed += conns[q].accepted - conns[q].received; pool("draining", lastpool); printf("; read %ld, still owed %ld, open %d", moved, owed, left); moved = 0; }
        if (got > 0)
            last = seconds();
        else if (left)
            Delay(1);
    } while (left && seconds() - last < STALL);
    tcpnow("end");
    { int q, e60 = 0, idle60 = 0; for (q = 0; q < made; q++) { int v = 0; socklen_t vl = sizeof(v); getsockopt(conns[q].c, SOL_SOCKET, SO_ERROR, &v, &vl); conns[q].serr = v; if (v == 60) { e60++; if (conns[q].accepted == 0) idle60++; } } printf("\n    dropped with ETIMEDOUT: %d, %d of them had sent nothing", e60, idle60); }
    printf("\n    drained after %ld s", seconds() - t0);
    for (i = 0; i < made; i++) {
        struct conn *k = &conns[i];
        struct tcp_info ti; socklen_t l = sizeof(int), tl = sizeof(ti);

        if (!k->eof || k->received != k->accepted) {
            bzero(&ti, sizeof(ti));
            getsockopt(k->c, IPPROTO_TCP, TCP_INFO, &ti, &tl);
            printf("\n    #%d taken %ld arrived %ld eof %d; recv errno %d at %ld s, sender's SO_ERROR %d, state %d rto %lu cwnd %lu",
                   i, k->accepted, k->received, k->eof, k->rerr, k->rerr ? k->at - t0 : -1L, k->serr, ti.tcpi_state,
                   (unsigned long)ti.tcpi_rto, (unsigned long)ti.tcpi_snd_cwnd);
        }

        if (k->bad)
            bad++;
        if (!k->eof)
            stalled++;
        else if (k->received != k->accepted) {
            if (wrong++ < 3)
                printf("\n    connection %d: %ld bytes taken, %ld arrived",
                       i, k->accepted, k->received);
        }
        CloseSocket(k->c);
        CloseSocket(k->s);
    }
    printf("\n    %d connections, %ld ENOBUFS, %ld short; %d wrong counts, %d bad, %d stalled ",
           made, nobufs, shorts, wrong, bad, stalled);
    CU_ASSERT_EQUAL(wrong, 0);
    CU_ASSERT_EQUAL(bad, 0);
    CU_ASSERT_EQUAL(stalled, 0);
}

void testSENDMEM_SEND(void) { exhaust(W_SEND); }
void testSENDMEM_SENDMSG(void) { exhaust(W_SENDMSG); }
void testSENDMEM_WRITE(void) { exhaust(W_WRITE); }
void testSENDMEM_BLOCKING(void) { exhaust(W_BLOCKING); }

/* and the stack is none the worse for it */
void testSENDMEM_AFTER(void)
{
    int c = -1, s = -1;

    CU_ASSERT_FATAL(st_tcp_pair(st_any_family(), &c, &s) == 0);
    CU_ASSERT_EQUAL(st_oneway(c, s, 1000000), 0);
    CloseSocket(c);
    CloseSocket(s);
}

int init_suite(void)
{
    return SocketBase == NULL || out == NULL || in == NULL ? -1 : 0;
}

int clean_suite(void)
{
    return 0;
}

int main(void)
{
    CU_pSuite p;

    SocketBase = OpenLibrary("bsdsocket.library", 3);
    MiamiBase = OpenLibrary("miami.library", 0);
    if (SocketBase == NULL) {
        printf("bsdsocket.library not available - skipping SENDMEM tests\n");
        return 0;
    }
    SocketBaseTags(SBTM_SETVAL(SBTC_DTABLESIZE), 2 * PAIRS + 16, TAG_DONE);
    out = malloc(BIG);
    in = malloc(BIG);
    if (CU_initialize_registry() != CUE_SUCCESS)
        goto end;
    p = CU_add_suite("SENDMEM_Suite", init_suite, clean_suite);
    if (p == NULL ||
        !st_add_test(p, "send()", testSENDMEM_SEND, ST_ANY) ||
        !st_add_test(p, "sendmsg()", testSENDMEM_SENDMSG, ST_ANY) ||
        !st_add_test(p, "write()", testSENDMEM_WRITE, ST_ANY) ||
        !st_add_test(p, "send() on a blocking socket", testSENDMEM_BLOCKING, ST_ANY) ||
        !st_add_test(p, "a transfer afterwards", testSENDMEM_AFTER, ST_ANY))
    {
        CU_cleanup_registry();
        goto end;
    }
    /* once, without the automated run of the others: it takes all the stack's buffers */
    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();
    CU_cleanup_registry();
end:
    free(in);
    free(out);
    CloseLibrary(SocketBase);
    return CU_get_error();
}
