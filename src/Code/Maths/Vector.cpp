#include "Vector.h"
#include "matrix.h"

CVector CrossProduct(const CVector &v1, const CVector &v2)
{
    CVector r;
    r.x = v1.y * v2.z - v1.z * v2.y;
    r.y = v1.z * v2.x - v1.x * v2.z;
    r.z = v1.x * v2.y - v1.y * v2.x;
    return r;
}

CVector Multiply3x3(const CMatrix &m, const CVector &v)
{
    CVector r;
    r.x = m.xx * v.x + m.xy * v.y + m.xz * v.z;
    r.y = m.yx * v.x + m.yy * v.y + m.yz * v.z;
    r.z = m.zx * v.x + m.zy * v.y + m.zz * v.z;
    return r;
}

CVector Multiply3x3(const CVector &v, const CMatrix &m)
{
    CVector r;
    r.x = m.xx * v.x + m.yx * v.y + m.zx * v.z;
    r.y = m.xy * v.x + m.yy * v.y + m.zy * v.z;
    r.z = m.xz * v.x + m.yz * v.y + m.zz * v.z;
    return r;
}

void CVector::FromMultiply(const CMatrix &m, const CVector &v)
{
    x = m.tx + m.xx * v.x + m.xy * v.y + m.xz * v.z;
    y = m.ty + m.yx * v.x + m.yy * v.y + m.yz * v.z;
    z = m.tz + m.zx * v.x + m.zy * v.y + m.zz * v.z;
}

void CVector::FromMultiply3X3(const CMatrix &m, const CVector &v)
{
    x = m.xx * v.x + m.xy * v.y + m.xz * v.z;
    y = m.yx * v.x + m.yy * v.y + m.yz * v.z;
    z = m.zx * v.x + m.zy * v.y + m.zz * v.z;
}

CVector operator*(const CMatrix &m, const CVector &v)
{
    CVector r;
    r.x = m.xx * v.x + m.xy * v.y + m.xz * v.z + m.tx;
    r.y = m.yx * v.x + m.yy * v.y + m.yz * v.z + m.ty;
    r.z = m.zx * v.x + m.zy * v.y + m.zz * v.z + m.tz;
    return r;
}

void CVector::Normalise()
{
    float sq = MagnitudeSqr();
    if (sq > 0.0f)
    {
        float invsqrt = CMaths::RecipSqrt(sq);
        x *= invsqrt;
        y *= invsqrt;
        z *= invsqrt;
    }
    else
        x = 1.0f;
}

float CVector::NormaliseAndMag()
{
    float sq = MagnitudeSqr();
    if (sq > 0.0f)
    {
        float invsqrt = CMaths::RecipSqrt(sq);
        x *= invsqrt;
        y *= invsqrt;
        z *= invsqrt;
        return 1.0f / invsqrt;
    }
    x = 1.0f;
    return 1.0f;
}
