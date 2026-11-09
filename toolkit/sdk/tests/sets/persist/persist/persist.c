/* A counter in the mod's data area, kept between runs (US4, T056): the set runs twice with the same user area, and
 * the second run sees the first's file (persist.expect, persist.expect2). */
#include "gta_mod.h"

int32_t on_init(void)
{
    char buf[4] = {0};
    char line[32];
    int32_t pos = 0, count = 0, f;

    f = gta_file_open(GTA_AREA_DATA, "runs.txt", 8, GTA_MODE_READ);
    if (f >= 0 && gta_file_read(f, buf, 1) == 1)
        count = buf[0] - '0';
    gta_file_close(f);
    count++;
    buf[0] = (char)('0' + count);
    f = gta_file_open(GTA_AREA_DATA, "runs.txt", 8, GTA_MODE_WRITE);
    gta_file_write(f, buf, 1);
    gta_file_close(f);
    gta_put_str(line, sizeof(line), &pos, "run ");
    gta_put_int(line, sizeof(line), &pos, count);
    gta_log(line, pos);
    return 0;
}
