/* sysctlnull read|set|both - MiamiSysCtl() as a BSD program calls sysctl()
 * without a length (AT-M18): set a value without asking for the old one; or
 * with a buffer whose length is not given. Afterwards another task sees
 * whether the stack still answers. */
#include "socktest.h"
#include <proto/dos.h>
#include <dos/dostags.h>
#include <sys/sysctl.h>
#include <netinet/in.h>
#include <defines/miami.h>

struct Library *SocketBase, *MiamiBase;
static volatile int answered, called, rc = -99;
static const char *how;

static void caller(void)
{
    LONG name[4] = { CTL_NET, PF_INET, IPPROTO_TCP, 10 /* TCPCTL_PMTUD */ }, val = 0, old = -1;
    struct Library *MiamiBase = OpenLibrary("miami.library", 0);

    called = 1;
    rc = strcmp(how, "set") == 0 ? MiamiSysCtl(name, 4, NULL, NULL, &val, sizeof(val), 0) :
         strcmp(how, "read") == 0 ? MiamiSysCtl(name, 4, &old, NULL, NULL, 0, 0) :
                                    MiamiSysCtl(name, 4, NULL, NULL, NULL, 0, 0);
    called = 2;
    CloseLibrary(MiamiBase);
}

static void prober(void)
{
    struct Library *SocketBase = OpenLibrary("bsdsocket.library", 4);
    int s = SocketBase != NULL ? socket(AF_INET, SOCK_DGRAM, 0) : -1;

    if (s >= 0)
        CloseSocket(s);
    answered = s >= 0 ? 1 : -1;
    if (SocketBase != NULL)
        CloseLibrary(SocketBase);
}

int main(int argc, char **argv)
{
    LONG name[4] = { CTL_NET, PF_INET, IPPROTO_TCP, 10 /* TCPCTL_PMTUD */ }, val = -1, len = sizeof(val);

    how = argc > 1 ? argv[1] : "set";
    CreateNewProcTags(NP_Entry, (IPTR)caller, NP_Name, (IPTR)"sysctlnull caller", TAG_DONE);
    Delay(100);
    printf("%s: the call %s, result %d\n", how, called == 2 ? "returned" : "DID NOT RETURN", rc);
    CreateNewProcTags(NP_Entry, (IPTR)prober, NP_Name, (IPTR)"sysctlnull prober", TAG_DONE);
    Delay(150);
    printf("%s: the stack %s\n", how, answered == 1 ? "answers" : "DOES NOT ANSWER any more");
    fflush(stdout);
    if (answered == 1) {
        MiamiBase = OpenLibrary("miami.library", 0);
        printf("%s: read again %d, val %d\n", how, (int)MiamiSysCtl(name, 4, &val, &len, NULL, 0, 0), (int)val);
        CloseLibrary(MiamiBase);
    }
    return 0;
}
