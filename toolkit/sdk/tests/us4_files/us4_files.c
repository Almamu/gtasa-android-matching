/* Files (US4, T056): reads the game's data/default.dat through game:, writes data:settings.txt and reads it back. */
#include "gta_mod.h"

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
    char buf[64];
    int32_t f, n, i, same = 1;
    static const char text[] = "volume=7\n";

    f = gta_file_open(GTA_AREA_GAME, "data/default.dat", 16, GTA_MODE_READ);
    say("game file opened", f >= 0);
    n = gta_file_read(f, buf, sizeof(buf));
    say("game file has bytes", n > 0 && gta_file_size(f) > 0);
    say("game file closed", gta_file_close(f));
    /* the same file in other letter cases is the same file */
    f = gta_file_open(GTA_AREA_GAME, "DATA/Default.DAT", 16, GTA_MODE_READ);
    say("game file in capitals", f >= 0);
    gta_file_close(f);

    f = gta_file_open(GTA_AREA_DATA, "cfg/settings.txt", 16, GTA_MODE_WRITE);
    say("settings opened for writing", f >= 0);
    say("wrote", gta_file_write(f, text, sizeof(text) - 1));
    say("reading a file opened for writing", gta_file_read(f, buf, 4));
    gta_file_close(f);
    f = gta_file_open(GTA_AREA_DATA, "cfg/settings.txt", 16, GTA_MODE_READ);
    n = gta_file_read(f, buf, sizeof(buf));
    for (i = 0; i < n && i < (int32_t)sizeof(text) - 1; i++)
        same = same && buf[i] == text[i];
    say("read back the same", n == (int32_t)sizeof(text) - 1 && same);
    say("writing a file opened for reading", gta_file_write(f, text, 1));
    gta_file_close(f);
    return 0;
}
