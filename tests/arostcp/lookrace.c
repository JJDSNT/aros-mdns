/* lookrace - AT-M14, with a stack built with fault/race-lookup.patch: a task is
 * held inside MiamiIsOnline() or MiamiOnOffline() between finding "sit8" and
 * using it (up to 6 s) while a reload removes sit8. The stack says on the
 * serial log whether the interface was freed meanwhile ([RACE]); this says
 * how long the reload took. */
#define main ifgone_main
#include "cunit-net-ifgone.c"
#undef main

static const char *what;
static volatile int inside;

static void reader(void)
{
    struct Library *MiamiBase = OpenLibrary("miami.library", 0);

    inside = 1;
    if (*what == 'i')
        MiamiIsOnline("sit8");
    else
        MiamiOnOffline("sit8", 1);
    inside = 2;
    CloseLibrary(MiamiBase);
}

int main(int argc, char **argv)
{
    static const char *const calls[] = { "isonline", "onoffline" };
    struct DateStamp a, b;
    struct MsgPort *port;
    int i;

    SocketBase = OpenLibrary("bsdsocket.library", 4);
    MiamiBase = OpenLibrary("miami.library", 0);
    load_config();
    for (i = 0; i < 2; i++) {
        LONG r;

        what = calls[i];
        inside = 0;
        printf("%s: add %d", what, (int)configure("sit8"));
        port = CreateMsgPort();
        port->mp_Node.ln_Name = "AROSTCP.racepoint";
        AddPort(port);
        CreateNewProcTags(NP_Entry, (IPTR)reader, NP_Name, (IPTR)"lookrace reader", TAG_DONE);
        Delay(50);
        printf(", the reader is %s", inside == 1 ? "held" : "NOT held");
        DateStamp(&a);
        r = configure(NULL);
        DateStamp(&b);
        printf(", remove %d after %d ms", (int)r,
               (int)((b.ds_Minute - a.ds_Minute) * 60000 + (b.ds_Tick - a.ds_Tick) * 20));
        while (inside != 2)
            Delay(5);
        RemPort(port);
        DeleteMsgPort(port);
        printf(", index now %d\n", (int)if_nametoindex("sit8"));
        fflush(stdout);
    }
    return 0;
}
