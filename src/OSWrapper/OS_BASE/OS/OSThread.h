#pragma once

typedef void *OSThreadHandle;

enum OSThreadPriority
{
    OSTP_LOW,
    OSTP_NORMAL,
    OSTP_HIGH,
    OSTP_MAX,
};

typedef unsigned int (*OSThreadFunction)(void *);
