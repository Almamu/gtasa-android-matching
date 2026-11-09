/* One of two mods with the same id (US2, T041): the first by file name loads, the second is refused. */
#include "gta_mod.h"

int32_t on_init(void)
{
    gta_log_str("dup_b here");
    return 0;
}
