/* tcpstates.c - with poolstat.c: how many TCP PCBs the stack has in each state,
 * read in place from its own list ("_tcb"), as netstat does. */
#include <sys/param.h>
#include <sys/socket.h>
#include <sys/mbuf.h>
#include <sys/queue.h>
#include <net/route.h>
#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/in_pcb.h>
#include <netinet/ip_var.h>
#include <netinet/tcp.h>
#include <netinet/tcpip.h>
#include <netinet/tcp_timer.h>
#include <netinet/tcp_var.h>
#include <proto/exec.h>
#include <proto/dos.h>

/* n[11]; the number of PCBs, or -1 if the stack kept its lock for a second */
int tcpstates(void *tcb, struct SignalSemaphore *spl, int *n)
{
    struct inpcb *i;
    int all = 0, tries = 0;

    while (!AttemptSemaphore(spl)) {
        if (++tries == 50)
            return -1;
        Delay(1);
    }
    for (i = ((struct inpcbhead *)tcb)->lh_first; i != 0; i = i->inp_list.le_next, all++)
        if (i->inp_ppcb && ((struct tcpcb *)i->inp_ppcb)->t_state <= 10)
            n[((struct tcpcb *)i->inp_ppcb)->t_state]++;
    ReleaseSemaphore(spl);
    return all;
}
