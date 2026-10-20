// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CBox;
class CColLine;
class CColModel;
class CColPoint;
class CMatrix;
class CColSphere;
class CSphere;

class CCollision
{
public:
    static bool TestSphereBox(const CSphere &sphere, const CBox &box);
    static bool TestLineSphere(const CColLine &line, const CColSphere &sphere);
    static void SortOutCollisionAfterLoad();
    static int32 ProcessColModels(const CMatrix &matA, CColModel &colModelA, const CMatrix &matB, CColModel &colModelB, CColPoint *aColPoints, CColPoint *aLineColPoints, float *aLineRatios, bool bReturnAllCollisions);
};
