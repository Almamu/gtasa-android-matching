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
    void Set(int32 index1, int32 index2, int32 index3, uint8 nSurfaceType, uint8 nLighting)
    {
        m_nIndex1 = index1;
        m_nIndex2 = index2;
        m_nIndex3 = index3;
        m_nSurfaceType = nSurfaceType;
        m_nLighting = nLighting;
    }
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

struct CSerializedColTriangle
{
    uint16 m_nIndex1;
    uint16 m_nIndex2;
    uint16 m_nIndex3;
    uint8 m_nSurfaceType;
    uint8 m_nLighting;
    static CColTriangle *Fixup(CSerializedColTriangle *fromArray, int num);
};

struct CSerializedColTrianglePlane
{
    CompressedVector m_compressedNormal;
    CompressedFloat m_compressedNormalOffset;
    uint8 m_nPrincipalAxis;
    static CColTrianglePlane *Fixup(CSerializedColTrianglePlane *fromArray, int num);
};
