/* Logs 10,000 lines on its first frames: rate-limited, never disabled for it (US2, T042; FR-010). */
#include "gta_mod.h"

static int32_t frames;

void on_frame(void)
{
    int32_t i;
    if (++frames > 3)
        return;
    for (i = 0; i < 10000; i++)
        gta_log_str("flood");
}
