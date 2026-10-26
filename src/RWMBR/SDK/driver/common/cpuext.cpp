// CPU extension queries: none on ARM.
#include "../../src/plcore/batypes.h"

void _rwCPUGetCPUName(RwChar *cpuName)
{
    cpuName[0] = '\0';
}

RwBool _rwCPUHaveMMX()
{
    return FALSE;
}

RwBool _rwCPUHaveSSE()
{
    return FALSE;
}

RwBool _rwCPUHaveSSE2()
{
    return FALSE;
}

RwBool _rwCPUHave3DNow()
{
    return FALSE;
}
