#include "log.h"

#include "../backend/backend.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

namespace gta_toolkit
{

namespace
{

const uint32_t kMsPerLine = 1000 / kLogPerSecond;
const uint32_t kBucketMs = kLogBurst * kMsPerLine;

void Refill(LogRate &rate, uint32_t now)
{
    if (!rate.started)
    {
        rate.started = true;
        rate.tokensMs = kBucketMs;
        rate.lastMs = rate.lastReportMs = now;
        return;
    }
    uint32_t elapsed = now - rate.lastMs;
    rate.lastMs = now;
    rate.tokensMs = elapsed >= kBucketMs - rate.tokensMs ? kBucketMs : rate.tokensMs + elapsed;
}

bool g_recording;
std::vector<std::string> g_recorded;

void Emit(const char *text, uint32_t len)
{
    if (g_recording)
        g_recorded.push_back(std::string(text, len));
    backend::LogLine(text, len);
}

}  // namespace

void RecordLog()
{
    g_recording = true;
}

const std::vector<std::string> &RecordedLog()
{
    return g_recorded;
}

void Log(const char *format, ...)
{
    char line[1024];
    int prefix = snprintf(line, sizeof(line), "mods: ");
    va_list args;
    va_start(args, format);
    int n = vsnprintf(line + prefix, sizeof(line) - prefix, format, args);
    va_end(args);
    if (n < 0)
        n = 0;
    uint32_t len = (uint32_t)prefix + (uint32_t)n;
    if (len > sizeof(line) - 1)
        len = sizeof(line) - 1;
    Emit(line, len);
}

void ReportSuppressed(const char *id, LogRate &rate, bool now)
{
    uint32_t ms = backend::MonotonicMs();
    if (rate.suppressed && (now || ms - rate.lastReportMs >= 1000))
    {
        Log("%s: log suppressed (%u lines)", id, rate.suppressed);
        rate.suppressed = 0;
        rate.lastReportMs = ms;
    }
}

bool ModLog(const char *id, LogRate &rate, const char *text, uint32_t len)
{
    uint32_t now = backend::MonotonicMs();
    Refill(rate, now);
    ReportSuppressed(id, rate, false);
    if (rate.tokensMs < kMsPerLine)
    {
        if (!rate.suppressed)
            rate.lastReportMs = now;
        rate.suppressed++;
        return false;
    }
    rate.tokensMs -= kMsPerLine;

    char line[64 + kLogMaxLine];
    int prefix = snprintf(line, 64, "%s: ", id);
    if (prefix < 0 || prefix > 63)
        prefix = 63;
    if (len > kLogMaxLine)
        len = kLogMaxLine;
    for (uint32_t i = 0; i < len; i++)
    {
        unsigned char c = (unsigned char)text[i];
        line[prefix + i] = c < 0x20 || c == 0x7f ? ' ' : (char)c;
    }
    Emit(line, (uint32_t)prefix + len);
    return true;
}

}  // namespace gta_toolkit
