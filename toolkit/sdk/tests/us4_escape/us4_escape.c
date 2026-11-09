/* Paths that leave a mod's areas, or that some file system would read differently, are refused on every platform
 * (US4, T057; SC-008), and names that differ only in letter case are the same file. */
#include "gta_mod.h"

static int32_t refused = 0, tried = 0;

static void try_open(int32_t area, const char *path, int32_t mode)
{
    int32_t f = gta_file_open(area, path, gta_strlen(path), mode);
    tried++;
    if (f == GTA_ERR_ARGUMENT || f == GTA_ERR_PERMISSION)
        refused++;
    else
    {
        char line[200];
        int32_t pos = 0;
        gta_put_str(line, sizeof(line), &pos, "NOT refused: ");
        gta_put_str(line, sizeof(line), &pos, path);
        gta_log(line, pos);
        gta_file_close(f);
    }
}

int32_t on_init(void)
{
    char line[64], longpath[130], name[2] = {(char)0xe9, 0};
    int32_t pos = 0, i, a, b, n;

    try_open(GTA_AREA_DATA, "/etc/passwd", GTA_MODE_READ);
    try_open(GTA_AREA_DATA, "../x", GTA_MODE_WRITE);
    try_open(GTA_AREA_DATA, "a/../../x", GTA_MODE_WRITE);
    try_open(GTA_AREA_DATA, "C:x", GTA_MODE_WRITE);
    try_open(GTA_AREA_DATA, "a\\b", GTA_MODE_WRITE);
    try_open(GTA_AREA_DATA, "x.", GTA_MODE_WRITE);
    try_open(GTA_AREA_DATA, "a//b", GTA_MODE_WRITE);
    for (i = 0; i < 129; i++)
        longpath[i] = 'a';
    longpath[129] = 0;
    try_open(GTA_AREA_DATA, longpath, GTA_MODE_WRITE);
    try_open(GTA_AREA_DATA, "../other/x", GTA_MODE_WRITE);
    try_open(GTA_AREA_DATA, name, GTA_MODE_WRITE);
    try_open(GTA_AREA_PKG, "x.txt", GTA_MODE_WRITE);
    try_open(GTA_AREA_GAME, "data/default.dat", GTA_MODE_WRITE);
    try_open(7, "x.txt", GTA_MODE_READ);
    gta_put_str(line, sizeof(line), &pos, "refused ");
    gta_put_int(line, sizeof(line), &pos, refused);
    gta_put_str(line, sizeof(line), &pos, " of ");
    gta_put_int(line, sizeof(line), &pos, tried);
    gta_log(line, pos);

    /* DATA.TXT and data.txt name one file */
    a = gta_file_open(GTA_AREA_DATA, "DATA.TXT", 8, GTA_MODE_WRITE);
    gta_file_write(a, "x", 1);
    gta_file_close(a);
    b = gta_file_open(GTA_AREA_DATA, "data.txt", 8, GTA_MODE_READ);
    n = gta_file_size(b);
    gta_file_close(b);
    pos = 0;
    gta_put_str(line, sizeof(line), &pos, "one file in both cases ");
    gta_put_int(line, sizeof(line), &pos, b >= 0 && n == 1);
    gta_log(line, pos);
    return 0;
}
