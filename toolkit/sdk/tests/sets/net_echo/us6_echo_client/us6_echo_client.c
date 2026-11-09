/* The echo client (US6, T074; SC-009): 10,000 numbered records over TCP, each checked as it comes back (none lost,
 * reordered or changed), and 1,000 over UDP with a window and resends (each comes back intact). */
#include "../net_common.h"

#define WINDOW 32
#define RESEND_FRAMES 5

static int32_t tcp = -1, udp = -1, tcp_open, udp_open, frames;
static int32_t sent_bytes, checked_bytes, broken, said_tcp, said_udp;
static uint8_t partial[RECORD];
static int32_t partial_len;
static int32_t udp_next, udp_done, udp_bad;
static uint8_t udp_acked[UDP_MESSAGES];
static int32_t udp_sent_at[UDP_MESSAGES];

int32_t on_init(void)
{
    char host[64];
    int32_t port;
    if (read_address(host, sizeof(host), &port) < 0)
        return 1;
    tcp = gta_net_connect(host, gta_strlen(host), port, GTA_NET_TCP);
    udp = gta_net_connect(host, gta_strlen(host), port, GTA_NET_UDP);
    say("connecting", tcp >= 0 && udp >= 0);
    return 0;
}

void on_net_connected(int32_t c)
{
    if (c == tcp)
        tcp_open = 1;
    if (c == udp)
        udp_open = 1;
}

void on_net_closed(int32_t c, int32_t reason)
{
    if (c == tcp && checked_bytes < TCP_MESSAGES * RECORD)
        say("tcp closed early, reason", reason);
}

static void tcp_frame(void)
{
    uint8_t buf[4096];
    int32_t n, i, total = TCP_MESSAGES * RECORD;

    /* as much of the stream as the socket takes */
    while (sent_bytes < total)
    {
        int32_t chunk = total - sent_bytes < (int32_t)sizeof(buf) ? total - sent_bytes : (int32_t)sizeof(buf);
        for (i = 0; i < chunk; i++)
            buf[i] = record_byte((uint32_t)(sent_bytes + i) / RECORD, (uint32_t)(sent_bytes + i) % RECORD);
        n = gta_net_send(tcp, buf, chunk);
        if (n <= 0)
            break;
        sent_bytes += n;
    }
    /* every byte back, in order */
    while ((n = gta_net_recv(tcp, buf, sizeof(buf))) > 0)
        for (i = 0; i < n; i++)
        {
            partial[partial_len++] = buf[i];
            if (partial_len == RECORD)
            {
                if (check_record(partial) != checked_bytes / RECORD)
                    broken++;
                checked_bytes += RECORD;
                partial_len = 0;
            }
        }
    if (!said_tcp && checked_bytes == total)
    {
        say("tcp messages back in order", broken ? -broken : TCP_MESSAGES);
        said_tcp = 1;
    }
}

static void udp_frame(void)
{
    uint8_t buf[256];
    int32_t n, seq, outstanding = 0;

    for (seq = 0; seq < udp_next; seq++)
        if (!udp_acked[seq])
        {
            outstanding++;
            if (frames - udp_sent_at[seq] >= RESEND_FRAMES)
            {
                put_record(buf, (uint32_t)seq);
                if (gta_net_send(udp, buf, RECORD) == RECORD)
                    udp_sent_at[seq] = frames;
            }
        }
    while (outstanding < WINDOW && udp_next < UDP_MESSAGES)
    {
        put_record(buf, (uint32_t)udp_next);
        if (gta_net_send(udp, buf, RECORD) != RECORD)
            break;
        udp_sent_at[udp_next++] = frames;
        outstanding++;
    }
    while ((n = gta_net_recv(udp, buf, sizeof(buf))) > 0)
    {
        seq = n == RECORD ? check_record(buf) : -1;
        if (seq < 0 || seq >= udp_next)
            udp_bad++;
        else if (!udp_acked[seq])
        {
            udp_acked[seq] = 1;
            udp_done++;
        }
    }
    if (!said_udp && udp_done == UDP_MESSAGES)
    {
        say("udp messages back intact", udp_bad ? -udp_bad : UDP_MESSAGES);
        said_udp = 1;
    }
}

void on_frame(void)
{
    frames++;
    if (tcp_open)
        tcp_frame();
    if (udp_open)
        udp_frame();
}
