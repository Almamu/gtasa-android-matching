#include "Quaternion.h"

void CQuaternion::Set(const RwMatrix &mat)
{
    float s;
    float trace = mat.right.x + mat.up.y + mat.at.z;
    if (trace >= 0.0f)
    {
        s = CMaths::Sqrt(trace + 1.0f);
        w = s * 0.5f;
        s = 0.5f / s;
        x = s * (mat.up.z - mat.at.y);
        y = s * (mat.at.x - mat.right.z);
        z = s * (mat.right.y - mat.up.x);
    }
    else if ((trace = mat.right.x - mat.up.y - mat.at.z) >= 0.0f)
    {
        s = CMaths::Sqrt(trace + 1.0f);
        x = s * 0.5f;
        s = 0.5f / s;
        y = s * (mat.up.x + mat.right.y);
        z = s * (mat.at.x + mat.right.z);
        w = s * (mat.up.z - mat.at.y);
    }
    else if ((trace = mat.up.y - mat.right.x - mat.at.z) >= 0.0f)
    {
        s = CMaths::Sqrt(trace + 1.0f);
        y = s * 0.5f;
        s = 0.5f / s;
        w = s * (mat.at.x - mat.right.z);
        x = s * (mat.up.x - mat.right.y);
        z = s * (mat.at.y + mat.up.z);
    }
    else
    {
        s = CMaths::Sqrt(-mat.right.x - mat.up.y + mat.at.z + 1.0f);
        z = s * 0.5f;
        s = 0.5f / s;
        w = s * (mat.right.y - mat.up.x);
        x = s * (mat.at.x + mat.right.z);
        y = s * (mat.at.y + mat.up.z);
    }
}

void CQuaternion::Set(float ax, float ay, float az)
{
    // FAKEMATCH: statement order found with tools/permuter.py (w first, crsp late); likely Shoemake's Eul_ToQuat shape
    float cr = CMaths::Cos(ax * 0.5f);
    float cp = CMaths::Cos(ay * 0.5f);
    float cy = CMaths::Cos(az * 0.5f);
    float sr = CMaths::Sin(ax * 0.5f);
    float sp = CMaths::Sin(ay * 0.5f);
    float sy = CMaths::Sin(az * 0.5f);
    float srsp = sr * sp;
    float crcp = cr * cp;
    float cpsr = cp * sr;
    w = cy * crcp + sy * srsp;
    x = crcp * sy - cy * srsp;
    float crsp = cr * sp;
    y = cy * cpsr + sy * crsp;
    z = cy * crsp - cpsr * sy;
}

void CQuaternion::Set(RwV3d *pVec, float fRotation)
{
    float halfAngle = fRotation * 0.5f;
    float s = CMaths::Sin(halfAngle);
    x = s * pVec->x;
    y = s * pVec->y;
    float c = CMaths::Cos(halfAngle);
    z = s * pVec->z;
    w = c;
}

void CQuaternion::Get(RwMatrix *pmat) const
{
    float x2 = x + x, y2 = y + y, z2 = z + z;
    float xx = x * x2, xy = x * y2, xz = x * z2;
    float yy = y * y2, yz = y * z2, zz = z * z2;
    float wx = w * x2, wy = w * y2, wz = w * z2;
    pmat->right.x = 1.0f - (yy + zz);
    pmat->up.x = xy - wz;
    pmat->at.x = xz + wy;
    pmat->right.y = xy + wz;
    pmat->up.y = 1.0f - (xx + zz);
    pmat->at.y = yz - wx;
    pmat->right.z = xz - wy;
    pmat->up.z = yz + wx;
    pmat->at.z = 1.0f - (xx + yy);
}

void CQuaternion::Get(float *pax, float *pay, float *paz) const
{
    RwMatrix mat;
    Get(&mat);

    float az = CMaths::ATan2(mat.right.y, mat.up.y);
    if (az < 0.0f)
        az += TWOPI;
    float s = CMaths::Sin(az);
    float c = CMaths::Cos(az);
    *paz = az;

    float ax = CMaths::ATan2(-mat.at.y, mat.right.y * s + mat.up.y * c);
    if (ax < 0.0f)
        ax += TWOPI;
    *pax = ax;

    float ay = CMaths::ATan2(-(mat.right.z * c - mat.up.z * s), mat.right.x * c - mat.up.x * s);
    if (ay < 0.0f)
        ay += TWOPI;
    *pay = ay;
}

void CQuaternion::Get(RwV3d *pVec, float *fRotation) const
{
    *fRotation = CMaths::ACos(w * 2.0f);
    float invs = 1.0f / CMaths::Sin(*fRotation);
    pVec->x = x * invs;
    pVec->y = y * invs;
    pVec->z = z * invs;
}

void CQuaternion::Multiply(const CQuaternion &quat1, const CQuaternion &quat2)
{
    x = quat1.y * quat2.z - quat2.y * quat1.z;
    y = quat1.z * quat2.x - quat2.z * quat1.x;
    z = quat1.x * quat2.y - quat2.x * quat1.y;
    x += quat1.x * quat2.w + quat2.x * quat1.w;
    y += quat1.y * quat2.w + quat2.y * quat1.w;
    z += quat1.z * quat2.w + quat2.z * quat1.w;
    w = quat1.w * quat2.w - (quat1.x * quat2.x + quat1.y * quat2.y + quat1.z * quat2.z);
}

void CQuaternion::Slerp(const CQuaternion &quatStart, const CQuaternion &quatEnd, float fTheta, float fOOSinTheta,
                        float fInterpValue)
{
    if (fTheta == 0.0f)
        Copy(quatEnd);
    else
    {
        float fStartWeight, fEndWeight;
        if (fTheta > PI / 2.0f)
        {
            fTheta = PI - fTheta;
            fStartWeight = CMaths::Sin((1.0f - fInterpValue) * fTheta) * fOOSinTheta;
            fEndWeight = -CMaths::Sin(fTheta * fInterpValue) * fOOSinTheta;
        }
        else
        {
            fStartWeight = CMaths::Sin((1.0f - fInterpValue) * fTheta) * fOOSinTheta;
            fEndWeight = CMaths::Sin(fTheta * fInterpValue) * fOOSinTheta;
        }
        x = fStartWeight * quatStart.x + fEndWeight * quatEnd.x;
        y = fStartWeight * quatStart.y + fEndWeight * quatEnd.y;
        z = fStartWeight * quatStart.z + fEndWeight * quatEnd.z;
        w = fStartWeight * quatStart.w + fEndWeight * quatEnd.w;
    }
}

void CQuaternion::Slerp(const CQuaternion &quatStart, const CQuaternion &quatEnd, float fInterpValue)
{
    float fTheta, fOOSinTheta;
    InitSlerp(quatStart, quatEnd, &fTheta, &fOOSinTheta);
    Slerp(quatStart, quatEnd, fTheta, fOOSinTheta, fInterpValue);
}
