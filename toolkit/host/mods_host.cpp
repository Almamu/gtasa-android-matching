// The toolkit's host test program: the toolkit with the game stubbed (game_stub.cpp), so the loader, the runtime, the
// hooks and the interface can be tested on any machine, without the game.
//
//   mods_host run DIR [FRAMES]   runs the test mode (toolkit/core/testmode.h) on DIR's mods: the title menu's frames
//                                (render only), a new game, FRAMES game frames (default 900; process, then render),
//                                then every <name>.expect in DIR checked; exits 0 when all are met
//                                (GTASA_MODS_HOST_FPS=30 paces the frames, for runs that talk to another program)
//
// It calls the hooks the way the game's wrappers do, so the mods see the same callbacks in the same order.
#include "../api/game.h"
#include "../core/hooks.h"
#include "../core/toolkit.h"
#include "game_stub.h"

#include <ftw.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <string>

using namespace gta_toolkit;

namespace
{

int RemoveEntry(const char *path, const struct stat *, int, struct FTW *)
{
    return remove(path);
}

int Run(const std::string &dir, const char *frames)
{
    const char *user = getenv("GTASA_MODS_HOST_USER");
    char temp[] = "/tmp/mods_host_XXXXXX";
    bool ownUser = !(user && *user) && mkdtemp(temp);
    host::SetUserDir(user && *user ? user : ownUser ? temp : "/tmp");
    setenv("GTASA_MODS_DIR", dir.c_str(), 1);
    setenv("GTASA_MODS_TEST", "newgame", 1);
    if (frames)
        setenv("GTASA_MODS_TEST_FRAMES", frames, 1);

    uint32_t cells[1] = {};
    hooks::Before(Hook_game_init, cells, 0);
    hooks::After(Hook_game_init, cells, 0);
    int status = 0;
    // GTASA_MODS_HOST_FPS: frames a second, for a run that talks to another program (the network tests); else as fast
    // as it goes
    const char *fps = getenv("GTASA_MODS_HOST_FPS");
    useconds_t frameUs = fps && atoi(fps) > 0 ? (useconds_t)(1000000 / atoi(fps)) : 0;
    while (!host::Exited(&status))
    {
        if (frameUs)
            usleep(frameUs);
        host::AdvanceFrame();
        if (!game::InTitleMenu())
        {
            // Idle: CGame::Process, then the frame's drawing
            hooks::Before(Hook_game_process, cells, 0);
            hooks::After(Hook_game_process, cells, 0);
        }
        // FrontendIdle or Idle's end: DoRWStuffEndOfFrame
        hooks::Event(Hook_event_render, cells, 0);
    }
    // what the last frame drew, for a look at the text the mods' on_render queued
    const std::vector<std::string> &drawn = host::DrawnLastFrame();
    for (size_t i = 0; i < drawn.size() && i < 8; i++)
        printf("host: drawn: %s\n", drawn[i].c_str());
    printf("host: the last frame drew %d line(s)\n", (int)drawn.size());
    Shutdown();
    // the temporary user area this run made (the mods' data areas in it): gone with the run
    if (ownUser)
        nftw(temp, RemoveEntry, 16, FTW_DEPTH | FTW_PHYS);
    return status;
}

}  // namespace

int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "run") == 0)
        return Run(argv[2], argc >= 4 ? argv[3] : nullptr);
    fprintf(stderr, "usage: %s run DIR [FRAMES]\n", argv[0]);
    return 2;
}
