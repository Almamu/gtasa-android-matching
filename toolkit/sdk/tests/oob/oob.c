/* Reads past the end of its own memory on its third frame: an out-of-bounds trap, the mod disabled, never the game's
 * memory (US2, T042). */
#include "gta_mod.h"

static int32_t frames;
volatile int32_t sink;

void on_frame(void)
{
    if (++frames == 3)
        sink = *(volatile int32_t *)0x7ffffff0;
}
