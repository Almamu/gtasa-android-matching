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
    RQMatrix(float m11, float m21, float m31, float m41, float m12, float m22, float m32, float m42, float m13,
             float m23, float m33, float m43, float m14, float m24, float m34, float m44)
    {
        f11 = m11;
        f21 = m21;
        f31 = m31;
        f41 = m41;
        f12 = m12;
        f22 = m22;
        f32 = m32;
        f42 = m42;
        f13 = m13;
        f23 = m23;
        f33 = m33;
        f43 = m43;
        f14 = m14;
        f24 = m24;
        f34 = m34;
        f44 = m44;
        dirty = true;
    }
    RQMatrix &operator=(const RQMatrix &other)
    {
        memcpy(arr, other.arr, sizeof(arr));
        dirty = true;
        return *this;
    }
};

// defined in RQMath.cpp
bool operator!=(const RQMatrix &a, const RQMatrix &b);
