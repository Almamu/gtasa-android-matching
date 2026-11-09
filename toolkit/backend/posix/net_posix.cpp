// backend.h's sockets for the POSIX platforms (Android, Linux, the host test program): BSD sockets, non-blocking.
#include "../backend.h"

#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <stdio.h>

namespace gta_toolkit
{
namespace backend
{

namespace
{

int Socket(int family, int kind)
{
    int sock = socket(family, kind == 0 ? SOCK_STREAM : SOCK_DGRAM, 0);
    if (sock < 0)
        return -1;
    fcntl(sock, F_SETFL, fcntl(sock, F_GETFL, 0) | O_NONBLOCK);
#ifdef SO_NOSIGPIPE
    int one = 1;
    setsockopt(sock, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
#endif
    return sock;
}

int32_t Result(ssize_t n)
{
    if (n >= 0)
        return (int32_t)n;
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS ? -5 : -2;
}

}  // namespace

int32_t NetResolve(const char *host, uint16_t port, int kind, NetAddr *out)
{
    addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = kind == 0 ? SOCK_STREAM : SOCK_DGRAM;
    char service[8];
    snprintf(service, sizeof(service), "%u", port);
    addrinfo *found = nullptr;
    if (getaddrinfo(host, service, &hints, &found) != 0 || !found)
        return -6;
    out->len = (uint32_t)found->ai_addrlen <= sizeof(out->bytes) ? (uint32_t)found->ai_addrlen : 0;
    memcpy(out->bytes, found->ai_addr, out->len);
    freeaddrinfo(found);
    return out->len ? 0 : -2;
}

int NetConnect(const NetAddr &addr, int kind)
{
    const sockaddr *sa = (const sockaddr *)addr.bytes;
    int sock = Socket(sa->sa_family, kind);
    if (sock < 0)
        return -1;
    if (connect(sock, sa, addr.len) != 0 && errno != EINPROGRESS)
    {
        close(sock);
        return -1;
    }
    return sock;
}

int NetConnected(int sock)
{
    sockaddr_storage peer;
    socklen_t len = sizeof(peer);
    if (getpeername(sock, (sockaddr *)&peer, &len) == 0)
        return 1;
    int error = 0;
    socklen_t elen = sizeof(error);
    getsockopt(sock, SOL_SOCKET, SO_ERROR, &error, &elen);
    return error && error != EINPROGRESS && error != EALREADY ? -2 : 0;
}

int NetListen(uint16_t port, int kind)
{
    int sock = Socket(AF_INET, kind);
    if (sock < 0)
        return -1;
    int one = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock, (sockaddr *)&addr, sizeof(addr)) != 0 || (kind == 0 && listen(sock, 8) != 0))
    {
        close(sock);
        return -1;
    }
    return sock;
}

int NetAccept(int listener)
{
    int sock = accept(listener, nullptr, nullptr);
    if (sock < 0)
        return -1;
    fcntl(sock, F_SETFL, fcntl(sock, F_GETFL, 0) | O_NONBLOCK);
    return sock;
}

int32_t NetSend(int sock, const void *data, uint32_t len, const NetAddr *to)
{
#ifdef MSG_NOSIGNAL
    int flags = MSG_NOSIGNAL;
#else
    int flags = 0;
#endif
    ssize_t n =
        to ? sendto(sock, data, len, flags, (const sockaddr *)to->bytes, to->len) : send(sock, data, len, flags);
    return Result(n);
}

int32_t NetRecv(int sock, void *buffer, uint32_t len, NetAddr *from)
{
    ssize_t n;
    if (from)
    {
        socklen_t flen = sizeof(from->bytes);
        n = recvfrom(sock, buffer, len, 0, (sockaddr *)from->bytes, &flen);
        if (n >= 0)
            from->len = flen;
    }
    else
        n = recv(sock, buffer, len, 0);
    return Result(n);
}

bool NetReadable(int sock)
{
    pollfd p = {sock, POLLIN, 0};
    return poll(&p, 1, 0) > 0 && (p.revents & (POLLIN | POLLHUP | POLLERR));
}

void NetClose(int sock)
{
    if (sock >= 0)
        close(sock);
}

}  // namespace backend
}  // namespace gta_toolkit
