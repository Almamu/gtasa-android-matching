/* The echo server (US6, T074): listens on TCP and UDP, sends back everything it gets, and says when it has echoed
 * every message the client sends. */
#include "../net_common.h"

static int32_t tcp_listener = -1, udp = -1, conn = -1;
static uint8_t pending[65536];
static int32_t pending_len, echoed_bytes, said_tcp, said_udp, udp_count;
static uint8_t udp_seen[UDP_MESSAGES];

int32_t on_init(void)
{
    char host[64];
    int32_t port;
    if (read_address(host, sizeof(host), &port) < 0)
        return 1;
    tcp_listener = gta_net_listen(port, GTA_NET_TCP);
    udp = gta_net_listen(port, GTA_NET_UDP);
    say("listening", tcp_listener >= 0 && udp >= 0);
    return 0;
}

void on_net_incoming(int32_t listener)
{
    if (conn < 0)
        conn = gta_net_accept(listener);
}

void on_frame(void)
{
    uint8_t buf[2048];
    int32_t n, k;

    if (conn >= 0)
    {
        /* echo all that came in, keeping what the socket won't take yet */
        for (;;)
        {
            n = pending_len < (int32_t)sizeof(pending)
                    ? gta_net_recv(conn, pending + pending_len, (int32_t)sizeof(pending) - pending_len)
                    : 0;
            if (n > 0)
                pending_len += n;
            k = pending_len > 0 ? gta_net_send(conn, pending, pending_len) : 0;
            if (k > 0)
            {
                int32_t j;
                for (j = k; j < pending_len; j++)
                    pending[j - k] = pending[j];
                pending_len -= k;
                echoed_bytes += k;
            }
            if (n <= 0 && k <= 0)
                break;
        }
        if (!said_tcp && echoed_bytes == TCP_MESSAGES * RECORD)
        {
            say("tcp messages echoed", TCP_MESSAGES);
            said_tcp = 1;
        }
    }
    while (udp >= 0 && (n = gta_net_recv(udp, buf, sizeof(buf))) > 0)
    {
        int32_t seq = n == RECORD ? check_record(buf) : -1;
        gta_net_send(udp, buf, n);
        if (seq >= 0 && seq < UDP_MESSAGES && !udp_seen[seq])
        {
            udp_seen[seq] = 1;
            udp_count++;
        }
    }
    if (!said_udp && udp_count == UDP_MESSAGES)
    {
        say("udp messages echoed", UDP_MESSAGES);
        said_udp = 1;
    }
}
