// Partial: declarations are added as decompiled units need them.
#pragma once

#include <sys/time.h>

// inline: CloudSaves.cpp's copies are at Telemetry.h:12-13 (the body is from them)
inline long long int getUnixTime()
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000;
}
