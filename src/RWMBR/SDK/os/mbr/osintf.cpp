#include "ostypes.h"
#include "../../src/plcore/balibtyp.h"
#include <time.h>

int _rwpathisabsolute(const RwChar *path)
{
    return (path[0] == '\\') ||
           (((path[0] >= 'a' && path[0] <= 'z') || (path[0] >= 'A' && path[0] <= 'Z')) && path[1] == ':');
}

RwChar *_rwgetcurrenttime(RwChar *buffer, RwInt32 bufSiz)
{
    time_t t;
    RwChar *timeString;

    time(&t);
    timeString = ctime(&t);

    if (timeString && rwstrlen(timeString) < (RwUInt32)(bufSiz - 1))
    {
        rwstrcpy(buffer, timeString);
        return buffer;
    }

    return NULL;
}
