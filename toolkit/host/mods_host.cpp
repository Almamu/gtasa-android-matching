// The toolkit's host test program: the toolkit with the game stubbed (game_stub.cpp), so the loader, the runtime and
// the interface can be tested on any machine, without the game.
//
//   mods_host run DIR [FRAMES]   load DIR's mods as the game does, run FRAMES frames (default 900), then check every
//                                <name>.expect file in DIR (toolkit/sdk/tests/README.md) against what happened;
//                                prints one verdict line per expectation, exits 0 when all are met
#include "../core/toolkit.h"
#include "game_stub.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <algorithm>
#include <string>
#include <vector>

using namespace gta_toolkit;

namespace
{

std::string Trim(const std::string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

bool StartsWith(const std::string &s, const std::string &prefix)
{
    return s.compare(0, prefix.size(), prefix) == 0;
}

// The mod whose file is <stem>.wasm (or another extension), or nullptr.
const Mod *ModByStem(const std::string &stem)
{
    for (const Mod *mod : Mods())
    {
        std::string file = mod->file;
        size_t dot = file.rfind('.');
        if (file.substr(0, dot) == stem)
            return mod;
    }
    return nullptr;
}

// Checks one expectation file; prints its verdict.
bool Check(const std::string &dir, const std::string &stem)
{
    FILE *file = fopen((dir + "/" + stem + ".expect").c_str(), "r");
    if (!file)
        return false;
    std::vector<std::string> lines;
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), file))
    {
        std::string line = Trim(buffer);
        if (!line.empty() && line[0] != '#')
            lines.push_back(line);
    }
    fclose(file);

    const Mod *mod = ModByStem(stem);
    std::string failure;
    if (lines.empty())
        failure = "the expect file is empty";
    else if (!mod)
        failure = "no mod file named " + stem;
    else
    {
        const std::string &want = lines[0];
        std::string state = StateName(mod->state);
        if (want == "loaded")
        {
            if (!mod->Running())
                failure = "expected loaded, got " + state + (mod->reason.empty() ? "" : ": " + mod->reason);
        }
        else if (StartsWith(want, "refused:") || StartsWith(want, "disabled:"))
        {
            std::string wantState = want.substr(0, want.find(':'));
            std::string prefix = Trim(want.substr(want.find(':') + 1));
            if (state != wantState || !StartsWith(mod->reason, prefix))
                failure = "expected " + want + ", got " + state + (mod->reason.empty() ? "" : ": " + mod->reason);
        }
        else
            failure = "first line must be loaded, refused: ... or disabled: ...";
        // "log: TEXT": a line "<id>: TEXT" (or "mods: <id>: TEXT", the toolkit's about the mod) was logged
        for (size_t i = 1; i < lines.size() && failure.empty(); i++)
        {
            if (!StartsWith(lines[i], "log:"))
            {
                failure = "unknown line: " + lines[i];
                break;
            }
            std::string text = Trim(lines[i].substr(4));
            std::string own = mod->Label() + ": " + text, toolkit = "mods: " + own;
            const std::vector<std::string> &logged = host::LoggedLines();
            if (std::find(logged.begin(), logged.end(), own) == logged.end() &&
                std::find(logged.begin(), logged.end(), toolkit) == logged.end())
                failure = "no log line \"" + text + "\"";
        }
    }
    printf("verdict: %s: %s%s\n", stem.c_str(), failure.empty() ? "ok" : "FAILED: ", failure.c_str());
    return failure.empty();
}

int Run(const std::string &dir, int frames)
{
    const char *user = getenv("GTASA_MODS_HOST_USER");
    if (user && *user)
        host::SetUserDir(user);
    else
    {
        char temp[] = "/tmp/mods_host_XXXXXX";
        host::SetUserDir(mkdtemp(temp) ? temp : "/tmp");
    }

    Start(dir.c_str());
    for (int i = 0; i < frames; i++)
    {
        host::AdvanceFrame();
        Frame();
    }

    std::vector<std::string> stems;
    if (DIR *folder = opendir(dir.c_str()))
    {
        while (struct dirent *entry = readdir(folder))
        {
            std::string name = entry->d_name;
            if (name.size() > 7 && name.compare(name.size() - 7, 7, ".expect") == 0)
                stems.push_back(name.substr(0, name.size() - 7));
        }
        closedir(folder);
    }
    std::sort(stems.begin(), stems.end());
    int failed = 0;
    for (const std::string &stem : stems)
        failed += !Check(dir, stem);
    printf("ran %d frames: %d mod(s) found, %d expectation(s), %d failed\n", frames, (int)Mods().size(),
           (int)stems.size(), failed);
    Shutdown();
    return failed ? 1 : 0;
}

}  // namespace

int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "run") == 0)
        return Run(argv[2], argc >= 4 ? atoi(argv[3]) : 900);
    fprintf(stderr, "usage: %s run DIR [FRAMES]\n", argv[0]);
    return 2;
}
