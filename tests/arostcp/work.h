/* work.h - a probe says what it is going to do and what it did, for valid.py:
 * a run whose load did not happen is INVALID, whatever else it printed.
 *   WORK plan PHASE N    before it: exactly N operations ("N+": at least N)
 *   WORK done PHASE N    after it: how many were carried out. An operation
 *                        that was tried and refused by the stack is done if
 *                        that is what is being measured, and not if it was
 *                        needed to put the stack into the state measured.
 *   WORK child PROG RC   a program that the probe ran, and its return code
 *   WORK need WHAT 1|0   what it depends on, and whether it is there (another
 *                        program goes into run-guest.sh's ALSO as well)
 *   WORK end             last of all */
#ifndef WORK_H
#define WORK_H
#include <stdio.h>
#define WORK_PLAN(phase, n) (printf("\nWORK plan %s %d\n", phase, (int)(n)), fflush(stdout))
#define WORK_ATLEAST(phase, n) (printf("\nWORK plan %s %d+\n", phase, (int)(n)), fflush(stdout))
#define WORK_DONE(phase, n) (printf("\nWORK done %s %d\n", phase, (int)(n)), fflush(stdout))
#define WORK_CHILD(prog, rc) (printf("\nWORK child %s %d\n", prog, (int)(rc)), fflush(stdout))
#define WORK_NEED(what, there) (printf("\nWORK need %s %d\n", what, (there) ? 1 : 0), fflush(stdout))
#define WORK_END() (printf("\nWORK end\n"), fflush(stdout))
#endif
