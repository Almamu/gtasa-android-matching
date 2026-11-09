/* Traps in on_init: disabled before its first frame (US2, T042). */
#include "gta_mod.h"

int32_t on_init(void)
{
    __builtin_trap();
}
