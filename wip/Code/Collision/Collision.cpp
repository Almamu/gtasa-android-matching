// Work in progress (chunk #81). 37 of 63 functions drafted, 35 match.
// Not matching yet:
// - CalculateColPointInsideBox: 4 bytes longer; ours computes vecDiff.x before .z and lays out the three normal
//   cases with the x case falling through (the original jumps to the x and y cases and falls into z).
// - TestLineBox_DW: same size; two operand swaps (vmul rd.z, r in the x block's z lines 2228 and 2236), whichever
//   order the source gives.
// Not drafted (marked "not drafted yet" where they go): ProcessSphereBox, TestSphereTriangle,
// ProcessSphereTriangle, ProcessLineBox, TestLineTriangle, ProcessLineTriangle, TestLineOfSight, ProcessLineOfSight,
// ProcessVerticalLineTriangle, ProcessVerticalLine, IsStoredPolyStillValidVerticalLine, ProcessColModels (with its
// function statics), CheckCameraCollisionBuildings, SphereCastVsEntity, CheckCameraCollisionVehicles (its statics
// gpLastSittingOnEntity and gFramesSittingOnTimeOut), CheckCameraCollisionObjects, BuildCacheOfCameraCollision,
// CameraConeCastVsWorldCollision, SphereCastVsCaches, PointInPoly, ClosestPointsOnPoly,
// ClosestSquaredDistanceBetweenFiniteLines, SphereCastVersusVsPoly, SphereVsEntity, and the static
// gbTryDoubleSidedCollision (.bss 0x3110, before gTopSphereCastTest).
#include "Collision.h"
#include "ColBox.h"
#include "ColLine.h"
#include "ColModel.h"
#include "ColPoint.h"
#include "ColSphere.h"
#include "ColStore.h"
#include "ColTriangle.h"
#include "../Core/Camera.h"
#include "../Renderer/Streaming.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Core/World.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Task/TaskSecondary.h"

UInt8 Reds[1] = {255};
UInt8 Greens[1] = {255};
UInt8 Blues[1] = {255};

bool CCollision::bCamCollideWithVehicles = true;
bool CCollision::bCamCollideWithObjects = true;
bool CCollision::bCamCollideWithBuildings = true;
bool CCollision::bCamCollideWithPeds = true;
float CCollision::relVelCamCollisionVehiclesSqr = 0.01f;

CLinkList<CCollisionData *> CCollision::ms_colModelCache;
eLevelName CCollision::ms_collisionInMemory;
uint32 CCollision::ms_iProcessLineNumCrossings;

void CCollision::Init()
{
    ms_colModelCache.Init(50);
    ms_collisionInMemory = LEVEL_GENERIC;
    CColStore::Initialise();
}

void CCollision::Shutdown()
{
    CLink<CCollisionData *> *pLink = ms_colModelCache.GetLast()->GetPrevious();
    while (pLink != ms_colModelCache.GetFirst())
    {
        if (pLink->item)
            pLink->item->RemoveTrianglePlanes();
        pLink = pLink->GetPrevious();
    }
    ms_colModelCache.Shutdown();
    CColStore::Shutdown();
}

void CCollision::Update()
{
}

void CCollision::SortOutCollisionAfterLoad()
{
    CColStore::LoadCollision(TheCamera.m_cameraMatrix.GetTranslate(), false);
    CStreaming::LoadAllRequestedModels(false);
}

void CCollision::CalculateTrianglePlanes(CColModel *pModel)
{
    CCollisionData *pColData = pModel->GetCollisionData();
    if (pColData)
        CalculateTrianglePlanes(pColData);
}

void CCollision::CalculateTrianglePlanes(CCollisionData *pColData)
{
    if (pColData->m_nNoOfTriangles == 0)
        return;

    if (pColData->m_pTrianglePlaneArray)
    {
        CLink<CCollisionData *> *pLink = pColData->GetLinkPtr();
        pLink->Remove();
        ms_colModelCache.GetFirst()->Insert(pLink);
    }
    else
    {
        CLink<CCollisionData *> *pLink = ms_colModelCache.Insert(pColData);
        if (pLink == NULL)
        {
            CLink<CCollisionData *> *pTail = ms_colModelCache.GetLast()->GetPrevious();
            pTail->item->RemoveTrianglePlanes();
            ms_colModelCache.Remove(pTail);
            pLink = ms_colModelCache.Insert(pColData);
        }
        pColData->CalculateTrianglePlanes();
        pColData->SetLinkPtr(pLink);
    }
}

void CCollision::RemoveTrianglePlanes(CColModel *pModel)
{
    CCollisionData *pColData = pModel->GetCollisionData();
    if (pColData)
        RemoveTrianglePlanes(pColData);
}

void CCollision::RemoveTrianglePlanes(CCollisionData *pColData)
{
    if (pColData->m_pTrianglePlaneArray == NULL)
        return;
    CLink<CCollisionData *> *pLink = pColData->GetLinkPtr();
    ms_colModelCache.Remove(pLink);
    pColData->RemoveTrianglePlanes();
}

bool CCollision::TestSphereSphere(const CColSphere &sphereA, const CColSphere &sphereB)
{
    return (sphereA.m_vecCentre - sphereB.m_vecCentre).MagnitudeSqr() <
           CMaths::Sqr(sphereA.m_fRadius + sphereB.m_fRadius);
}

bool CCollision::ProcessSphereSphere(const CColSphere &sphereA, const CColSphere &sphereB, CColPoint &colPoint,
                                     float &fDistanceSqr)
{
    CVector vec = sphereA.m_vecCentre - sphereB.m_vecCentre;
    float fMagnitude = vec.Magnitude() - sphereB.m_fRadius;
    float fDepth = sphereA.m_fRadius - fMagnitude;
    fMagnitude = CMaths::Max(fMagnitude, 0.0f);

    float fMagnitudeSqr = CMaths::Sqr(fMagnitude);
    if (fMagnitude < sphereA.m_fRadius && fMagnitudeSqr < fDistanceSqr)
    {
        vec.Normalise();
        colPoint.SetPosition(sphereA.m_vecCentre - fMagnitude * vec);
        colPoint.SetNormal(vec);
        colPoint.SetDataA(sphereA.m_data);
        colPoint.SetDataB(sphereB.m_data);
        colPoint.SetDepth(fDepth);
        fDistanceSqr = fMagnitudeSqr;
        return true;
    }
    return false;
}

void CalculateColPointInsideBox(const CBox &box, const CVector &vec, CColPoint &colPoint)
{
    CVector vecDiff = vec - (box.m_vecMax + box.m_vecMin) * 0.5f;
    float fDistX = vecDiff.x > 0.0f ? box.m_vecMax.x - vec.x : vec.x - box.m_vecMin.x;
    float fDistY = vecDiff.y > 0.0f ? box.m_vecMax.y - vec.y : vec.y - box.m_vecMin.y;
    float fDistZ = vecDiff.z > 0.0f ? box.m_vecMax.z - vec.z : vec.z - box.m_vecMin.z;

    colPoint.SetPosition(vec);
    if (fDistX < fDistY && fDistX < fDistZ)
    {
        colPoint.SetNormal(vecDiff.x > 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f);
        colPoint.SetDepth(fDistX);
    }
    else if (fDistY < fDistX && fDistY < fDistZ)
    {
        colPoint.SetNormal(0.0f, vecDiff.y > 0.0f ? 1.0f : -1.0f, 0.0f);
        colPoint.SetDepth(fDistY);
    }
    else
    {
        colPoint.SetNormal(0.0f, 0.0f, vecDiff.z > 0.0f ? 1.0f : -1.0f);
        colPoint.SetDepth(fDistZ);
    }
}

bool CCollision::TestSphereBox(const CSphere &sphere, const CBox &box)
{
    if (sphere.m_vecCentre.x + sphere.m_fRadius < box.m_vecMin.x ||
        sphere.m_vecCentre.x - sphere.m_fRadius > box.m_vecMax.x)
        return false;
    if (sphere.m_fRadius + sphere.m_vecCentre.y < box.m_vecMin.y ||
        sphere.m_vecCentre.y - sphere.m_fRadius > box.m_vecMax.y)
        return false;
    if (sphere.m_fRadius + sphere.m_vecCentre.z < box.m_vecMin.z ||
        sphere.m_vecCentre.z - sphere.m_fRadius > box.m_vecMax.z)
        return false;
    return true;
}

// CCollision::ProcessSphereBox: not drafted yet

bool CCollision::PointInTriangle(const CVector &testPoint, const CVector *triPts)
{
    CVector v1 = triPts[1] - triPts[0];
    CVector v0 = triPts[2] - triPts[0];
    CVector v2 = testPoint - triPts[0];
    float dot00 = DotProduct(v0, v0);
    float dot01 = DotProduct(v0, v1);
    float dot02 = DotProduct(v0, v2);
    float dot11 = DotProduct(v1, v1);
    float dot12 = DotProduct(v1, v2);
    float fDenom = dot00 * dot11 - dot01 * dot01;
    float u = dot00 * dot12 - dot01 * dot02;
    if (u < 0.0f)
        return false;
    float v = dot11 * dot02 - dot01 * dot12;
    if (v < 0.0f)
        return false;
    if (u + v > fDenom)
        return false;
    return true;
}

// CCollision::TestSphereTriangle: not drafted yet

// CCollision::ProcessSphereTriangle: not drafted yet

bool CCollision::TestLineSphere(const CColLine &line, const CColSphere &sphere)
{
    CVector vecLine = line.m_vecEnd - line.m_vecStart;
    CVector vecToSphere = sphere.m_vecCentre - line.m_vecStart;
    float fLength = vecLine.Magnitude();
    if (fLength < 0.000001f)
        return vecToSphere.MagnitudeSqr() <= CMaths::Sqr(sphere.m_fRadius);

    float a = CMaths::Sqr(fLength);
    float b = -2.0f * DotProduct(vecLine, vecToSphere);
    float c = line.m_vecStart.MagnitudeSqr() + sphere.m_vecCentre.MagnitudeSqr() -
              2.0f * DotProduct(line.m_vecStart, sphere.m_vecCentre) - CMaths::Sqr(sphere.m_fRadius);
    float fDiscriminant = CMaths::Sqr(b) - 4.0f * a * c;
    if (fDiscriminant < 0.0f)
        return false;

    float t = (-b - CMaths::Sqrt(fDiscriminant)) / (2.0f * a);
    return t >= 0.0f && t <= 1.0f;
}

float CCollision::DistToLine(const CVector *pVecStart, const CVector *pVecEnd, const CVector *pPoint)
{
    CVector vecLine = *pVecEnd - *pVecStart;
    CVector vecPoint = *pPoint - *pVecStart;
    float fDot = DotProduct(vecLine, vecPoint);
    if (fDot <= 0.0f)
        return vecPoint.Magnitude();

    float fLineLengthSqr = vecLine.MagnitudeSqr();
    if (fDot >= fLineLengthSqr)
        return (*pPoint - *pVecEnd).Magnitude();

    float fDistSqr = vecPoint.MagnitudeSqr() - CMaths::Sqr(fDot) / fLineLengthSqr;
    if (fDistSqr <= 0.0f)
        return 0.0f;
    return CMaths::Sqrt(fDistSqr);
}

float CCollision::DistToLineSqr(const CVector *pVecStart, const CVector *pVecEnd, const CVector *pPoint)
{
    CVector vecLine = *pVecEnd - *pVecStart;
    CVector vecPoint = *pPoint - *pVecStart;
    float fDot = DotProduct(vecLine, vecPoint);
    if (fDot <= 0.0f)
        return vecPoint.MagnitudeSqr();

    float fLineLengthSqr = vecLine.MagnitudeSqr();
    if (fDot >= fLineLengthSqr)
        return (*pPoint - *pVecEnd).MagnitudeSqr();

    float fDistSqr = vecPoint.MagnitudeSqr() - CMaths::Sqr(fDot) / fLineLengthSqr;
    if (fDistSqr <= 0.0f)
        fDistSqr = 0.0f;
    return fDistSqr;
}

float CCollision::DistToMathematicalLine(const CVector *pVecStart, const CVector *pVecEnd, const CVector *pPoint)
{
    CVector vecLine = *pVecEnd - *pVecStart;
    CVector vecPoint = *pPoint - *pVecStart;
    float fDistSqr = vecPoint.MagnitudeSqr() - CMaths::Sqr(DotProduct(vecLine, vecPoint)) / vecLine.MagnitudeSqr();
    if (fDistSqr > 0.0f)
        return CMaths::Sqrt(fDistSqr);
    return 0.0f;
}

float CCollision::DistToMathematicalLine2D(float LineStartX, float LineStartY, float LineDirX, float LineDirY,
                                           float PointX, float PointY)
{
    float DeltaX = PointX - LineStartX;
    float DeltaY = PointY - LineStartY;

    float fDistanceAlongLine = DeltaX * LineDirX + DeltaY * LineDirY;

    float Val = DeltaX * DeltaX + DeltaY * DeltaY - fDistanceAlongLine * fDistanceAlongLine;
    if (Val > 0.0f)
        return CMaths::Sqrt(Val);
    return 0.0f;
}

float CCollision::DistAlongLine2D(float LineStartX, float LineStartY, float LineDirX, float LineDirY, float PointX,
                                  float PointY)
{
    float DeltaX = PointX - LineStartX;
    float DeltaY = PointY - LineStartY;

    float fDistanceAlongLine = DeltaX * LineDirX + DeltaY * LineDirY;
    return fDistanceAlongLine;
}

bool CCollision::ProcessLineSphere(const CColLine &line, const CColSphere &sphere, CColPoint &colPoint,
                                   float &fCollisionRatio)
{
    CVector vecDirection = line.m_vecEnd - line.m_vecStart;
    float fMagnitudeSqr = vecDirection.MagnitudeSqr();

    CVector vec = sphere.m_vecCentre - line.m_vecStart;
    float fDistance = DotProduct(vecDirection, vec);

    float b = fDistance;
    float c = vec.MagnitudeSqr() - CMaths::Sqr(sphere.m_fRadius);
    float d = CMaths::Sqr(b) - fMagnitudeSqr * c;

    if (d < 0.0f)
        return false;

    float fRatio = (b - CMaths::Sqrt(d)) / fMagnitudeSqr;

    if (fRatio < 0.0f || fRatio > 1.0f)
        return false;

    if (fRatio < fCollisionRatio)
    {
        CVector vecPosition = line.m_vecStart + vecDirection * fRatio;
        CVector vecNormal = vecPosition - sphere.m_vecCentre;
        vecNormal.Normalise();
        colPoint.SetPosition(vecPosition);
        colPoint.SetNormal(vecNormal);
        colPoint.SetDataB(sphere.m_data);
        colPoint.SetSurfaceTypeA(0);
        colPoint.SetPieceTypeA(0);
        fCollisionRatio = fRatio;
        ms_iProcessLineNumCrossings += 2;
        return true;
    }
    return false;
}

bool CCollision::TestLineBox_DW(const CColLine &line, const CBox &box)
{
    CVector d[4] = {box.m_vecMax - line.m_vecStart, line.m_vecEnd - box.m_vecMin, line.m_vecStart - box.m_vecMin,
                    box.m_vecMax - line.m_vecEnd};

    uint32 *p = (uint32 *)d;
    int32 s = (p[6] >> 31) | ((p[0] >> 30) & 2) | ((p[7] >> 29) & 4) | ((p[1] >> 28) & 8) | ((p[8] >> 27) & 16) |
              ((p[2] >> 26) & 32);
    int32 e = (p[3] >> 31) | ((p[9] >> 30) & 2) | ((p[4] >> 29) & 4) | ((p[10] >> 28) & 8) | ((p[5] >> 27) & 16) |
              ((p[11] >> 26) & 32);
    if (e & s)
        return false;
    if (e * s == 0)
        return true;
    int32 b = s | e;
    CVector rd = line.m_vecEnd - line.m_vecStart;
    float recip, x, y, z, r;

    if (b & 3)
    {
        recip = 1.0f / rd.x;
        if (b & 1)
        {
            r = d[2].x * recip;
            y = line.m_vecStart.y - rd.y * r;
            z = line.m_vecStart.z - r * rd.z;
            if (y > box.m_vecMin.y && y < box.m_vecMax.y && z > box.m_vecMin.z && z < box.m_vecMax.z)
                return true;
        }
        if (b & 2)
        {
            r = d[0].x * recip;
            y = line.m_vecStart.y + rd.y * r;
            z = line.m_vecStart.z + r * rd.z;
            if (y > box.m_vecMin.y && y < box.m_vecMax.y && z > box.m_vecMin.z && z < box.m_vecMax.z)
                return true;
        }
    }
    if (b & 12)
    {
        recip = 1.0f / rd.y;
        if (b & 4)
        {
            r = d[2].y * recip;
            x = line.m_vecStart.x - r * rd.x;
            z = line.m_vecStart.z - rd.z * r;
            if (x > box.m_vecMin.x && x < box.m_vecMax.x && z > box.m_vecMin.z && z < box.m_vecMax.z)
                return true;
        }
        if (b & 8)
        {
            r = d[0].y * recip;
            x = line.m_vecStart.x + r * rd.x;
            z = line.m_vecStart.z + rd.z * r;
            if (x > box.m_vecMin.x && x < box.m_vecMax.x && z > box.m_vecMin.z && z < box.m_vecMax.z)
                return true;
        }
    }
    if (b & 48)
    {
        recip = 1.0f / rd.z;
        if (b & 16)
        {
            r = d[2].z * recip;
            x = line.m_vecStart.x - r * rd.x;
            y = line.m_vecStart.y - rd.y * r;
            if (x > box.m_vecMin.x && x < box.m_vecMax.x && y > box.m_vecMin.y && y < box.m_vecMax.y)
                return true;
        }
        if (b & 32)
        {
            r = d[0].z * recip;
            x = line.m_vecStart.x + r * rd.x;
            y = line.m_vecStart.y + rd.y * r;
            if (x > box.m_vecMin.x && x < box.m_vecMax.x && y > box.m_vecMin.y && y < box.m_vecMax.y)
                return true;
        }
    }
    return false;
}

bool CCollision::TestLineBox(const CColLine &line, const CBox &box)
{
    bool res = TestLineBox_DW(line, box);
    return res;
}

bool CCollision::TestVerticalLineBox(const CColLine &Line, const CBox &box)
{
    float MinZ, MaxZ;

    if (Line.m_vecStart.x <= box.m_vecMin.x || Line.m_vecStart.y <= box.m_vecMin.y ||
        Line.m_vecStart.x >= box.m_vecMax.x || Line.m_vecStart.y >= box.m_vecMax.y)
        return false;

    if (Line.m_vecStart.z < Line.m_vecEnd.z)
    {
        MinZ = Line.m_vecStart.z;
        MaxZ = Line.m_vecEnd.z;
    }
    else
    {
        MinZ = Line.m_vecEnd.z;
        MaxZ = Line.m_vecStart.z;
    }

    if (MinZ > box.m_vecMax.z || MaxZ < box.m_vecMin.z)
        return false;

    return true;
}

// CCollision::ProcessLineBox: not drafted yet

bool CCollision::Test2DLineAgainst2DLine(float Start1X, float Start1Y, float Delta1X, float Delta1Y, float Start2X,
                                         float Start2Y, float Delta2X, float Delta2Y)
{
    float DotPr1 = (Start2X - Start1X) * Delta1Y - (Start2Y - Start1Y) * Delta1X;
    float DotPr2 = (Start2X - Start1X + Delta2X) * Delta1Y - (Start2Y - Start1Y + Delta2Y) * Delta1X;
    if (DotPr1 * DotPr2 > 0.0f)
        return false;

    DotPr1 = (Start1X - Start2X) * Delta2Y - (Start1Y - Start2Y) * Delta2X;
    DotPr2 = (Start1X - Start2X + Delta1X) * Delta2Y - (Start1Y - Start2Y + Delta1Y) * Delta2X;
    if (DotPr1 * DotPr2 > 0.0f)
        return false;

    return true;
}

bool ProcessDiscCollision(CColPoint &tempTriCol, const CMatrix &matBA, const CColDisk &disk, CColPoint &colPoint,
                          bool &lineCollision, float &lineRatio, CColPoint &lineColPoint)
{
    CVector vecTempColPt, vecTempColNorm;
    bool bCollided = false;
    float fWheelOffsetCalc;

    vecTempColPt = matBA * tempTriCol.GetPosition();
    vecTempColNorm = Multiply3x3(matBA, tempTriCol.GetNormal());

    if (CMaths::Abs(DotProduct(vecTempColNorm, disk.m_vecThickness)) < 0.77f &&
        CMaths::Abs(DotProduct(disk.m_vecThickness, vecTempColPt - disk.m_vecCentre)) < disk.m_fThickness)
    {
        fWheelOffsetCalc = CMaths::Sqr(disk.m_fRadius) - CMaths::Sqr(vecTempColPt.y - disk.m_vecCentre.y) -
                           CMaths::Sqr(vecTempColPt.x - disk.m_vecCentre.x);
        fWheelOffsetCalc = vecTempColPt.z + CMaths::Sqrt(fWheelOffsetCalc);

        if (fWheelOffsetCalc >= lineRatio)
        {
            lineCollision = true;
            lineRatio = fWheelOffsetCalc;
            lineColPoint = tempTriCol;
            lineColPoint.SetDepth(tempTriCol.GetDepth());
        }
    }
    else if (disk.m_data.m_nPieceType <= 16 && tempTriCol.GetDepth() > colPoint.GetDepth())
    {
        colPoint = tempTriCol;
        colPoint.SetDepth(tempTriCol.GetDepth());
        colPoint.SetSurfaceTypeB(60);
        bCollided = true;
    }
    return bCollided;
}

// CCollision::TestLineTriangle: not drafted yet

// CCollision::ProcessLineTriangle: not drafted yet

// CCollision::TestLineOfSight: not drafted yet

// CCollision::ProcessLineOfSight: not drafted yet

// CCollision::ProcessVerticalLineTriangle: not drafted yet

// CCollision::ProcessVerticalLine: not drafted yet

// CCollision::IsStoredPolyStillValidVerticalLine: not drafted yet

// CCollision::ProcessColModels: not drafted yet

CColCacheEntry *gpColCache;
CColCacheEntry *gpColCache2;
int32 gNumColCacheEntries;
float gLimitPrecisionOfBinarySearch = 0.001f;
int32 gNumEntitiesSetInvisible;
CEntity *gpMadeInvisibleEntities[10];
int32 gnLeft;
int32 gnBottom;
int32 gnRight;
int32 gnTop;

void CCollision::GetBoundingBoxFromTwoSpheres(CColBox *pBox, CColSphere *pA, CColSphere *pB)
{
    float rad = pA->m_fRadius;
    CVector *pPosA = &pA->m_vecCentre;
    CVector *pPosB = &pB->m_vecCentre;

    if (pPosA->x < pPosB->x)
    {
        pBox->m_vecMin.x = pPosA->x - rad;
        pBox->m_vecMax.x = pPosB->x + rad;
    }
    else
    {
        pBox->m_vecMin.x = pPosB->x - rad;
        pBox->m_vecMax.x = pPosA->x + rad;
    }

    if (pPosA->y < pPosB->y)
    {
        pBox->m_vecMin.y = pPosA->y - rad;
        pBox->m_vecMax.y = pPosB->y + rad;
    }
    else
    {
        pBox->m_vecMin.y = pPosB->y - rad;
        pBox->m_vecMax.y = pPosA->y + rad;
    }

    if (pPosA->z < pPosB->z)
    {
        pBox->m_vecMin.z = pPosA->z - rad;
        pBox->m_vecMax.z = pPosB->z + rad;
    }
    else
    {
        pBox->m_vecMin.z = pPosB->z - rad;
        pBox->m_vecMax.z = pPosA->z + rad;
    }
}

// CCollision::CheckCameraCollisionBuildings: not drafted yet

// CCollision::SphereCastVsEntity: not drafted yet

bool CCollision::IsThisVehicleSittingOnMe(CVehicle *pVehicleMe, CVehicle *pVehicleTest)
{
    if (pVehicleMe && pVehicleTest)
    {
        switch (pVehicleTest->GetBaseVehicleType())
        {
        case VEHICLE_TYPE_CAR:
        {
            CAutomobile *pAuto = (CAutomobile *)pVehicleTest;
            for (int32 i = 0; i < 4; i++)
            {
                if (pAuto->m_aGroundPhysicalPtrs[i] == pVehicleMe)
                    return true;
            }
            break;
        }
        case VEHICLE_TYPE_BIKE:
        {
            CBike *pBike = (CBike *)pVehicleTest;
            for (int32 i = 0; i < 4; i++)
            {
                if (pBike->m_aGroundPhysicalPtrs[i] == pVehicleMe)
                    return true;
            }
            break;
        }
        }
    }
    return false;
}

// CCollision::CheckCameraCollisionVehicles: not drafted yet

CVehicle *gpVehicleGettingInto;

// CCollision::CheckCameraCollisionObjects: not drafted yet

bool CCollision::CheckCameraCollisionPeds(int32 X, int32 Y, CVector *pPos, CVector *pNorm, float *pNearestDist)
{
    CRepeatSector &SectorR = CWorld::GetRepeatSector(X, Y);
    CPtrListDoubleLink &List = SectorR.GetOverlapPedPtrList();
    CPtrNode *pNode = List.GetHeadPtr();
    bool bCollided = false;

    float pedHeight = 2.0f;
    float pedCylWidthSqr = CMaths::Sqr(gPedCylinderWidth);

    CVector norm = *pNorm;
    norm.z = 0.0f;
    norm.Normalise();
    CVector planePos = *pPos;
    float normalOffset = DotProduct(planePos, norm);
    float nomul = 1.0f;

    for (; pNode; pNode = pNode->GetNextPtr())
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();

        if (pEntity->GetScanCode() != CWorld::GetCurrentScanCode())
        {
            pEntity->SetScanCode(CWorld::GetCurrentScanCode());

            if (pEntity->GetIsVisible() && pEntity != CWorld::pIgnoreEntity)
            {
                CPed *pPed = (CPed *)pEntity;
                if (!pPed->IsPlayer())
                {
                    CVector d = *pPos - pPed->GetBoundCentre();

                    float delta = d.x * d.x + d.y * d.y;
                    if (delta < pedCylWidthSqr)
                    {
                        float distanceToPed = GetNearestDistanceOfPedSphereToCameraNearClip(pPed);
                        if (distanceToPed <= 0.0f)
                        {
                            gpMadeInvisibleEntities[gNumEntitiesSetInvisible] = pPed;
                            pPed->RegisterReference(&gpMadeInvisibleEntities[gNumEntitiesSetInvisible]);
                            gNumEntitiesSetInvisible++;

                            CTaskSimpleHoldEntity *pTaskHold = pPed->GetPedIntelligence()->GetTaskHold(false);
                            if (pTaskHold && pTaskHold->GetEntityBeingHeld())
                            {
                                CEntity *pHeld = pTaskHold->GetEntityBeingHeld();
                                if (pHeld->GetIsVisible())
                                {
                                    pHeld->SetIsVisible(false);
                                    gpMadeInvisibleEntities[gNumEntitiesSetInvisible] = pHeld;
                                    pHeld->RegisterReference(&gpMadeInvisibleEntities[gNumEntitiesSetInvisible]);
                                    gNumEntitiesSetInvisible++;
                                }
                            }
                            pPed->SetIsVisible(false);
                            bCollided = true;
                        }
                    }
                }
            }
        }
    }
    return bCollided;
}

// CCollision::BuildCacheOfCameraCollision: not drafted yet

bool CCollision::CheckPeds(CVector *pSource, CVector *pNorm, float *pNearest)
{
    if (!bCamCollideWithPeds)
        return false;

    bool bCollided = false;

    const int32 nLeft = gnLeft;
    const int32 nBottom = gnBottom;
    const int32 nRight = gnRight;
    const int32 nTop = gnTop;

    for (int32 Y = nBottom; Y <= nTop; Y++)
        for (int32 X = nLeft; X <= nRight; X++)
            bCollided |= CheckCameraCollisionPeds(X, Y, pSource, pNorm, pNearest);

    return bCollided;
}

void ResetMadeInvisibleObjects()
{
    for (int32 i = 0; i < gNumEntitiesSetInvisible; i++)
    {
        if (gpMadeInvisibleEntities[i])
        {
            gpMadeInvisibleEntities[i]->SetIsVisible(true);
            if (gpMadeInvisibleEntities[i])
                gpMadeInvisibleEntities[i]->CleanUpOldReference(&gpMadeInvisibleEntities[i]);
            gpMadeInvisibleEntities[i] = NULL;
        }
    }
    gNumEntitiesSetInvisible = 0;
}

bool gTopSphereCastTest;

// CCollision::CameraConeCastVsWorldCollision: not drafted yet

// CCollision::SphereCastVsCaches: not drafted yet

bool CCollision::SphereCastVsBBox(CColSphere *pA, CColSphere *pB, CColBox *pBox)
{
    CColBox bigBox = *pBox;
    float rad = pA->m_fRadius;

    bigBox.m_vecMin.x -= rad;
    bigBox.m_vecMin.y -= rad;
    bigBox.m_vecMin.z -= rad;

    bigBox.m_vecMax.x += rad;
    bigBox.m_vecMax.y += rad;
    bigBox.m_vecMax.z += rad;

    CColLine line(pA->m_vecCentre, pB->m_vecCentre);
    return TestLineBox(line, bigBox);
}

bool CCollision::SphereCastVsSphere(CColSphere *pA, CColSphere *pB, CColSphere *pS)
{
    if (TestSphereSphere(*pA, *pS))
        return true;

    if (TestSphereSphere(*pB, *pS))
        return true;

    CColLine line(pA->m_vecCentre, pB->m_vecCentre);
    CColSphere sph = *pS;
    sph.m_fRadius += pA->m_fRadius;

    return TestLineSphere(line, sph);
}

int32 CCollision::RayPolyPOP(CVector *pRS, CVector *pRD, CColTriangle *pP, CVector *pNormal, CVector *pVert)
{
    CVector d = *pVert - *pRS;
    float t = DotProduct(d, *pNormal);

    if (t > 0.0f)
        return false;

    float s = DotProduct(*pNormal, *pRD);
    if (t <= s)
        return false;

    t = t / s;
    *pRS += *pRD * t;

    return true;
}

int32 CCollision::GetPrincipleAxis(CVector *pNormal)
{
    CVector a(CMaths::Abs(pNormal->x), CMaths::Abs(pNormal->y), CMaths::Abs(pNormal->z));
    if (a.x > a.y && a.x > a.z)
        return 0;
    if (a.y > a.z)
        return 2;
    return 4;
}

// CCollision::PointInPoly: not drafted yet

void CCollision::ClosestPointOnLine(CVector *pP, CVector *pS, CVector *pE, CVector *pClosest)
{
    CVector dir = *pE - *pS;
    float len = dir.Magnitude();
    dir /= len;

    float t = DotProduct(*pP - *pS, dir);
    if (t < 0.0f)
        *pClosest = *pS;
    else if (t > len)
        *pClosest = *pE;
    else
        *pClosest = *pS + dir * t;
}

// CCollision::ClosestPointsOnPoly: not drafted yet

void CCollision::Closest3(CVector *pP, CVector *pClosest)
{
    float len0 = (*pClosest - pP[0]).MagnitudeSqr();
    float len1 = (*pClosest - pP[1]).MagnitudeSqr();
    float len2 = (*pClosest - pP[2]).MagnitudeSqr();

    if (len0 < len1)
    {
        if (len0 < len2)
            *pClosest = pP[0];
        else
            *pClosest = pP[2];
    }
    else
    {
        if (len1 < len2)
            *pClosest = pP[1];
        else
            *pClosest = pP[2];
    }
}

void CCollision::ClosestPointOnPoly(CColTriangle *pP, CVector *pVerts, CVector *pClosest)
{
    CVector cpol[3];
    ClosestPointsOnPoly(pP, pVerts, pClosest, cpol);
    Closest3(cpol, pClosest);
}

// ClosestSquaredDistanceBetweenFiniteLines: not drafted yet

// CCollision::SphereCastVersusVsPoly: not drafted yet

// CCollision::SphereVsEntity: not drafted yet
