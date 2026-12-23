/* sanafault.h - the completions of a SANA-II interface's requests held back
 * and changed on demand, for tests only. The program that wants it adds a
 * public port of this layout; a stack built with fault/sana-fault.patch looks
 * for it at each reply. A normal stack has no trace of it. */
#ifndef SANAFAULT_H
#define SANAFAULT_H
#include <exec/ports.h>
#include <exec/lists.h>
#define SANAFAULT_NAME "AROSTCP.sanafault"
struct sanafault {
	struct MsgPort port;
	struct List list;		/* the replies held, oldest first */
	volatile LONG hold_reads;	/* hold the reads that were aborted */
	volatile LONG hold_online;	/* hold S2EVENT_ONLINE replies */
	volatile LONG oos;		/* an aborted read held: S2ERR_OUTOFSERVICE,
					 * as drivers that flush at S2_OFFLINE */
	volatile LONG fail_reads;	/* so many good reads: the same error */
	volatile LONG held;
	volatile LONG present;		/* set by the stack: it has the hook */
	/* the first interface's requests, after each round of replies */
	volatile LONG total, idle, wanted, sent, events;
	volatile LONG clusters;		/* mbuf clusters in use */
	volatile LONG drv_off;		/* times it was taken down by an error */
};
#endif
