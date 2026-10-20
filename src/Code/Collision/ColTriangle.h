// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "CompressedFloat.h"

class CColTriangle
{
public:
    int32 m_nIndex1;
    int32 m_nIndex2;
    int32 m_nIndex3;
    uint8 m_nSurfaceType;
    uint8 m_nLighting;
};

class CColTrianglePlane
{
public:
    CollisionVector m_compressedNormal;
    CollisionFloat m_compressedNormalOffset;
    uint8 m_nPrincipalAxis;
    void Set(const CollisionVector *aVectors, CColTriangle &tri);
    // inline (ColTriangle.h line 111 in the DWARF): a copy of the normal
    void GetNormal(CVector &normal) const { normal = m_compressedNormal; }
    float GetNormalX() const;
    float GetNormalY() const;
    float GetNormalZ() const;
    float GetNormalOffset() const;
};
