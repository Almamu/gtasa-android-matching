// Left (10 of 16 functions match):
// - CEntity::IsEntityOccluded is 64 bytes over (3392 against 3328): the corner tests are decoded (bound box min,
//   max, (min.x, max.y, max.z), (max.x, min.y, min.z), then for boxes over 60 x 60 x 30 (min.x, min.y, max.z) and
//   (max.x, min.y, max.z)). The DWARF has no Min/Max locals, so each corner reads GetColModel(...).GetBoundBoxMin()/
//   Max() again (3148 bytes with the two references); the bVisible chain still needs work.
// - COccluder::ProcessOneOccluder is 68 bytes short (4036 against 4104); the corner sums and face tests are decoded.
// - COcclusion::AddOne and IsPositionOccluded are 4 bytes short: scheduling of the setter stores, and the original
//   stores Pos to the stack only after the NumActiveOccluders check.
// - CActiveOccluder::IsPointBehindOccluder (same size): the original hoists the camera position loads out of the loop.
// - COccluder::ProcessLineSegment (same size): the original lays out the "point inside the line" case first.

#include "occlusion.h"
#include "Draw.h"
#include "../Core/Entity.h"
#include "../Collision/ColModel.h"
#include "../ModelInfo/BaseModelInfo.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Core/Camera.h"
#include "../Core/Game.h"
#include "../Maths/matrix.h"
#include "../skeleton/skeleton.h"
#include "../../RWMBR/SDK/driver/mbr/drvmodel.h"

typedef CVector COccVector;

COccluder COcclusion::aOccluders[1000];
Int32 COcclusion::NumOccludersOnMap;
COccluder COcclusion::aInteriorOccluders[40];
Int32 COcclusion::NumInteriorOccludersOnMap;
CActiveOccluder COcclusion::aActiveOccluders[28];
Int32 COcclusion::NumActiveOccluders;
Int16 COcclusion::FarAwayList = -1;
Int16 COcclusion::NearbyList = -1;
Int16 COcclusion::ListWalkThroughFA = -1;
Int16 COcclusion::PreviousListWalkThroughFA = -1;
bool COcclusion::bRenderShadows;

bool bDispayOccDebugStuff;
bool gFaceFacingCamera[8];
COccVector gOccluderCoors[8];
COccVector gCenterOnScreen;
COccVector gOccluderCoorsOnScreen[8];
bool gOccluderCoorsValid[8];
float gMinXInOccluder;
float gMaxXInOccluder;
float gMinYInOccluder;
float gMaxYInOccluder;

bool CalcScreenCoors(const COccVector &In, COccVector *pResult, float *pScaleX, float *pScaleY)
{
    *pResult = TheCamera.m_viewMatrix * In;

    if (pResult->z <= 1.0f)
        return false;

    float recipZ = 1.0f / pResult->z;
    pResult->x *= recipZ * RsGlobal.screenWidth;
    pResult->y *= recipZ * RsGlobal.screenHeight;

    *pScaleX = recipZ * RsGlobal.screenWidth;
    *pScaleY = recipZ * RsGlobal.screenHeight;

    *pScaleX *= 70.0f / CDraw::GetFOV();
    *pScaleY *= 70.0f / CDraw::GetFOV();

    return true;
}

bool CalcScreenCoors(const COccVector &In, COccVector *pResult)
{
    *pResult = TheCamera.m_viewMatrix * In;

    if (pResult->z <= 1.0f)
        return false;

    float recipZ = 1.0f / pResult->z;
    pResult->x *= recipZ * RsGlobal.screenWidth;
    pResult->y *= recipZ * RsGlobal.screenHeight;

    return true;
}

bool DoesInfiniteLineCrossFiniteLine(float Finite1X, float Finite1Y, float Finite2X, float Finite2Y, float BaseX,
                                     float BaseY, float DeltaX, float DeltaY)
{
    return ((Finite1X - BaseX) * DeltaY - (Finite1Y - BaseY) * DeltaX) *
               ((Finite2X - BaseX) * DeltaY - (Finite2Y - BaseY) * DeltaX) <
           0.0f;
}

bool DoesInfiniteLineTouchScreen(float BaseX, float BaseY, float DeltaX, float DeltaY)
{
    if (BaseX > 0.0f && BaseY > 0.0f && BaseX < RsGlobal.screenWidth && BaseY < RsGlobal.screenHeight)
        return true;

    if (DoesInfiniteLineCrossFiniteLine(0.0f, 0.0f, RsGlobal.screenWidth, 0.0f, BaseX, BaseY, DeltaX, DeltaY))
        return true;
    if (DoesInfiniteLineCrossFiniteLine(0.0f, 0.0f, 0.0f, RsGlobal.screenHeight, BaseX, BaseY, DeltaX, DeltaY))
        return true;
    if (DoesInfiniteLineCrossFiniteLine(RsGlobal.screenWidth, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight, BaseX,
                                        BaseY, DeltaX, DeltaY))
        return true;
    if (DoesInfiniteLineCrossFiniteLine(0.0f, RsGlobal.screenHeight, RsGlobal.screenWidth, RsGlobal.screenHeight, BaseX,
                                        BaseY, DeltaX, DeltaY))
        return true;

    return false;
}

void COcclusion::Init()
{
    NumOccludersOnMap = 0;
    NumInteriorOccludersOnMap = 0;

    FarAwayList = -1;
    NearbyList = -1;
    ListWalkThroughFA = -1;
    PreviousListWalkThroughFA = -1;
}

void COcclusion::AddOne(float X, float Y, float Z, float ArgWidth, float ArgLength, float ArgHeight, float ZRot,
                        float YRot, float XRot, UInt32 Flags, bool bInterior)
{
    Int32 Length, Width, Height;
    Int32 NumZeros;

    Length = CMaths::Abs(ArgLength);
    Width = CMaths::Abs(ArgWidth);
    Height = CMaths::Abs(ArgHeight);

    NumZeros = 0;
    if (Length == 0)
        NumZeros++;
    if (Width == 0)
        NumZeros++;
    if (Height == 0)
        NumZeros++;

    if (NumZeros > 1)
        return;

    while (ZRot < 0.0f)
        ZRot += 360.0f;
    while (ZRot > 360.0f)
        ZRot -= 360.0f;
    while (YRot < 0.0f)
        YRot += 360.0f;
    while (YRot > 360.0f)
        YRot -= 360.0f;
    while (XRot < 0.0f)
        XRot += 360.0f;
    while (XRot > 360.0f)
        XRot -= 360.0f;

    ZRot *= PI / 180.0f;
    YRot *= PI / 180.0f;
    XRot *= PI / 180.0f;

    if (!bInterior)
    {
        if (NumOccludersOnMap >= 1000)
            return;

        aOccluders[NumOccludersOnMap].SetCenterX(X);
        aOccluders[NumOccludersOnMap].SetCenterY(Y);
        aOccluders[NumOccludersOnMap].SetCenterZ(Z);
        aOccluders[NumOccludersOnMap].SetLength(Length);
        aOccluders[NumOccludersOnMap].SetWidth(Width);
        aOccluders[NumOccludersOnMap].SetHeight(Height);
        aOccluders[NumOccludersOnMap].SetRotX(XRot);
        aOccluders[NumOccludersOnMap].SetRotY(YRot);
        aOccluders[NumOccludersOnMap].SetRotZ(ZRot);
        aOccluders[NumOccludersOnMap].bDontStream = Flags ? true : false;
        aOccluders[NumOccludersOnMap].NextInList = FarAwayList;
        FarAwayList = NumOccludersOnMap;

        NumOccludersOnMap++;
    }
    else
    {
        if (NumInteriorOccludersOnMap >= 40)
            return;

        aInteriorOccluders[NumInteriorOccludersOnMap].SetCenterX(X);
        aInteriorOccluders[NumInteriorOccludersOnMap].SetCenterY(Y);
        aInteriorOccluders[NumInteriorOccludersOnMap].SetCenterZ(Z);
        aInteriorOccluders[NumInteriorOccludersOnMap].SetLength(Length);
        aInteriorOccluders[NumInteriorOccludersOnMap].SetWidth(Width);
        aInteriorOccluders[NumInteriorOccludersOnMap].SetHeight(Height);
        aInteriorOccluders[NumInteriorOccludersOnMap].SetRotX(XRot);
        aInteriorOccluders[NumInteriorOccludersOnMap].SetRotY(YRot);
        aInteriorOccluders[NumInteriorOccludersOnMap].SetRotZ(ZRot);

        NumInteriorOccludersOnMap++;
    }
}

bool IsPointInsideLine(float LineBaseX, float LineBaseY, float LineDeltaX, float LineDeltaY, float TestPointX,
                       float TestPointY, float Radius)
{
    return (TestPointX - LineBaseX) * LineDeltaY - (TestPointY - LineBaseY) * LineDeltaX >= Radius;
}

void COcclusion::ProcessBeforeRendering()
{
    Int32 ActiveOccluder, HideBehindOccluder, C;
    Int16 ListWalkThrough, PreviousListWalkThrough;

    NumActiveOccluders = 0;

    if (CGame::currArea == 0)
    {
        if (ListWalkThroughFA == -1)
        {
            PreviousListWalkThroughFA = -1;
            ListWalkThroughFA = FarAwayList;
        }

        if (ListWalkThroughFA != -1)
        {
            for (Int32 Tries = 0; Tries < 16; Tries++)
            {
                if (ListWalkThroughFA == -1)
                    break;

                if (aOccluders[ListWalkThroughFA].NearCamera())
                {
                    Int16 OurIndex = ListWalkThroughFA;

                    if (PreviousListWalkThroughFA == -1)
                        FarAwayList = aOccluders[ListWalkThroughFA].NextInList;
                    else
                        aOccluders[PreviousListWalkThroughFA].NextInList = aOccluders[ListWalkThroughFA].NextInList;

                    ListWalkThroughFA = aOccluders[ListWalkThroughFA].NextInList;

                    aOccluders[OurIndex].NextInList = NearbyList;
                    NearbyList = OurIndex;
                }
                else
                {
                    PreviousListWalkThroughFA = ListWalkThroughFA;
                    ListWalkThroughFA = aOccluders[ListWalkThroughFA].NextInList;
                }
            }
        }

        ListWalkThrough = NearbyList;
        PreviousListWalkThrough = -1;
        while (ListWalkThrough != -1)
        {
            if (NumActiveOccluders < 28 &&
                aOccluders[ListWalkThrough].ProcessOneOccluder(&aActiveOccluders[NumActiveOccluders]))
                NumActiveOccluders++;

            if (!aOccluders[ListWalkThrough].NearCamera())
            {
                Int16 OurIndex = ListWalkThrough;

                if (PreviousListWalkThrough == -1)
                    NearbyList = aOccluders[ListWalkThrough].NextInList;
                else
                    aOccluders[PreviousListWalkThrough].NextInList = aOccluders[ListWalkThrough].NextInList;

                ListWalkThrough = aOccluders[ListWalkThrough].NextInList;

                aOccluders[OurIndex].NextInList = FarAwayList;
                FarAwayList = OurIndex;
            }
            else
            {
                PreviousListWalkThrough = ListWalkThrough;
                ListWalkThrough = aOccluders[ListWalkThrough].NextInList;
            }
        }
    }
    else
    {
        for (Int32 IntOcc = 0; IntOcc < NumInteriorOccludersOnMap; IntOcc++)
        {
            if (NumActiveOccluders < 28 &&
                aInteriorOccluders[IntOcc].ProcessOneOccluder(&aActiveOccluders[NumActiveOccluders]))
                NumActiveOccluders++;
        }
    }

    for (ActiveOccluder = 0; ActiveOccluder < NumActiveOccluders; ActiveOccluder++)
    {
        for (HideBehindOccluder = 0; HideBehindOccluder < NumActiveOccluders; HideBehindOccluder++)
        {
            if (ActiveOccluder != HideBehindOccluder &&
                aActiveOccluders[HideBehindOccluder].DistToCam < aActiveOccluders[ActiveOccluder].DistToCam)
            {
                if (OccluderHidesBehind(&aActiveOccluders[ActiveOccluder], &aActiveOccluders[HideBehindOccluder]))
                {
                    for (C = ActiveOccluder; C < NumActiveOccluders - 1; C++)
                        aActiveOccluders[C] = aActiveOccluders[C + 1];

                    NumActiveOccluders--;
                    ActiveOccluder--;
                    HideBehindOccluder = NumActiveOccluders;
                }
            }
        }
    }
}

bool COcclusion::OccluderHidesBehind(CActiveOccluder *pTestOcc, CActiveOccluder *pHideOcc)
{
    Int32 TestLine, HideLine;
    COcclusionLine *pTestLine, *pHideLine;

    if (pTestOcc->LinesUsed == 0)
        return pHideOcc->LinesUsed == 0;

    for (TestLine = 0; TestLine < pTestOcc->LinesUsed; TestLine++)
    {
        pTestLine = &pTestOcc->Lines[TestLine];
        for (HideLine = 0; HideLine < pHideOcc->LinesUsed; HideLine++)
        {
            pHideLine = &pHideOcc->Lines[HideLine];

            if (!IsPointInsideLine(pHideLine->BaseX, pHideLine->BaseY, pHideLine->DeltaX, pHideLine->DeltaY,
                                   pTestLine->BaseX, pTestLine->BaseY, 0.0f))
                return false;
            if (!IsPointInsideLine(pHideLine->BaseX, pHideLine->BaseY, pHideLine->DeltaX, pHideLine->DeltaY,
                                   pTestLine->BaseX + pTestLine->DeltaX * pTestLine->Length,
                                   pTestLine->BaseY + pTestLine->DeltaY * pTestLine->Length, 0.0f))
                return false;
        }
    }

    return true;
}

bool COccluder::ProcessOneOccluder(CActiveOccluder *pActive)
{
    CVector Pos, VecX, VecY, VecZ;
    float ScaleX, ScaleY;
    bool bFaceFacingCamera[6];
    CVector FaceNormal[6];
    Int32 C, Face;

    pActive->LinesUsed = 0;

    Pos = CVector(GetCenterX(), GetCenterY(), GetCenterZ());

    if (!CalcScreenCoors(Pos, &gCenterOnScreen, &ScaleX, &ScaleY))
        return false;

    if (gCenterOnScreen.z < -150.0f || gCenterOnScreen.z > 300.0f)
        return false;

    pActive->DistToCam = gCenterOnScreen.z - CVector(GetLength(), GetWidth(), GetHeight()).Magnitude();

    CMatrix XRot, YRot, ZRot, Full;
    XRot.SetRotateX(GetRotX());
    YRot.SetRotateY(GetRotY());
    ZRot.SetRotateZ(GetRotZ());
    Full = YRot * XRot * ZRot;

    gMinXInOccluder = gMinYInOccluder = 999999.88f;
    gMaxXInOccluder = gMaxYInOccluder = -999999.88f;

    if (GetLength() == 0.0f || GetWidth() == 0.0f || GetHeight() == 0.0f)
    {
        if (GetLength() == 0.0f)
        {
            VecX = Full * CVector(GetWidth() * 0.5f, 0.0f, 0.0f);
            VecY = Full * CVector(0.0f, 0.0f, GetHeight() * 0.5f);
        }
        else if (GetWidth() == 0.0f)
        {
            VecX = Full * CVector(0.0f, GetLength() * 0.5f, 0.0f);
            VecY = Full * CVector(0.0f, 0.0f, GetHeight() * 0.5f);
        }
        else if (GetHeight() == 0.0f)
        {
            VecX = Full * CVector(0.0f, GetLength() * 0.5f, 0.0f);
            VecY = Full * CVector(GetWidth() * 0.5f, 0.0f, 0.0f);
        }

        gOccluderCoors[0] = Pos + VecX + VecY;
        gOccluderCoors[1] = Pos - VecX + VecY;
        gOccluderCoors[2] = Pos - VecX - VecY;
        gOccluderCoors[3] = Pos + VecX - VecY;

        for (C = 0; C < 4; C++)
            gOccluderCoorsValid[C] = CalcScreenCoors(gOccluderCoors[C], &gOccluderCoorsOnScreen[C], &ScaleX, &ScaleY);

        if (ProcessLineSegment(0, 1, pActive))
            return false;
        if (ProcessLineSegment(1, 2, pActive))
            return false;
        if (ProcessLineSegment(2, 3, pActive))
            return false;
        if (ProcessLineSegment(3, 0, pActive))
            return false;

        if (gMaxXInOccluder - gMinXInOccluder < RsGlobal.screenWidth * 0.1f ||
            gMaxYInOccluder - gMinYInOccluder < RsGlobal.screenHeight * 0.07f)
            return false;

        CVector Normal = CrossProduct(VecX, VecY);
        Normal.Normalise();
        CVector Coors = Pos;

        pActive->FaceNormals[0] = Normal;
        pActive->FaceOffset[0] = DotProduct(Coors, Normal);

        pActive->FacesUsed = 1;
    }
    else
    {
        VecX = Full * CVector(0.0f, GetLength() * 0.5f, 0.0f);
        VecY = Full * CVector(GetWidth() * 0.5f, 0.0f, 0.0f);
        VecZ = Full * CVector(0.0f, 0.0f, GetHeight() * 0.5f);

        FaceNormal[0] = VecX;
        FaceNormal[1] = -VecX;
        FaceNormal[2] = VecY;
        FaceNormal[3] = -VecY;
        FaceNormal[4] = VecZ;
        FaceNormal[5] = -VecZ;

        for (Face = 0; Face < 6; Face++)
            bFaceFacingCamera[Face] =
                DotProduct(FaceNormal[Face], Pos + FaceNormal[Face] - TheCamera.GetPosition()) < 0.0f;

        gOccluderCoors[0] = Pos + VecX + VecY + VecZ;
        gOccluderCoors[1] = Pos - VecX + VecY + VecZ;
        gOccluderCoors[2] = Pos + VecX - VecY + VecZ;
        gOccluderCoors[3] = Pos - VecX - VecY + VecZ;
        gOccluderCoors[4] = Pos + VecX + VecY - VecZ;
        gOccluderCoors[5] = Pos - VecX + VecY - VecZ;
        gOccluderCoors[6] = Pos + VecX - VecY - VecZ;
        gOccluderCoors[7] = Pos - VecX - VecY - VecZ;

        for (C = 0; C < 8; C++)
            gOccluderCoorsValid[C] = CalcScreenCoors(gOccluderCoors[C], &gOccluderCoorsOnScreen[C], &ScaleX, &ScaleY);

        if (bFaceFacingCamera[0] != bFaceFacingCamera[2] && ProcessLineSegment(0, 4, pActive))
            return false;
        if (bFaceFacingCamera[0] != bFaceFacingCamera[3] && ProcessLineSegment(2, 6, pActive))
            return false;
        if (bFaceFacingCamera[0] != bFaceFacingCamera[4] && ProcessLineSegment(0, 2, pActive))
            return false;
        if (bFaceFacingCamera[0] != bFaceFacingCamera[5] && ProcessLineSegment(4, 6, pActive))
            return false;

        if (bFaceFacingCamera[1] != bFaceFacingCamera[2] && ProcessLineSegment(1, 5, pActive))
            return false;
        if (bFaceFacingCamera[1] != bFaceFacingCamera[3] && ProcessLineSegment(3, 7, pActive))
            return false;
        if (bFaceFacingCamera[1] != bFaceFacingCamera[4] && ProcessLineSegment(1, 3, pActive))
            return false;
        if (bFaceFacingCamera[1] != bFaceFacingCamera[5] && ProcessLineSegment(5, 7, pActive))
            return false;

        if (bFaceFacingCamera[2] != bFaceFacingCamera[4] && ProcessLineSegment(0, 1, pActive))
            return false;
        if (bFaceFacingCamera[3] != bFaceFacingCamera[4] && ProcessLineSegment(2, 3, pActive))
            return false;
        if (bFaceFacingCamera[3] != bFaceFacingCamera[5] && ProcessLineSegment(6, 7, pActive))
            return false;
        if (bFaceFacingCamera[2] != bFaceFacingCamera[5] && ProcessLineSegment(4, 5, pActive))
            return false;

        if (gMaxXInOccluder - gMinXInOccluder < RsGlobal.screenWidth * 0.15f ||
            gMaxYInOccluder - gMinYInOccluder < RsGlobal.screenHeight * 0.1f)
            return false;

        pActive->FacesUsed = 0;
        for (Face = 0; Face < 6; Face++)
        {
            if (bFaceFacingCamera[Face])
            {
                CVector Normal = FaceNormal[Face];
                CVector Coors = Pos + FaceNormal[Face];
                Normal.Normalise();

                pActive->FaceNormals[pActive->FacesUsed] = Normal;
                pActive->FaceOffset[pActive->FacesUsed] = DotProduct(Coors, Normal);

                pActive->FacesUsed++;
            }
        }
    }

    return true;
}

bool COccluder::ProcessLineSegment(Int32 Pnt1, Int32 Pnt2, CActiveOccluder *pActive)
{
    COccVector CoorsPoint1, CoorsPoint2;
    COccVector CoorsPoint1OnScreen, CoorsPoint2OnScreen;
    float Diff1, Diff2, Interp;
    float BaseX, BaseY, DeltaX, DeltaY;
    float ScaleX, ScaleY;

    if (!gOccluderCoorsValid[Pnt1] && !gOccluderCoorsValid[Pnt2])
        return true;

    if (gOccluderCoorsValid[Pnt1])
    {
        CoorsPoint1OnScreen = gOccluderCoorsOnScreen[Pnt1];
    }
    else
    {
        Diff1 = CMaths::Abs((TheCamera.m_viewMatrix * gOccluderCoors[Pnt1]).z - 1.1f);
        Diff2 = CMaths::Abs((TheCamera.m_viewMatrix * gOccluderCoors[Pnt2]).z - 1.1f);
        Interp = Diff2 / (Diff1 + Diff2);
        CoorsPoint1 = gOccluderCoors[Pnt1] * Interp + gOccluderCoors[Pnt2] * (1.0f - Interp);
        if (!CalcScreenCoors(CoorsPoint1, &CoorsPoint1OnScreen, &ScaleX, &ScaleY))
            return true;
    }

    if (gOccluderCoorsValid[Pnt2])
    {
        CoorsPoint2OnScreen = gOccluderCoorsOnScreen[Pnt2];
    }
    else
    {
        Diff1 = CMaths::Abs((TheCamera.m_viewMatrix * gOccluderCoors[Pnt1]).z - 1.1f);
        Diff2 = CMaths::Abs((TheCamera.m_viewMatrix * gOccluderCoors[Pnt2]).z - 1.1f);
        Interp = Diff2 / (Diff1 + Diff2);
        CoorsPoint2 = gOccluderCoors[Pnt1] * Interp + gOccluderCoors[Pnt2] * (1.0f - Interp);
        if (!CalcScreenCoors(CoorsPoint2, &CoorsPoint2OnScreen, &ScaleX, &ScaleY))
            return true;
    }

    gMinXInOccluder = CMaths::Min(gMinXInOccluder, CoorsPoint1OnScreen.x);
    gMinXInOccluder = CMaths::Min(gMinXInOccluder, CoorsPoint2OnScreen.x);
    gMaxXInOccluder = CMaths::Max(gMaxXInOccluder, CoorsPoint1OnScreen.x);
    gMaxXInOccluder = CMaths::Max(gMaxXInOccluder, CoorsPoint2OnScreen.x);
    gMinYInOccluder = CMaths::Min(gMinYInOccluder, CoorsPoint1OnScreen.y);
    gMinYInOccluder = CMaths::Min(gMinYInOccluder, CoorsPoint2OnScreen.y);
    gMaxYInOccluder = CMaths::Max(gMaxYInOccluder, CoorsPoint1OnScreen.y);
    gMaxYInOccluder = CMaths::Max(gMaxYInOccluder, CoorsPoint2OnScreen.y);

    DeltaX = CoorsPoint2OnScreen.x - CoorsPoint1OnScreen.x;
    DeltaY = CoorsPoint2OnScreen.y - CoorsPoint1OnScreen.y;

    BaseX = CoorsPoint1OnScreen.x;
    BaseY = CoorsPoint1OnScreen.y;

    if (!IsPointInsideLine(BaseX, BaseY, DeltaX, DeltaY, gCenterOnScreen.x, gCenterOnScreen.y, 0.0f))
    {
        BaseX += DeltaX;
        BaseY += DeltaY;
        DeltaX = -DeltaX;
        DeltaY = -DeltaY;
    }

    pActive->Lines[pActive->LinesUsed].Length = CMaths::Sqrt(DeltaX * DeltaX + DeltaY * DeltaY);
    DeltaX /= pActive->Lines[pActive->LinesUsed].Length;
    DeltaY /= pActive->Lines[pActive->LinesUsed].Length;

    pActive->Lines[pActive->LinesUsed].BaseX = BaseX;
    pActive->Lines[pActive->LinesUsed].BaseY = BaseY;
    pActive->Lines[pActive->LinesUsed].DeltaX = DeltaX;
    pActive->Lines[pActive->LinesUsed].DeltaY = DeltaY;

    if (!DoesInfiniteLineTouchScreen(BaseX, BaseY, DeltaX, DeltaY))
        return !IsPointInsideLine(BaseX, BaseY, DeltaX, DeltaY, RsGlobal.screenWidth * 0.5f,
                                  RsGlobal.screenHeight * 0.5f, 0.0f);

    pActive->LinesUsed++;
    return false;
}

bool COccluder::NearCamera()
{
    return (TheCamera.GetPosition() - CVector(GetCenterX(), GetCenterY(), GetCenterZ())).Magnitude() -
               CMaths::Max(GetLength(), GetWidth()) * 0.5f <
           250.0f;
}

bool CActiveOccluder::IsPointWithinOcclusionArea(float PointX, float PointY, float Radius)
{
    for (Int32 Line = 0; Line < LinesUsed; Line++)
    {
        if (!IsPointInsideLine(Lines[Line].BaseX, Lines[Line].BaseY, Lines[Line].DeltaX, Lines[Line].DeltaY, PointX,
                               PointY, Radius))
            return false;
    }
    return true;
}

bool CActiveOccluder::IsPointBehindOccluder(CVector Pos, float Radius)
{
    for (Int32 Face = 0; Face < FacesUsed; Face++)
    {
        float DotPrCam = DotProduct(FaceNormals[Face], TheCamera.GetPosition()) - FaceOffset[Face];
        float DotPr = DotProduct(FaceNormals[Face], Pos) - FaceOffset[Face];

        if (CMaths::Abs(DotPr) < Radius || DotPr * DotPrCam >= 0.0f)
            return false;
    }
    return true;
}

bool CEntity::IsEntityOccluded()
{
    COccVector OnScreenCoors;
    float ScaleX, ScaleY, Size;
    Int32 ActiveOcc;

    CVector Coors;
    GetBoundCentre(Coors);

    if (COcclusion::NumActiveOccluders == 0 || !CalcScreenCoors(Coors, &OnScreenCoors, &ScaleX, &ScaleY))
        return false;

    Size = CMaths::Max(ScaleX, ScaleY) * CModelInfo::GetColModel(GetModelIndex()).GetBoundRadius() * 0.9f;

    for (ActiveOcc = 0; ActiveOcc < COcclusion::NumActiveOccluders; ActiveOcc++)
    {
        if (OnScreenCoors.z - CModelInfo::GetColModel(GetModelIndex()).GetBoundRadius() >
            COcclusion::aActiveOccluders[ActiveOcc].DistToCam)
        {
            if (COcclusion::aActiveOccluders[ActiveOcc].IsPointWithinOcclusionArea(OnScreenCoors.x, OnScreenCoors.y,
                                                                                   Size) &&
                COcclusion::aActiveOccluders[ActiveOcc].IsPointBehindOccluder(
                    Coors, CModelInfo::GetColModel(GetModelIndex()).GetBoundRadius()))
                return true;

            if (COcclusion::aActiveOccluders[ActiveOcc].IsPointWithinOcclusionArea(OnScreenCoors.x, OnScreenCoors.y,
                                                                                   0.0f))
            {
                bool bVisible = false;
                COccVector OnScreenCoors;

                CVector vTest = GetMatrix() * CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin();
                if (!CalcScreenCoors(vTest, &OnScreenCoors) ||
                    !COcclusion::aActiveOccluders[ActiveOcc].IsPointWithinOcclusionArea(OnScreenCoors.x,
                                                                                        OnScreenCoors.y, 0.0f) ||
                    !COcclusion::aActiveOccluders[ActiveOcc].IsPointBehindOccluder(vTest, 0.0f))
                    bVisible = true;

                vTest = GetMatrix() * CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax();
                if (!bVisible)
                {
                    if (!CalcScreenCoors(vTest, &OnScreenCoors) ||
                        !COcclusion::aActiveOccluders[ActiveOcc].IsPointWithinOcclusionArea(OnScreenCoors.x,
                                                                                            OnScreenCoors.y, 0.0f) ||
                        !COcclusion::aActiveOccluders[ActiveOcc].IsPointBehindOccluder(vTest, 0.0f))
                        bVisible = true;
                }

                vTest = GetMatrix() * CVector(CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin().x,
                                              CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax().y,
                                              CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax().z);
                if (!bVisible)
                {
                    if (!CalcScreenCoors(vTest, &OnScreenCoors) ||
                        !COcclusion::aActiveOccluders[ActiveOcc].IsPointWithinOcclusionArea(OnScreenCoors.x,
                                                                                            OnScreenCoors.y, 0.0f) ||
                        !COcclusion::aActiveOccluders[ActiveOcc].IsPointBehindOccluder(vTest, 0.0f))
                        bVisible = true;
                }

                vTest = GetMatrix() * CVector(CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax().x,
                                              CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin().y,
                                              CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin().z);
                if (!bVisible)
                {
                    if (!CalcScreenCoors(vTest, &OnScreenCoors) ||
                        !COcclusion::aActiveOccluders[ActiveOcc].IsPointWithinOcclusionArea(OnScreenCoors.x,
                                                                                            OnScreenCoors.y, 0.0f) ||
                        !COcclusion::aActiveOccluders[ActiveOcc].IsPointBehindOccluder(vTest, 0.0f))
                        bVisible = true;
                }

                if (!bVisible)
                {
                    if ((CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax().x -
                                 CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin().x >
                             60.0f ||
                         CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax().y -
                                 CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin().y >
                             60.0f) &&
                        CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax().z -
                                CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin().z >
                            30.0f)
                    {
                        vTest = GetMatrix() * CVector(CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin().x,
                                                      CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin().y,
                                                      CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax().z);
                        if (!CalcScreenCoors(vTest, &OnScreenCoors) ||
                            !COcclusion::aActiveOccluders[ActiveOcc].IsPointWithinOcclusionArea(
                                OnScreenCoors.x, OnScreenCoors.y, 0.0f) ||
                            !COcclusion::aActiveOccluders[ActiveOcc].IsPointBehindOccluder(vTest, 0.0f))
                            bVisible = true;

                        vTest = GetMatrix() * CVector(CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax().x,
                                                      CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMin().y,
                                                      CModelInfo::GetColModel(GetModelIndex()).GetBoundBoxMax().z);
                        if (!bVisible)
                        {
                            if (!CalcScreenCoors(vTest, &OnScreenCoors) ||
                                !COcclusion::aActiveOccluders[ActiveOcc].IsPointWithinOcclusionArea(
                                    OnScreenCoors.x, OnScreenCoors.y, 0.0f) ||
                                !COcclusion::aActiveOccluders[ActiveOcc].IsPointBehindOccluder(vTest, 0.0f))
                                bVisible = true;
                        }

                        if (!bVisible)
                            return true;
                    }
                    else
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

bool COcclusion::IsPositionOccluded(CVector Pos, float Radius)
{
    COccVector OnScreenCoors;
    float ScaleX, ScaleY, Size;
    Int32 ActiveOcc;

    if (NumActiveOccluders == 0)
        return false;

    if (!CalcScreenCoors(Pos, &OnScreenCoors, &ScaleX, &ScaleY))
        return false;

    Size = CMaths::Max(ScaleX, ScaleY) * Radius;

    for (ActiveOcc = 0; ActiveOcc < NumActiveOccluders; ActiveOcc++)
    {
        if (OnScreenCoors.z - Radius > aActiveOccluders[ActiveOcc].DistToCam &&
            aActiveOccluders[ActiveOcc].IsPointWithinOcclusionArea(OnScreenCoors.x, OnScreenCoors.y, Size) &&
            aActiveOccluders[ActiveOcc].IsPointBehindOccluder(Pos, Radius))
            return true;
    }

    return false;
}
