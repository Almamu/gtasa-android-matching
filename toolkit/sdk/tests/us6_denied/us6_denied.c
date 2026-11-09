/* Asks for the network without the player's grant (US6, T074): every network call is -3, the mod stays loaded, and
 * the toolkit says it waits for permission. */
#include "gta_mod.h"

int32_t on_init(void)
{
    char line[64];
    int32_t pos = 0, all = 1;
    uint8_t b[4];
    all &= gta_net_connect("127.0.0.1", 9, 47123, GTA_NET_TCP) == GTA_ERR_PERMISSION;
    all &= gta_net_listen(47124, GTA_NET_UDP) == GTA_ERR_PERMISSION;
    all &= gta_net_accept(0) == GTA_ERR_PERMISSION;
    all &= gta_net_send(0, b, 4) == GTA_ERR_PERMISSION;
    all &= gta_net_recv(0, b, 4) == GTA_ERR_PERMISSION;
    all &= gta_net_close(0) == GTA_ERR_PERMISSION;
    gta_put_str(line, sizeof(line), &pos, "every network call refused ");
    gta_put_int(line, sizeof(line), &pos, all);
    gta_log(line, pos);
    return 0;
}
