#pragma once

#include <math.h>

class RQVector;

class RQVector
{
public:
    union
    {
        float arr[4];
        struct
        {
            float x;
            float y;
            float z;
            float w;
        };
        struct
        {
            float r;
            float g;
            float b;
            float a;
        };
    };
    // FAKEMATCH (#643): the original's TimeCycle.cpp inlines an RQVector() (line 29) that stores (0, 0, 0, 1), while
    // EmuRenderTarget.cpp's contrastAdd stays uninitialised in .bss, which an initialising constructor would turn into
    // .data. How the original gave the units different constructors is unconfirmed; a unit that needs the storing one
    // defines RQVECTOR_DEFAULT_IDENTITY before its includes (TimeCycle.cpp).
#ifdef RQVECTOR_DEFAULT_IDENTITY
    RQVector()
    {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 1.0f;
    }
#else
    RQVector() {}
#endif
    RQVector(float X, float Y, float Z, float W)
    {
        x = X;
        y = Y;
        z = Z;
        w = W;
    }
    RQVector operator*(float value) { return RQVector(x * value, y * value, z * value, w * value); }
    bool operator==(const RQVector &) const;
    bool operator!=(const RQVector &other) const
    {
        return x != other.x || y != other.y || z != other.z || w != other.w;
    }
    void normalizeXYZ()
    {
        float inv = 1.0f / sqrtf(x * x + y * y + z * z);
        x *= inv;
        y *= inv;
        z *= inv;
    }
    // returns whether anything changed; written with != and ||, emu_glLightfv only matches that way (the == form
    // changes its branch probabilities, so one compare gets if-converted)
    bool Set(float p0, float p1, float p2, float p3)
    {
        if (x != p0 || y != p1 || z != p2 || w != p3)
        {
            x = p0;
            y = p1;
            z = p2;
            w = p3;
            return true;
        }
        return false;
    }
    RQVector &operator*=(float scalar)
    {
        x *= scalar;
        y *= scalar;
        z *= scalar;
        w *= scalar;
        return *this;
    }
    RQVector &operator*=(const RQVector &);
};

inline RQVector operator+(const RQVector &a, const RQVector &b)
{
    return RQVector(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}
