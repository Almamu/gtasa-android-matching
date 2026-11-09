/* The mod's own package (US1, T024): reads data/text/greeting.txt as pkg:text/greeting.txt, in two reads; a missing
 * file, a write and a path leaving the package are refused. */
#include "gta_mod.h"

static void log_result(const char *what, int32_t result)
{
    char line[64];
    int32_t pos = 0;
    gta_put_str(line, sizeof(line), &pos, what);
    gta_put_str(line, sizeof(line), &pos, " ");
    gta_put_int(line, sizeof(line), &pos, result);
    gta_log(line, pos);
}

int32_t on_init(void)
{
    char text[64], line[96];
    int32_t pos = 0, n, size, i;
    int32_t file = gta_file_open(GTA_AREA_PKG, "text/greeting.txt", 17, GTA_MODE_READ);

    if (file < 0)
    {
        log_result("open failed", file);
        return 0;
    }
    size = gta_file_size(file);
    n = gta_file_read(file, text, 6);
    n += gta_file_read(file, text + n, (int32_t)sizeof(text) - n);
    while (n > 0 && text[n - 1] == '\n')
        n--;
    gta_put_str(line, sizeof(line), &pos, "size ");
    gta_put_int(line, sizeof(line), &pos, size);
    gta_put_str(line, sizeof(line), &pos, ": ");
    for (i = 0; i < n && pos < (int32_t)sizeof(line); i++)
        line[pos++] = text[i];
    gta_log(line, pos);
    log_result("read at the end", gta_file_read(file, text, 4));
    log_result("close", gta_file_close(file));
    log_result("closed again", gta_file_close(file));

    log_result("missing", gta_file_open(GTA_AREA_PKG, "text/missing.txt", 16, GTA_MODE_READ));
    log_result("write", gta_file_open(GTA_AREA_PKG, "text/greeting.txt", 17, GTA_MODE_WRITE));
    log_result("escape", gta_file_open(GTA_AREA_PKG, "../mod.wasm", 11, GTA_MODE_READ));
    return 0;
}
