#include "ColTriangle.h"
#include "../Maths/Maths.h"

int32 numTris;

void CColTrianglePlane::Set(const CollisionVector *aVectors, CColTriangle &tri)
{
    CVector normal;
    float normalOffset;

    CVector vec1, vec2, vec3;
    DecompressTranslationVector(vec1, aVectors[tri.m_nIndex1]);
    DecompressTranslationVector(vec2, aVectors[tri.m_nIndex2]);
    DecompressTranslationVector(vec3, aVectors[tri.m_nIndex3]);

    normal = CrossProduct(vec3 - vec1, vec2 - vec1);
    normal.Normalise();

    m_compressedNormal = normal;
    normalOffset = DotProduct(vec1, normal);
    m_compressedNormalOffset = normalOffset;

    if (ABS(normal.x) > ABS(normal.y) && ABS(normal.x) > ABS(normal.z))
    {
        if (normal.x > 0.0f)
            m_nPrincipalAxis = 0;
        else
            m_nPrincipalAxis = 1;
    }
    else if (ABS(normal.y) > ABS(normal.z))
    {
        if (normal.y > 0.0f)
            m_nPrincipalAxis = 2;
        else
            m_nPrincipalAxis = 3;
    }
    else
    {
        if (normal.z > 0.0f)
            m_nPrincipalAxis = 4;
        else
            m_nPrincipalAxis = 5;
    }
}
