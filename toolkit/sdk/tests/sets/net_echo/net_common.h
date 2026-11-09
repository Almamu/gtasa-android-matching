/* Shared by the echo test mods (US6, T074): the records both sides check, and where to connect. */
#include "gta_mod.h"

#define RECORD 16
#define TCP_MESSAGES 10000
#define UDP_MESSAGES 1000

/* the n-th record's bytes: its number, a hash of it, its complement and a fixed word, little-endian */
static uint8_t record_byte(uint32_t n, uint32_t i)
{
    uint32_t words[4] = {n, n * 2654435761u, ~n, 0x47544d44u};
    return (uint8_t)(words[i / 4] >> (8 * (i % 4)));
}

static void put_record(uint8_t *out, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < RECORD; i++)
        out[i] = record_byte(n, i);
}

/* the record's number, or -1 if the bytes aren't a record */
static int32_t check_record(const uint8_t *in)
{
    uint32_t n = in[0] | in[1] << 8 | (uint32_t)in[2] << 16 | (uint32_t)in[3] << 24, i;
    for (i = 0; i < RECORD; i++)
        if (in[i] != record_byte(n, i))
            return -1;
    return (int32_t)n;
}

/* "host port" from data:net.txt (the test runner's, for another machine) or the package's net.txt */
static int32_t read_address(char *host, int32_t cap, int32_t *port)
{
    char text[96];
    int32_t f = gta_file_open(GTA_AREA_DATA, "net.txt", 7, GTA_MODE_READ), n, i = 0, h = 0;
    if (f < 0)
        f = gta_file_open(GTA_AREA_PKG, "net.txt", 7, GTA_MODE_READ);
    if (f < 0)
        return -1;
    n = gta_file_read(f, text, sizeof(text) - 1);
    gta_file_close(f);
    if (n <= 0)
        return -1;
    while (i < n && text[i] != ' ' && h < cap - 1)
        host[h++] = text[i++];
    host[h] = 0;
    *port = 0;
    while (++i < n && text[i] >= '0' && text[i] <= '9')
        *port = *port * 10 + (text[i] - '0');
    return h;
}

static void say(const char *what, int32_t value)
{
    char line[96];
    int32_t pos = 0;
    gta_put_str(line, sizeof(line), &pos, what);
    gta_put_str(line, sizeof(line), &pos, " ");
    gta_put_int(line, sizeof(line), &pos, value);
    gta_log(line, pos);
}
