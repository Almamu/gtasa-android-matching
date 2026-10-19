// Partial: declarations are added as decompiled units need them.
#pragma once

#include <string.h>

class RQMatrix
{
public:
    union
    {
        float arr[16];
        struct
        {
            float f11;
            float f21;
            float f31;
            float f41;
            float f12;
            float f22;
            float f32;
            float f42;
            float f13;
            float f23;
            float f33;
            float f43;
            float f14;
            float f24;
            float f34;
            float f44;
        };
    };
    bool dirty;
    static RQMatrix Identity;
    RQMatrix &operator=(const RQMatrix &other)
    {
        memcpy(arr, other.arr, sizeof(arr));
        dirty = true;
        return *this;
    }
};
