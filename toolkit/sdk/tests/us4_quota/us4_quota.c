/* The data area's quota and the open-file limit (US4, T058): writes stop with -7, opens with -4, the mod stays
 * loaded. */
#include "gta_mod.h"

static char chunk[65536];

static void say(const char *what, int32_t value)
{
    char line[80];
    int32_t pos = 0;
    gta_put_str(line, sizeof(line), &pos, what);
    gta_put_str(line, sizeof(line), &pos, " ");
    gta_put_int(line, sizeof(line), &pos, value);
    gta_log(line, pos);
}

int32_t on_init(void)
{
    int32_t f, r = 0, kib = 0, opened = 0, i;
    int32_t handles[20];

    f = gta_file_open(GTA_AREA_DATA, "big.bin", 7, GTA_MODE_WRITE);
    while ((r = gta_file_write(f, chunk, sizeof(chunk))) > 0)
        kib += r / 1024;
    gta_file_close(f);
    say("writes stopped with", r);
    say("KiB written", kib);
    for (i = 0; i < 20; i++)
    {
        handles[i] = gta_file_open(GTA_AREA_DATA, "big.bin", 7, GTA_MODE_READ);
        if (handles[i] < 0)
            break;
        opened++;
    }
    say("opens stopped with", i < 20 ? handles[i] : 0);
    say("files open at once", opened);
    for (i = 0; i < opened; i++)
        gta_file_close(handles[i]);
    /* truncating gives the space back */
    f = gta_file_open(GTA_AREA_DATA, "big.bin", 7, GTA_MODE_WRITE);
    say("after truncating, a write", gta_file_write(f, chunk, 1024));
    gta_file_close(f);
    return 0;
}
