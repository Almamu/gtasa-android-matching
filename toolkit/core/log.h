// The toolkit's log: its own lines ("mods: ...") and the mods' (each prefixed with the mod's id, rate-limited, FR-010).
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace gta_toolkit
{

// A mod's log budget: a bucket of kLogBurst lines refilled at kLogPerSecond. Over it, lines are dropped and counted,
// and one "<id>: log suppressed (N lines)" line a second says how many.
const uint32_t kLogPerSecond = 20;
const uint32_t kLogBurst = 100;
// a mod's line is cut at this many bytes
const uint32_t kLogMaxLine = 1024;

struct LogRate
{
    bool started = false;
    uint32_t tokensMs = 0;  // the bucket, in milliseconds of refill (1000 / kLogPerSecond per line)
    uint32_t lastMs = 0;
    uint32_t suppressed = 0;
    uint32_t lastReportMs = 0;
};

// Keeps every line from now on, for the test mode's expectation checks (toolkit/core/testmode.h).
void RecordLog();
const std::vector<std::string> &RecordedLog();

// One of the toolkit's own lines, printf-style, prefixed "mods: ".
void Log(const char *format, ...) __attribute__((format(printf, 1, 2)));

// The "<id>: log suppressed (N lines)" line for the lines dropped since the last one: when a second has passed, or
// at once (now). The frame loop calls it, so a mod that floods and then stops still gets its line.
void ReportSuppressed(const char *id, LogRate &rate, bool now);

// One of a mod's lines: prefixed "<id>: ", control characters shown as spaces, cut at kLogMaxLine, rate-limited.
// Returns false if it was suppressed.
bool ModLog(const char *id, LogRate &rate, const char *text, uint32_t len);

}  // namespace gta_toolkit
