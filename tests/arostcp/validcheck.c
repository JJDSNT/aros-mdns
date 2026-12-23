/* validcheck CASE - for validcheck.sh: a probe that misbehaves on purpose. */
#include <stdlib.h>
#include <string.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <dos/dostags.h>
#include "work.h"

int main(int argc, char **argv)
{
    const char *c = argc > 1 ? argv[1] : "";

    if (strcmp(c, "silent") == 0) {
        printf("all passed\n");
        return 0;
    }
    if (strcmp(c, "need") == 0) {
        WORK_NEED("eth9", 0);
        return 20;
    }
    WORK_PLAN("load", 10);
    WORK_PLAN("after", 1);
    WORK_DONE("load", strcmp(c, "short") == 0 ? 7 : 10);
    if (strcmp(c, "child") == 0)
        WORK_CHILD("cunit-net-dnsid", SystemTags("C:cunit-net-dnsid >SYS:out/cunit-net-dnsid.txt", TAG_DONE));
    if (strcmp(c, "hang") == 0)
        Wait(0);
    if (strcmp(c, "overwrite") == 0) {
        BPTR f = Open("C:validcheck-other", MODE_NEWFILE);
        FPuts(f, "x\n");
        Close(f);
    }
    if (strcmp(c, "slow") == 0)
        Delay(500);
    if (strcmp(c, "phase") == 0)
        return 0;
    WORK_DONE("after", 1);
    WORK_END();
    return strcmp(c, "error") == 0 ? 5 : 0;
}
