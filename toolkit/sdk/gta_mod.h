/* The mod side of the game interface, version 1 (specs/001-embedded-mod-toolkit/contracts/mod-abi.md): what a mod
 * imports from the game and what it may export to it.
 *
 * A mod is one WebAssembly module (wasm32), the same file for every game build. Everything crossing the boundary is
 * a fixed-width integer or float; game objects are 32-bit handles (the game's own script references), never host
 * pointers; pointers are offsets into the mod's own memory, which the game checks; strings are (pointer, length)
 * pairs of UTF-8, not NUL-terminated.
 *
 * Build mods with toolkit/sdk/build-mods.sh (clang's wasm32 target, the pinned WebAssembly features, the manifest
 * section). A mod defines the exports it wants, with the signatures declared below; defining one is enough to
 * export it.
 */
#ifndef GTA_MOD_H
#define GTA_MOD_H

#include <stdint.h>

/* the declarations are C's in C++ too (the macros keep the block's braces out of the formatter's way) */
#ifdef __cplusplus
/* clang-format off */
#define GTA_BEGIN_DECLS extern "C" {
#define GTA_END_DECLS }
/* clang-format on */
#else
#define GTA_BEGIN_DECLS
#define GTA_END_DECLS
#endif

GTA_BEGIN_DECLS

/* The interface version this header describes: a mod's manifest asks for at most this one. */
#define GTA_API_VERSION 1

#if defined(__wasm__)
#define GTA_IMPORT(name) __attribute__((import_module("gta"), import_name(#name)))
#define GTA_IMPORT_NAMED(name) __attribute__((import_module("gta"), import_name(name)))
#define GTA_EXPORT(name) __attribute__((export_name(#name), visibility("default")))
#else
/* a native build of the same source (tests, benchmarks): the host provides plain C functions */
#define GTA_IMPORT(name)
#define GTA_IMPORT_NAMED(name)
#define GTA_EXPORT(name)
#endif

/* Hook exports: a hook id's '.' is written '_' (game.process -> hook_game_process_before), mod-abi.md. Use them on a
 * definition: GTA_HOOK_BEFORE(game_process) void before_process(void) { ... } */
#define GTA_HOOK_BEFORE(id) GTA_EXPORT(hook_##id##_before)
#define GTA_HOOK_AFTER(id) GTA_EXPORT(hook_##id##_after)
#define GTA_HOOK_REPLACE(id) GTA_EXPORT(hook_##id)

/* Result codes of the imports that return an i32 status (an f32 result says -1.0 for an invalid handle). */
#define GTA_OK 0
#define GTA_ERR_HANDLE -1 /* invalid or stale handle */
#define GTA_ERR_ARGUMENT -2 /* bad argument, or a pointer outside the mod's memory */
#define GTA_ERR_PERMISSION -3 /* not permitted (here, or for this mod) */
#define GTA_ERR_LIMIT -4 /* a per-mod limit reached */
#define GTA_ERR_WOULD_BLOCK -5 /* not ready: try again next frame */
#define GTA_ERR_NOT_FOUND -6 /* no such file (or thing) */
#define GTA_ERR_NO_SPACE -7 /* the mod's data area is full */

/* A game object's handle: the game's own script pool reference, opaque to mods. -1 means none. */
typedef int32_t gta_handle_t;
#define GTA_NO_HANDLE (-1)

/* ---- Exports: the game calls these, each only if the mod defines it -------------------------------------------- */

/* Once, after the mod is loaded and before the game's first frame; a non-zero result disables the mod. */
GTA_EXPORT(on_init) int32_t on_init(void);
/* Every game frame, after the game's own update (hook game.process). */
GTA_EXPORT(on_frame) void on_frame(void);
/* Every frame at the end of the frame's drawing, wherever the game is (title menu, menus, in a game): the only place
 * gta_draw_text works. */
GTA_EXPORT(on_render) void on_render(void);
/* A new game has started, before its first frame. */
GTA_EXPORT(on_new_game) void on_new_game(void);
/* Network events, delivered once per frame before on_frame, in the order they happened. */
GTA_EXPORT(on_net_resolved) void on_net_resolved(int32_t connection, int32_t result); /* name lookup done */
GTA_EXPORT(on_net_connected) void on_net_connected(int32_t connection); /* ready: TCP open, UDP peer set */
GTA_EXPORT(on_net_incoming) void on_net_incoming(int32_t listener); /* a connection waits for gta_net_accept */
GTA_EXPORT(on_net_closed) void on_net_closed(int32_t connection, int32_t reason); /* 0: by the peer */

/* ---- Imports, version 1 ------------------------------------------------------------------------------------------ */

/* Logging and time */
GTA_IMPORT(log) void gta_log(const char *text, int32_t len); /* one line, attributed to the mod, rate-limited */
GTA_IMPORT(frame_counter) int32_t gta_frame_counter(void); /* the game's frame counter */
GTA_IMPORT(time_ms) int32_t gta_time_ms(void); /* game time in milliseconds */

/* Drawing, from on_render only (-3 elsewhere). x, y and size are fractions of the screen's height, 0,0 top left; x
 * reaches gta_screen_aspect() at the right edge. rgba is 0xRRGGBBAA. At most 64 calls per on_render (-4 past it);
 * bytes outside ASCII are drawn as '?'. */
GTA_IMPORT(draw_text) int32_t gta_draw_text(float x, float y, float size, uint32_t rgba, const char *text, int32_t len);
GTA_IMPORT(screen_aspect) float gta_screen_aspect(void); /* the screen's width over its height */

/* The toolkit's own helpers over the game world (not game functions) */
/* Up to max live peds within radius metres of (x, y, z), the player among them, nearest first (equal distances by
 * handle, so the order is the same everywhere): their handles in out[], and how many there are (at most max), or -2
 * for a bad argument (radius not in (0, 1000], max not in [0, 256], out outside the mod's memory). */
GTA_IMPORT(peds_near) int32_t gta_peds_near(float x, float y, float z, float radius, gta_handle_t *out, int32_t max);

/* Files. area: the mod's package (read only), the game's data (read only) or the mod's own data area. Paths are
 * relative, '/'-separated, ASCII letters, digits and "_-./", at most 128 bytes, compared case-insensitively
 * (contracts/package.md). Results: a file handle (>= 0), a byte count, or an error code. */
#define GTA_AREA_PKG 0
#define GTA_AREA_GAME 1
#define GTA_AREA_DATA 2
#define GTA_MODE_READ 0
#define GTA_MODE_WRITE 1 /* data area only: create or truncate */
#define GTA_MODE_APPEND 2 /* data area only */
GTA_IMPORT(file_open) int32_t gta_file_open(int32_t area, const char *path, int32_t path_len, int32_t mode);
GTA_IMPORT(file_read) int32_t gta_file_read(int32_t file, void *buffer, int32_t len);
GTA_IMPORT(file_write) int32_t gta_file_write(int32_t file, const void *buffer, int32_t len);
GTA_IMPORT(file_size) int32_t gta_file_size(int32_t file);
GTA_IMPORT(file_seek) int32_t gta_file_seek(int32_t file, int32_t position);
GTA_IMPORT(file_close) int32_t gta_file_close(int32_t file);

/* Network: -3 until the player has allowed it for this mod (manifest "permissions = network", and a line "<id> network" in
 * the mods folder's permissions.cfg); never blocks (-5 when not ready); at most 8 connections and listeners (-4). A UDP
 * listener receives from anyone and its sends go to the last sender. */
#define GTA_NET_TCP 0
#define GTA_NET_UDP 1
GTA_IMPORT(net_connect) int32_t gta_net_connect(const char *host, int32_t host_len, int32_t port, int32_t kind);
GTA_IMPORT(net_listen) int32_t gta_net_listen(int32_t port, int32_t kind);
GTA_IMPORT(net_accept) int32_t gta_net_accept(int32_t listener);
GTA_IMPORT(net_send) int32_t gta_net_send(int32_t connection, const void *data, int32_t len);
GTA_IMPORT(net_recv) int32_t gta_net_recv(int32_t connection, void *buffer, int32_t len);
GTA_IMPORT(net_close) int32_t gta_net_close(int32_t connection);

/* The game classes' members, through handles (gta_<Class>_<member>), are generated from toolkit/api/classes.csv
 * into gta_classes.h (toolkit/gen/genclasses.py, task T036), and included here once it exists. */
#if defined(__has_include)
#if __has_include("gta_classes.h")
#include "gta_classes.h"
#endif
#endif

/* ---- Helpers compiled into the mod (not part of the interface): a mod has no libc ------------------------------- */

static inline int32_t gta_strlen(const char *s)
{
    int32_t n = 0;
    while (s[n])
        n++;
    return n;
}

/* Appends s to buf at *pos, writing at most cap bytes in all. */
static inline void gta_put_str(char *buf, int32_t cap, int32_t *pos, const char *s)
{
    while (*s && *pos < cap)
        buf[(*pos)++] = *s++;
}

static inline void gta_put_int(char *buf, int32_t cap, int32_t *pos, int32_t value)
{
    char digits[12];
    int32_t n = 0;
    uint32_t v = value < 0 ? 0u - (uint32_t)value : (uint32_t)value;
    if (value < 0 && *pos < cap)
        buf[(*pos)++] = '-';
    do
    {
        digits[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n && *pos < cap)
        buf[(*pos)++] = digits[--n];
}

/* A float with one decimal. */
static inline void gta_put_float1(char *buf, int32_t cap, int32_t *pos, float value)
{
    int32_t tenths = (int32_t)(value * 10.0f + (value < 0 ? -0.5f : 0.5f));
    if (tenths < 0 && *pos < cap)
    {
        buf[(*pos)++] = '-';
        tenths = -tenths;
    }
    gta_put_int(buf, cap, pos, tenths / 10);
    gta_put_str(buf, cap, pos, ".");
    gta_put_int(buf, cap, pos, tenths % 10);
}

static inline void gta_log_str(const char *s)
{
    gta_log(s, gta_strlen(s));
}

GTA_END_DECLS

#endif
