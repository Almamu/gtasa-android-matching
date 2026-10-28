// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CBox;
class CColLine;
class CColModel;
class CColBox;
class CCollisionData;
class CColPoint;
class CMatrix;
class CColSphere;
class CSphere;
class CColTriangle;
class CColTrianglePlane;
class CVector;

class CCollision
{
public:
    static void Init();
    static float DistToMathematicalLine2D(float LineStartX, float LineStartY, float LineDirX, float LineDirY,
                                          float PointX, float PointY);
    static bool Test2DLineAgainst2DLine(float Start1X, float Start1Y, float Delta1X, float Delta1Y, float Start2X,
                                        float Start2Y, float Delta2X, float Delta2Y);
    static bool TestSphereBox(const CSphere &sphere, const CBox &box);
    static float DistToLine(const CVector *pLineStart, const CVector *pLineEnd, const CVector *pPoint);
    static float DistToLineSqr(const CVector *pLineStart, const CVector *pLineEnd, const CVector *pPoint);
    static void CalculateTrianglePlanes(CColModel *pModel);
    static void RemoveTrianglePlanes(CCollisionData *pColData);
    static bool TestSphereTriangle(const CColSphere &sphere, const CVector *aVectors, const CColTriangle &triangle,
                                   const CColTrianglePlane &plane);
    static bool TestLineSphere(const CColLine &line, const CColSphere &sphere);
    static bool ProcessLineSphere(const CColLine &line, const CColSphere &sphere, CColPoint &colPoint,
                                  float &fCollisionRatio);
    static bool TestLineTriangle(const CColLine &line, const CVector *aVectors, const CColTriangle &triangle,
                                 const CColTrianglePlane &plane);
    static bool TestLineOfSight(const CColLine &line, const CMatrix &mat, CColModel &colModel, bool bSeeThroughStuff,
                                bool bShootThroughStuff);
    static void SortOutCollisionAfterLoad();
    static int32 ProcessColModels(const CMatrix &matA, CColModel &colModelA, const CMatrix &matB, CColModel &colModelB,
                                  CColPoint *aColPoints, CColPoint *aLineColPoints, float *aLineRatios,
                                  bool bReturnAllCollisions);
    static bool CheckCameraCollisionBuildings(int32 X, int32 Y, CColBox *pBox, CColSphere *pSph, CColSphere *pA,
                                              CColSphere *pB);
};
