#pragma once

#include "../../RWMBR/SDK/include/mbr/rtquat.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"
#include "../../RWMBR/SDK/src/plcore/batypes.h"
#include "Maths.h"

typedef struct
{
    float v[4];
} QuaternionData;

class CQuaternion
{
public:
    float x;
    float y;
    float z;
    float w;

    CQuaternion() {}
    CQuaternion(const RtQuat &);
    CQuaternion(const RwMatrix &);
    CQuaternion(float, float, float);
    CQuaternion(float ax, float ay, float az, float aw) { Set(ax, ay, az, aw); }
    explicit CQuaternion(const RwV3d &);
    CQuaternion(const CQuaternion &);
    CQuaternion(const QuaternionData &q) { Set(q.v[0], q.v[1], q.v[2], q.v[3]); }
    ~CQuaternion() {}

    void Set(const RwMatrix &mat);
    void Set(float ax, float ay, float az);
    void Set(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
    void Set(const RwV3d &);
    void Set(RwV3d *pVec, float fRotation);
    void Get(RwMatrix *pmat) const;
    void Get(float *pax, float *pay, float *paz) const;
    void Get(RwV3d *) const;
    void Get(RwV3d *pVec, float *fRotation) const;

    float GetLengthSquared() { return x * x + y * y + z * z + w * w; }
    void Invert()
    {
        x = -x;
        y = -y;
        z = -z;
    }
    void Add(const CQuaternion &, const CQuaternion &);
    void Subtract(const CQuaternion &, const CQuaternion &);
    void Multiply(const CQuaternion &quat1, const CQuaternion &quat2);
    void Normalise()
    {
        float sq = GetLengthSquared();
        if (sq == 0.0f)
            w = 1.0f;
        else
            Scale(CMaths::RecipSqrt(sq));
    }
    void Scale(float f)
    {
        x *= f;
        y *= f;
        z *= f;
        w *= f;
    }
    void Copy(const CQuaternion &quat)
    {
        x = quat.x;
        y = quat.y;
        z = quat.z;
        w = quat.w;
    }
    void Slerp(const CQuaternion &quatStart, const CQuaternion &quatEnd, float fInterpValue);
    void Slerp(const CQuaternion &quatStart, const CQuaternion &quatEnd, float fTheta, float fOOSinTheta,
               float fInterpValue);

    CQuaternion &operator=(const CQuaternion &q)
    {
        x = q.x;
        y = q.y;
        z = q.z;
        w = q.w;
        return *this;
    }
    CQuaternion &operator+=(const CQuaternion &q)
    {
        x += q.x;
        y += q.y;
        z += q.z;
        w += q.w;
        return *this;
    }
    CQuaternion &operator-=(const CQuaternion &q)
    {
        x -= q.x;
        y -= q.y;
        z -= q.z;
        w -= q.w;
        return *this;
    }
    CQuaternion &operator*=(const float);
    CQuaternion &operator/=(const float);
};

inline float DotProduct(const CQuaternion &quat1, const CQuaternion &quat2)
{
    return quat1.x * quat2.x + quat1.y * quat2.y + quat1.z * quat2.z + quat1.w * quat2.w;
}

inline void InitSlerp(const CQuaternion &quatStart, const CQuaternion &quatEnd, float *pTheta, float *pOOSinTheta)
{
    *pTheta = CMaths::ACos(CMaths::Min(DotProduct(quatStart, quatEnd), 1.0f));
    *pOOSinTheta = *pTheta != 0.0f ? 1.0f / CMaths::Sin(*pTheta) : 0.0f;
}
