/* mbfault.h - failures of mbuf allocations on demand, for tests only.
 * The program that wants them adds a public port of this layout; a stack
 * built with fault/mbuf-fault.patch looks for it at each allocation. A
 * normal stack has no trace of it. */
#ifndef MBFAULT_H
#define MBFAULT_H
#include <exec/ports.h>
#define MBFAULT_NAME "AROSTCP.mbfault"
struct mbfault {
	struct MsgPort port;
	struct Task *task;		/* whose allocations; NULL: everyone's */
	volatile LONG armed;
	volatile LONG skip;		/* let this many through... */
	volatile LONG fail;		/* ...then fail this many */
	volatile LONG count;		/* allocations seen while armed */
	volatile LONG hits;		/* failed */
	volatile LONG present;		/* set by the stack: it has the hook */
};
#endif
