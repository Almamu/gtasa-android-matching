/* An endless loop on its fifth frame: stopped by the instruction budget and disabled; the game and the other mods go
 * on (US2, T042). */
#include "gta_mod.h"

static int32_t frames;
volatile int32_t spin;

void on_frame(void)
{
    if (++frames == 5)
        for (;;)
            spin++;
}
