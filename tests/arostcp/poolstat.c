/* poolstat [SECONDS [STEP]] - AT-P01, AT-P02: the mbuf pool as it is, and whether a new
 * connection and 1 MB go through, every STEP (5) seconds. Reads the stack's own
 * statistics in place; needs no patch. "header" counts, of idle connections,
 * tcpcb's t_template, an mbuf each.
 * poolstat during PROGRAM: runs it, and a line whenever the pool moved by much.
 * poolstat idle N client|server|both: N connections opened, each carries 1 KB,
 * closed by the client first, by the server first or by both at once; the pool
 * and the PCBs' states before, open and closed, and until they are gone. */
#include "socktest.h"
#include "work.h"
#include <stdlib.h>
#include <bsdsocket/socketbasetags.h>
#include <sys/mbuf.h>
#include <proto/miami.h>
#include <proto/dos.h>
#include <dos/dostags.h>

struct Library *SocketBase, *MiamiBase;
static struct mbstat *mb;
static void *tcb;
static struct SignalSemaphore *spl;
int tcpstates(void *tcb, struct SignalSemaphore *spl, int *n);

static void show(const char *when)
{
    static const struct { int type; const char *name; } t[] = {
        { MT_DATA, "data" }, { MT_HEADER, "header" }, { MT_SONAME, "name" }, { MT_FTABLE, "frag" } };
    unsigned long used = 0;
    int i;

    for (i = 1; i < MTCOUNT; i++)
        used += mb->m_mtypes[i];
    printf("%-8s mbufs %5lu, free %5ld; clusters %4lu, free %4lu; %4lu KB; denied %lu;", when,
           (unsigned long)mb->m_mbufs, (long)(mb->m_mbufs - used), (unsigned long)mb->m_clusters,
           (unsigned long)mb->m_clfree, (unsigned long)mb->m_memused / 1024, (unsigned long)mb->m_drops);
    for (i = 0; i < 4; i++)
        printf(" %s %u", t[i].name, mb->m_mtypes[t[i].type]);
    if (tcb != NULL) {
        int n[11] = { 0 }, all = tcpstates(tcb, spl, n);

        printf("; PCBs %d: listen %d, established %d, TIME_WAIT %d, others %d", all, n[1], n[4], n[10],
               all - n[1] - n[4] - n[10]);
    }
}

static volatile int running;
static volatile LONG result = -1;
static const char *command;
static BPTR output;

static void runner(void)
{
    result = SystemTags(command, SYS_Output, (IPTR)output, TAG_DONE);
    running = 0;
}

int main(int argc, char **argv)
{
    int secs = argc > 1 ? atoi(argv[1]) : 0, step = argc > 2 ? atoi(argv[2]) : 5, i;
    char when[16];

    SocketBase = OpenLibrary("bsdsocket.library", 3);
    MiamiBase = OpenLibrary("miami.library", 0);
    mb = FindKernelVar("_mbstat");
    tcb = FindKernelVar("_tcb");
    spl = FindKernelVar("_spl_semaphore");
    WORK_NEED("_mbstat", mb != NULL);
    WORK_NEED("_tcb", tcb != NULL);
    WORK_NEED("_spl_semaphore", spl != NULL);
    if (mb == NULL || tcb == NULL || spl == NULL)
        return 20;
    if (argc > 2 && strcmp(argv[1], "during") == 0) {
        static struct mbstat last;
        BPTR nil = Open("NIL:", MODE_NEWFILE), in = Open("NIL:", MODE_OLDFILE);
        const char *prog = FilePart(argv[2]);
        char file[80];

        /* its own output, as run-guest.sh keeps that of a test */
        sprintf(file, "SYS:out/%s.txt", prog);
        output = Open(file, MODE_NEWFILE);
        WORK_PLAN("program", 1);
        WORK_ATLEAST("samples", 5);
        show("before");
        printf("\n");
        running = 1;
        command = argv[2];
        CreateNewProcTags(NP_Entry, (IPTR)runner, NP_Name, (IPTR)"poolstat's program", NP_StackSize, 65536,
                          NP_Output, (IPTR)nil, NP_Input, (IPTR)in, TAG_DONE);
        for (i = 0; running; i++) {
            Delay(10);
            /* a line when it moved by much: 100 mbufs or 25 clusters */
            if (labs((long)(mb->m_mtypes[1] + mb->m_mtypes[2]) - (long)(last.m_mtypes[1] + last.m_mtypes[2])) > 100 ||
                labs((long)mb->m_clfree - (long)last.m_clfree) > 25 || mb->m_clusters != last.m_clusters) {
                last = *mb;
                sprintf(when, "%d.%d s", i / 5, i % 5 * 2);
                show(when);
                printf("\n");
            }
        }
        show("after");
        Close(output);
        WORK_DONE("samples", i);
        WORK_DONE("program", result != -1);
        if (result != -1)
            WORK_CHILD(prog, result);
        WORK_END();
        return 0;
    }
    if (argc > 2 && strcmp(argv[1], "idle") == 0) {
        static int c[300], s[300];
        static char data[1000];
        int got, r, carried = 0;
        int n = step > 300 ? 300 : step;

        WORK_PLAN("connect", n);
        WORK_PLAN("carry", n);
        WORK_PLAN("close", n);
        SocketBaseTags(SBTM_SETVAL(SBTC_DTABLESIZE), 2 * n + 16, TAG_DONE);
        show("before");
        for (i = 0; i < n; i++) {
            if (st_tcp_pair(AF_INET, &c[i], &s[i]) != 0)
                break;
            /* not st_oneway(): its fd_set is too small for so many */
            send(c[i], data, sizeof(data), 0);
            for (got = 0; got < (int)sizeof(data) && (r = recv(s[i], data, sizeof(data), 0)) > 0; got += r)
                ;
            carried += got == (int)sizeof(data);
        }
        WORK_DONE("connect", i);
        WORK_DONE("carry", carried);
        n = i;
        printf("\n");
        show("open");
        for (i = 0; i < n; i++) {
            /* client, server: that end closes first and the other once it has
             * read the end of file; both: at once */
            int first = argc > 3 && strcmp(argv[3], "server") == 0 ? s[i] : c[i];
            int second = first == c[i] ? s[i] : c[i];

            CloseSocket(first);
            if (argc > 3 && strcmp(argv[3], "both") != 0)
                while (recv(second, data, sizeof(data), 0) > 0)
                    ;
            CloseSocket(second);
        }
        WORK_DONE("close", n);
        Delay(50);
        printf(" (%d)\n", n);
        show("closed");
        printf("\n");
        secs = 70;
        step = 10;
    }
    if (step < 1)
        step = 1;
    WORK_PLAN("observe", secs / step + 1);
    for (i = 0; i <= secs; i += step) {
        int c = -1, s = -1, r = -1, p;

        sprintf(when, "%d s", i);
        show(when);
        if ((p = st_tcp_pair(AF_INET, &c, &s)) == 0) {
            r = st_oneway(c, s, 1000000);
            CloseSocket(c);
            CloseSocket(s);
        }
        printf("; connect %s, 1 MB %s\n", p == 0 ? "ok" : "FAILS", r == 0 ? "whole" : "BROKEN");
        fflush(stdout);
        if (i + step <= secs)
            Delay(step * 50);
    }
    WORK_DONE("observe", i / step);
    WORK_END();
    return 0;
}
