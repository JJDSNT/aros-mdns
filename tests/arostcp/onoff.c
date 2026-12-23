/* onoff IFNAME - what MiamiOnOffline(name, online) does with online 0 and 1:
 * MiamiIsOnline() before and after each. The name must not be the interface
 * something else depends on. */
#include "socktest.h"
#include <proto/dos.h>
#include <defines/miami.h>

struct Library *SocketBase, *MiamiBase;

int main(int argc, char **argv)
{
    char *name = argc > 1 ? argv[1] : "sit0";

    MiamiBase = OpenLibrary("miami.library", 0);
    printf("%s: online %d at first", name, (int)MiamiIsOnline(name));
    MiamiOnOffline(name, 0);
    printf("; after MiamiOnOffline(0) %d", (int)MiamiIsOnline(name));
    MiamiOnOffline(name, 1);
    printf("; after MiamiOnOffline(1) %d", (int)MiamiIsOnline(name));
    MiamiOnOffline(name, 0);
    printf("; after MiamiOnOffline(0) %d\n", (int)MiamiIsOnline(name));
    CloseLibrary(MiamiBase);
    return 0;
}
