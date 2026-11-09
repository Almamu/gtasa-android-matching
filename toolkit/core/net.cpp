#include "net.h"

#include "../backend/backend.h"
#include "budget.h"
#include "mod.h"
#include "toolkit.h"

#include <string.h>

#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

namespace gta_toolkit
{
namespace net
{

namespace
{

enum State
{
    Unused,
    Resolving,  // the name lookup is on the worker thread
    Connecting,  // TCP: the connection is being made
    Open,
    Listening,
    Closed,  // the peer closed it, or it failed: only net_close is left
};

enum EventKind
{
    Ev_resolved,
    Ev_connected,
    Ev_incoming,
    Ev_closed,
};

struct Connection
{
    State state = Unused;
    int kind = 0;
    int sock = -1;
    uint16_t port = 0;
    uint32_t lookup = 0;  // the lookup this connection waits for
    backend::NetAddr peer;  // a UDP listener's last sender (its replies go there)
    bool hasPeer = false;
    bool incomingSignalled = false;  // on_net_incoming sent for the waiting connection
};

struct Event
{
    EventKind kind;
    int32_t a, b;
};

struct ModNet
{
    Connection connections[kMaxConnections];
    std::vector<Event> events;
    wasm_function_inst_t exports[4] = {};
};

std::map<Mod *, ModNet> g_mods;

// the lookup worker: requests in, results out
struct Lookup
{
    uint32_t id;
    std::string host;
    uint16_t port;
    int kind;
    int32_t result;
    backend::NetAddr addr;
};
std::mutex g_lock;
std::condition_variable g_wake;
std::deque<Lookup> g_requests, g_results;
std::thread g_worker;
bool g_stop;
uint32_t g_nextLookup = 1;

void Worker()
{
    std::unique_lock<std::mutex> lock(g_lock);
    while (!g_stop)
    {
        if (g_requests.empty())
        {
            g_wake.wait(lock);
            continue;
        }
        Lookup job = g_requests.front();
        g_requests.pop_front();
        lock.unlock();
        memset(&job.addr, 0, sizeof(job.addr));
        job.result = backend::NetResolve(job.host.c_str(), job.port, job.kind, &job.addr);
        lock.lock();
        g_results.push_back(job);
    }
}

void Queue(ModNet &net, EventKind kind, int32_t a, int32_t b)
{
    Event e = {kind, a, b};
    net.events.push_back(e);
}

Connection *Get(Mod &mod, int32_t handle)
{
    if (handle < 0 || handle >= (int32_t)kMaxConnections)
        return nullptr;
    Connection &c = g_mods[&mod].connections[handle];
    return c.state == Unused ? nullptr : &c;
}

int32_t Allocate(ModNet &net)
{
    for (uint32_t i = 0; i < kMaxConnections; i++)
        if (net.connections[i].state == Unused)
            return (int32_t)i;
    return -1;
}

void Fail(ModNet &net, Connection &c, int32_t handle, int32_t reason)
{
    backend::NetClose(c.sock);
    c.sock = -1;
    c.state = Closed;
    Queue(net, Ev_closed, handle, reason);
}

}  // namespace

bool BindExports(Mod &mod, std::string &error)
{
    // the event exports and their parameters (contracts/mod-abi.md "Exports")
    static const char *const kNames[4] = {"on_net_resolved", "on_net_connected", "on_net_incoming", "on_net_closed"};
    static const uint32_t kParams[4] = {2, 1, 1, 2};
    ModNet &net = g_mods[&mod];
    for (int i = 0; i < 4; i++)
    {
        wasm_function_inst_t function = ModuleLookup(mod.module, kNames[i]);
        if (!function)
            continue;
        wasm_module_inst_t instance = mod.module.instance;
        bool ok = wasm_func_get_param_count(function, instance) == kParams[i] &&
                  wasm_func_get_result_count(function, instance) == 0;
        wasm_valkind_t kinds[2];
        if (ok)
        {
            wasm_func_get_param_types(function, instance, kinds);
            for (uint32_t k = 0; k < kParams[i]; k++)
                ok = ok && kinds[k] == WASM_I32;
        }
        if (!ok)
        {
            error = std::string("exports ") + kNames[i] + " with the wrong signature (contracts/mod-abi.md)";
            return false;
        }
        net.exports[i] = function;
    }
    return true;
}

int32_t Connect(Mod &mod, const std::string &host, uint16_t port, int kind)
{
    ModNet &net = g_mods[&mod];
    int32_t handle = Allocate(net);
    if (handle < 0)
        return -4;
    Connection &c = net.connections[handle];
    c = Connection();
    c.state = Resolving;
    c.kind = kind;
    c.port = port;
    std::lock_guard<std::mutex> lock(g_lock);
    if (!g_worker.joinable())
    {
        g_stop = false;
        g_worker = std::thread(Worker);
    }
    c.lookup = g_nextLookup++;
    Lookup job = {c.lookup, host, port, kind, 0, backend::NetAddr()};
    g_requests.push_back(job);
    g_wake.notify_one();
    return handle;
}

int32_t Listen(Mod &mod, uint16_t port, int kind)
{
    ModNet &net = g_mods[&mod];
    int32_t handle = Allocate(net);
    if (handle < 0)
        return -4;
    int sock = backend::NetListen(port, kind);
    if (sock < 0)
        return -2;  // the port is taken, or not allowed
    Connection &c = net.connections[handle];
    c = Connection();
    c.state = Listening;
    c.kind = kind;
    c.sock = sock;
    c.port = port;
    return handle;
}

int32_t Accept(Mod &mod, int32_t listener)
{
    Connection *l = Get(mod, listener);
    if (!l || l->state != Listening || l->kind != 0)
        return -1;
    ModNet &net = g_mods[&mod];
    int32_t handle = Allocate(net);
    if (handle < 0)
        return -4;
    int sock = backend::NetAccept(l->sock);
    if (sock < 0)
        return -5;
    l->incomingSignalled = false;
    Connection &c = net.connections[handle];
    c = Connection();
    c.state = Open;
    c.kind = 0;
    c.sock = sock;
    return handle;
}

int32_t Send(Mod &mod, int32_t handle, const void *data, uint32_t len)
{
    Connection *c = Get(mod, handle);
    if (!c)
        return -1;
    if (c->state == Resolving || c->state == Connecting)
        return -5;
    if (c->state == Listening && c->kind == 1)
        return c->hasPeer ? backend::NetSend(c->sock, data, len, &c->peer) : -5;
    if (c->state != Open)
        return -1;
    int32_t n = backend::NetSend(c->sock, data, len, nullptr);
    if (n < 0 && n != -5)
        Fail(g_mods[&mod], *c, handle, n);
    return n;
}

int32_t Recv(Mod &mod, int32_t handle, void *buffer, uint32_t len)
{
    Connection *c = Get(mod, handle);
    if (!c)
        return -1;
    if (c->state == Resolving || c->state == Connecting)
        return -5;
    if (c->state == Listening && c->kind == 1)
    {
        backend::NetAddr from;
        int32_t n = backend::NetRecv(c->sock, buffer, len, &from);
        if (n >= 0)
        {
            c->peer = from;
            c->hasPeer = true;
        }
        return n;
    }
    if (c->state != Open)
        return c->state == Closed ? 0 : -1;
    int32_t n = backend::NetRecv(c->sock, buffer, len, nullptr);
    if (n == 0 && c->kind == 0)
        Fail(g_mods[&mod], *c, handle, 0);  // the peer closed it
    else if (n < 0 && n != -5)
        Fail(g_mods[&mod], *c, handle, n);
    return n;
}

int32_t Close(Mod &mod, int32_t handle)
{
    Connection *c = Get(mod, handle);
    if (!c)
        return -1;
    backend::NetClose(c->sock);
    *c = Connection();
    return 0;
}

void CloseAll(Mod &mod)
{
    std::map<Mod *, ModNet>::iterator it = g_mods.find(&mod);
    if (it == g_mods.end())
        return;
    for (uint32_t i = 0; i < kMaxConnections; i++)
    {
        backend::NetClose(it->second.connections[i].sock);
        it->second.connections[i] = Connection();
    }
    it->second.events.clear();
}

void Frame()
{
    if (g_mods.empty())
        return;
    std::deque<Lookup> results;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        results.swap(g_results);
    }
    for (std::map<Mod *, ModNet>::iterator it = g_mods.begin(); it != g_mods.end(); ++it)
    {
        ModNet &net = it->second;
        for (uint32_t i = 0; i < kMaxConnections; i++)
        {
            Connection &c = net.connections[i];
            if (c.state == Resolving)
                for (size_t r = 0; r < results.size(); r++)
                    if (results[r].id == c.lookup)
                    {
                        Queue(net, Ev_resolved, (int32_t)i, results[r].result);
                        if (results[r].result < 0)
                        {
                            c.state = Closed;
                            Queue(net, Ev_closed, (int32_t)i, results[r].result);
                            break;
                        }
                        c.sock = backend::NetConnect(results[r].addr, c.kind);
                        if (c.sock < 0)
                            Fail(net, c, (int32_t)i, -2);
                        else if (c.kind == 1)
                        {
                            c.state = Open;
                            Queue(net, Ev_connected, (int32_t)i, 0);
                        }
                        else
                            c.state = Connecting;
                        break;
                    }
            if (c.state == Connecting)
            {
                int opened = backend::NetConnected(c.sock);
                if (opened > 0)
                {
                    c.state = Open;
                    Queue(net, Ev_connected, (int32_t)i, 0);
                }
                else if (opened < 0)
                    Fail(net, c, (int32_t)i, opened);
            }
            if (c.state == Listening && c.kind == 0 && !c.incomingSignalled && backend::NetReadable(c.sock))
            {
                c.incomingSignalled = true;
                Queue(net, Ev_incoming, (int32_t)i, 0);
            }
        }
    }
    // the events, in the order they happened, to the mods still running
    for (std::map<Mod *, ModNet>::iterator it = g_mods.begin(); it != g_mods.end(); ++it)
    {
        Mod &mod = *it->first;
        std::vector<Event> events;
        events.swap(it->second.events);
        for (size_t e = 0; e < events.size() && mod.Running(); e++)
        {
            wasm_function_inst_t function = it->second.exports[events[e].kind];
            if (!function)
                continue;
            uint32_t argv[2] = {(uint32_t)events[e].a, (uint32_t)events[e].b};
            static const char *const kNames[4] = {"on_net_resolved", "on_net_connected", "on_net_incoming",
                                                  "on_net_closed"};
            CallMod(mod, function, events[e].kind == Ev_connected || events[e].kind == Ev_incoming ? 1 : 2, argv,
                    kNames[events[e].kind]);
        }
    }
}

void Shutdown()
{
    for (std::map<Mod *, ModNet>::iterator it = g_mods.begin(); it != g_mods.end(); ++it)
        CloseAll(*it->first);
    g_mods.clear();
    {
        std::lock_guard<std::mutex> lock(g_lock);
        g_stop = true;
        g_requests.clear();
        g_results.clear();
    }
    g_wake.notify_all();
    if (g_worker.joinable())
        g_worker.join();
}

}  // namespace net
}  // namespace gta_toolkit
