#include "testmode.h"

#include "../api/game.h"
#include "../backend/backend.h"
#include "hooks.h"
#include "log.h"
#include "toolkit.h"

#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <vector>

namespace gta_toolkit
{
namespace testmode
{

namespace
{

std::string Trim(const std::string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

enum Phase
{
    Off,
    Menu,  // counting title menu frames
    Loading,  // the new game was started, waiting for its first frame
    Playing,  // counting game frames
    Done,
};

Phase g_phase = Off;
int g_menuFrames, g_gameFrames, g_framesSinceStart;
// game frame times after the first kSettleFrames (research R9, FR-031: a mod's network never makes a frame longer)
const int kSettleFrames = 30;
uint32_t g_lastFrameMs, g_longestFrameMs, g_frameMsTotal, g_timedFrames;
// the toolkit's time in the frame being counted, its longest and its total over the timed frames
uint64_t g_frameToolkitNs, g_longestToolkitNs, g_toolkitNsTotal;

// A setting: the environment variable, or the same name in mods/test.cfg (one NAME=value a line), for the game builds
// that have no environment to set, Android's (task T068). Read once, at the toolkit's start.
std::vector<std::pair<std::string, std::string>> g_config;
bool g_configRead;

const char *Setting(const char *name)
{
    const char *value = getenv(name);
    if (value && *value)
        return value;
    if (!g_configRead)
    {
        g_configRead = true;
        std::vector<uint8_t> bytes;
        if (backend::ReadFile((ModsDir() + "/test.cfg").c_str(), bytes, 64 * 1024))
        {
            std::string text(bytes.begin(), bytes.end()), line;
            for (size_t i = 0; i <= text.size(); i++)
                if (i == text.size() || text[i] == '\n')
                {
                    size_t eq = line.find('=');
                    if (eq != std::string::npos && line[0] != '#')
                        g_config.push_back(std::make_pair(Trim(line.substr(0, eq)), Trim(line.substr(eq + 1))));
                    line.clear();
                }
                else
                    line += text[i];
        }
    }
    for (size_t i = 0; i < g_config.size(); i++)
        if (g_config[i].first == name)
            return g_config[i].second.c_str();
    return nullptr;
}

int EnvInt(const char *name, int fallback)
{
    const char *value = Setting(name);
    return value && *value ? atoi(value) : fallback;
}

bool StartsWith(const std::string &s, const std::string &prefix)
{
    return s.compare(0, prefix.size(), prefix) == 0;
}

const Mod *ModByStem(const std::string &stem)
{
    const std::vector<Mod *> &mods = Mods();
    for (size_t i = 0; i < mods.size(); i++)
        if (mods[i]->file.substr(0, mods[i]->file.rfind('.')) == stem)
            return mods[i];
    return nullptr;
}

// "" if the expectation is met, else why not
std::string Check(const std::string &stem, const std::vector<std::string> &lines)
{
    const Mod *mod = ModByStem(stem);
    if (lines.empty())
        return "the expect file is empty";
    if (!mod)
        return "no mod file named " + stem;
    const std::string &want = lines[0];
    std::string state = StateName(mod->state);
    std::string got = state + (mod->reason.empty() ? "" : ": " + mod->reason);
    if (want == "loaded")
    {
        if (!mod->Running())
            return "expected loaded, got " + got;
    }
    else if (StartsWith(want, "refused:") || StartsWith(want, "disabled:"))
    {
        std::string wantState = want.substr(0, want.find(':'));
        if (state != wantState || !StartsWith(mod->reason, Trim(want.substr(want.find(':') + 1))))
            return "expected " + want + ", got " + got;
    }
    else
        return "the first line must be loaded, refused: ... or disabled: ...";
    // "log: TEXT": a line starting "<id>: TEXT" (the mod's own) or "mods: <id>: TEXT" (the toolkit's about it)
    const std::vector<std::string> &logged = RecordedLog();
    for (size_t i = 1; i < lines.size(); i++)
    {
        // "toolkit: TEXT": a line of the toolkit's own starting "mods: TEXT" (a conflict, a notice)
        if (StartsWith(lines[i], "toolkit:"))
        {
            std::string text = "mods: " + Trim(lines[i].substr(8));
            bool found = false;
            for (size_t k = 0; k < logged.size() && !found; k++)
                found = StartsWith(logged[k], text);
            if (!found)
                return "no toolkit line \"" + text + "\"";
            continue;
        }
        if (!StartsWith(lines[i], "log:"))
            return "unknown line: " + lines[i];
        std::string text = Trim(lines[i].substr(4));
        std::string own = mod->Label() + ": " + text, toolkit = "mods: " + own;
        bool found = false;
        for (size_t k = 0; k < logged.size() && !found; k++)
            found = StartsWith(logged[k], own) || StartsWith(logged[k], toolkit);
        if (!found)
            return "no log line \"" + text + "\"";
    }
    return std::string();
}

void Finish(const char *why)
{
    g_phase = Done;
    // the log lines dropped so far, before the checks
    const std::vector<Mod *> &all = Mods();
    for (size_t i = 0; i < all.size(); i++)
        ReportSuppressed(all[i]->Label().c_str(), all[i]->logRate, true);
    int failed = why ? 1 : CheckExpectations(ModsDir());
    if (why)
        Log("test: %s", why);
    // each mod's largest call, for setting the budgets (research R6)
    const std::vector<Mod *> &mods = Mods();
    for (size_t i = 0; i < mods.size(); i++)
        if (mods[i]->maxInstructions)
            Log("test: %s: largest call %d instructions", mods[i]->Label().c_str(), mods[i]->maxInstructions);
    if (g_timedFrames)
        Log("test: frame times: longest %u ms, mean %.1f ms (%u frames)", g_longestFrameMs,
            (double)g_frameMsTotal / g_timedFrames, g_timedFrames);
    if (g_timedFrames)
        Log("test: toolkit time: mean %.1f us a frame (%.2f%% of the mean frame), longest %.1f us",
            g_toolkitNsTotal / 1000.0 / g_timedFrames, 100.0 * g_toolkitNsTotal / 1e6 / g_frameMsTotal,
            g_longestToolkitNs / 1000.0);
    Log("test: %d game frames, %d mod(s), %s", g_gameFrames, (int)Mods().size(), failed ? "FAILED" : "passed");
    game::Exit(failed ? 1 : 0);
}

}  // namespace

bool Active()
{
    const char *mode = Setting("GTASA_MODS_TEST");
    return mode && strcmp(mode, "newgame") == 0;
}

void Started()
{
    if (!Active() || g_phase != Off)
        return;
    RecordLog();
    g_phase = Menu;
}

void Render()
{
    if (g_phase == Off || g_phase == Done)
        return;
    // a game that never gets going: give up rather than hang the run
    if (++g_framesSinceStart > EnvInt("GTASA_MODS_TEST_TIMEOUT", 20000))
    {
        Finish("timed out before the game frames were done");
        return;
    }
    if (g_phase == Menu && game::InTitleMenu() && ++g_menuFrames >= EnvInt("GTASA_MODS_TEST_MENU_FRAMES", 60))
    {
        Log("test: %d title menu frames, starting a new game", g_menuFrames);
        g_phase = Loading;
        game::StartNewGame();
    }
}

void AddToolkitTime(uint64_t ns)
{
    if (g_phase == Playing)
        g_frameToolkitNs += ns;
}

void GameFrame()
{
    if (g_phase == Loading)
        g_phase = Playing;
    if (g_phase != Playing)
        return;
    // the replaceable test hook, through the game's own function: a wanted level, then none again
    if (g_gameFrames == 100)
        game::TestSetWantedLevel(2);
    if (g_gameFrames == 150)
        game::TestSetWantedLevel(0);
    uint32_t now = backend::MonotonicMs();
    if (g_gameFrames > kSettleFrames)
    {
        uint32_t ms = now - g_lastFrameMs;
        g_longestFrameMs = ms > g_longestFrameMs ? ms : g_longestFrameMs;
        g_frameMsTotal += ms;
        g_timedFrames++;
        g_toolkitNsTotal += g_frameToolkitNs;
        g_longestToolkitNs = g_frameToolkitNs > g_longestToolkitNs ? g_frameToolkitNs : g_longestToolkitNs;
    }
    g_lastFrameMs = now;
    g_frameToolkitNs = 0;
    if (++g_gameFrames >= EnvInt("GTASA_MODS_TEST_FRAMES", 900))
        Finish(nullptr);
}

int CheckExpectations(const std::string &dir)
{
    std::vector<std::string> names, stems;
    backend::ListDir(dir.c_str(), names);
    for (size_t i = 0; i < names.size(); i++)
        if (names[i].size() > 7 && names[i].compare(names[i].size() - 7, 7, ".expect") == 0)
            stems.push_back(names[i].substr(0, names[i].size() - 7));
    std::sort(stems.begin(), stems.end());
    int failed = 0;
    for (size_t i = 0; i < stems.size(); i++)
    {
        std::vector<uint8_t> bytes;
        std::vector<std::string> lines;
        // run N of a set run several times (GTASA_MODS_TEST_RUN) checks <name>.expectN when there is one
        std::string path = dir + "/" + stems[i] + ".expect";
        int run = EnvInt("GTASA_MODS_TEST_RUN", 1);
        std::vector<uint8_t> probe;
        if (run > 1 && backend::ReadFile((path + std::to_string(run)).c_str(), probe, 64 * 1024))
            path += std::to_string(run);
        if (backend::ReadFile(path.c_str(), bytes, 64 * 1024))
        {
            std::string text(bytes.begin(), bytes.end()), line;
            for (size_t k = 0; k <= text.size(); k++)
                if (k == text.size() || text[k] == '\n')
                {
                    line = Trim(line);
                    if (!line.empty() && line[0] != '#')
                        lines.push_back(line);
                    line.clear();
                }
                else
                    line += text[k];
        }
        std::string failure = Check(stems[i], lines);
        Log("verdict: %s: %s%s", stems[i].c_str(), failure.empty() ? "ok" : "FAILED: ", failure.c_str());
        failed += !failure.empty();
    }
    return failed;
}

}  // namespace testmode
}  // namespace gta_toolkit
