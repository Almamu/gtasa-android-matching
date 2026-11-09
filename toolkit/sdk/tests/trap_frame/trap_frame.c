/* Traps on its tenth frame: disabled alone, the others keep running. */
#include "gta_mod.h"

static int32_t frames;

void on_frame(void)
{
    if (++frames == 10)
    {
        gta_log_str("trapping now");
        __builtin_trap();
    }
}
