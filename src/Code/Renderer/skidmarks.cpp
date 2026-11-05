#include "skidmarks.h"
#include "color.h"
#include "Sprite.h"
#include "../Core/Camera.h"
#include "../Core/Timer.h"
#include "../Pipes/CustomBuildingRenderer.h"
#include "../RwStuff/TxdStore.h"
#include "../../RWMBR/SDK/src/batextur.h"
#include "../../RWMBR/SDK/src/plcore/baimmedi.h"
#include "../../RWMBR/SDK/src/pipe/p2/baim3d.h"

// defined in Pad.cpp; where the original declared it is unknown
void LittleTest();

CActiveSkidmark CSkidmarks::aSkidmarks[32];

CRGBA SKID_COLOR_DEFAULT(0, 0, 0, 255);
CRGBA SKID_COLOR_SAND(69, 69, 61, 255);
CRGBA SKID_COLOR_MUD(45, 31, 4, 255);
CRGBA SKID_COLOR_BLOOD(32, 0, 0, 255);

static RwTexture *gpSkidTex;
static RwImVertexIndex SkidmarkIndexList[96];

void CSkidmarks::Init()
{
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("particle"), NULL);

    gpSkidTex = RwTextureRead("particleskid", NULL);

    CTxdStore::PopCurrentTxd();

    for (int32 i = 0; i < 32; i++)
    {
        aSkidmarks[i].Status = CActiveSkidmark::EMPTY;
        aSkidmarks[i].bUpdatedThisFrame = false;
    }

    for (int32 i = 0; i < 16; i++)
    {
        SkidmarkIndexList[i * 6 + 0] = i * 2;
        SkidmarkIndexList[i * 6 + 1] = i * 2 + 2;
        SkidmarkIndexList[i * 6 + 2] = i * 2 + 1;

        SkidmarkIndexList[i * 6 + 3] = i * 2 + 1;
        SkidmarkIndexList[i * 6 + 4] = i * 2 + 2;
        SkidmarkIndexList[i * 6 + 5] = i * 2 + 3;
    }
}

void CSkidmarks::Shutdown()
{
    RwTextureDestroy(gpSkidTex);
    gpSkidTex = NULL;
}

void CSkidmarks::Clear()
{
    for (int32 i = 0; i < 32; i++)
    {
        aSkidmarks[i].Status = CActiveSkidmark::EMPTY;
        aSkidmarks[i].bUpdatedThisFrame = false;
    }
}

void CSkidmarks::Update()
{
    for (int32 C = 0; C < 32; C++)
    {
        CActiveSkidmark *pSkidmark = &aSkidmarks[C];

        if (aSkidmarks[C].Status == CActiveSkidmark::ACTIVE)
        {
            if (!aSkidmarks[C].bUpdatedThisFrame)
            {
                aSkidmarks[C].Status = CActiveSkidmark::INACTIVE;

                if (aSkidmarks[C].NumPoints < 4)
                {
                    aSkidmarks[C].FadeOutTime = CTimer::GetTimeInMilliseconds() + 2500;
                    aSkidmarks[C].RemoveTime = CTimer::GetTimeInMilliseconds() + 5000;
                }
                else if (aSkidmarks[C].NumPoints < 9)
                {
                    aSkidmarks[C].FadeOutTime = CTimer::GetTimeInMilliseconds() + 5000;
                    aSkidmarks[C].RemoveTime = CTimer::GetTimeInMilliseconds() + 10000;
                }
                else
                {
                    aSkidmarks[C].FadeOutTime = CTimer::GetTimeInMilliseconds() + 10000;
                    aSkidmarks[C].RemoveTime = CTimer::GetTimeInMilliseconds() + 20000;
                }
            }
        }
        else if (aSkidmarks[C].Status == CActiveSkidmark::INACTIVE)
        {
            if (CTimer::GetTimeInMilliseconds() > aSkidmarks[C].RemoveTime)
            {
                aSkidmarks[C].Status = CActiveSkidmark::EMPTY;
            }
        }

        aSkidmarks[C].bUpdatedThisFrame = false;
    }
}

void CSkidmarks::Render()
{
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)TRUE);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)RwTextureGetRaster(gpSkidTex));

    for (int32 C = 0; C < 32; C++)
    {
        CActiveSkidmark *pSkidmark = &aSkidmarks[C];

        if (aSkidmarks[C].Status != CActiveSkidmark::EMPTY && aSkidmarks[C].NumPoints > 0)
        {
            CRGBA skidColor(0, 0, 0, 255);

            switch (aSkidmarks[C].Type)
            {
            case SKIDMARKTYPE_DEFAULT:
                skidColor = SKID_COLOR_DEFAULT;
                break;
            case SKIDMARKTYPE_MUDDY:
                skidColor = SKID_COLOR_MUD;
                break;
            case SKIDMARKTYPE_SANDY:
                skidColor = SKID_COLOR_SAND;
                break;
            case SKIDMARKTYPE_BLOODY:
                skidColor = SKID_COLOR_BLOOD;
                break;
            }

            float dayNightLightingMult = 1.0f - cbrGetDayNightBalanceParam();
            dayNightLightingMult = dayNightLightingMult * 0.6f + 0.4f;

            float colMult = dayNightLightingMult;

            skidColor.red = skidColor.red * colMult;
            skidColor.green = skidColor.green * colMult;
            skidColor.blue = skidColor.blue * colMult;

            Int16 OverAllI;

            if (aSkidmarks[C].Status == CActiveSkidmark::ACTIVE ||
                CTimer::GetTimeInMilliseconds() < aSkidmarks[C].FadeOutTime)
            {
                OverAllI = 255;
            }
            else
            {
                OverAllI = 255 * (aSkidmarks[C].RemoveTime - CTimer::GetTimeInMilliseconds()) /
                           (aSkidmarks[C].RemoveTime - aSkidmarks[C].FadeOutTime);
            }

            int32 numPoints = aSkidmarks[C].NumPoints;

            for (int32 Point = 0; Point <= numPoints; Point++)
            {
                Int16 Brightness = 128;

                if (Point == 0 || (Point == numPoints && aSkidmarks[C].Status == CActiveSkidmark::INACTIVE))
                    Brightness = 0;

                RwIm3DVertex *vert = &TempVertexBuffer.m_3d[Point * 2];

                RwIm3DVertexSetRGBA(vert, skidColor.red, skidColor.green, skidColor.blue, (Brightness * OverAllI) >> 8);
                RwIm3DVertexSetPos(vert, aSkidmarks[C].aPoints[Point].x + aSkidmarks[C].SidesX[Point],
                                   aSkidmarks[C].aPoints[Point].y + aSkidmarks[C].SidesY[Point],
                                   aSkidmarks[C].aPoints[Point].z + 0.1f);
                RwIm3DVertexSetU(vert, 0.0f);
                RwIm3DVertexSetV(vert, Point * 5.01f);

                RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[Point * 2 + 1], skidColor.red, skidColor.green,
                                    skidColor.blue, (Brightness * OverAllI) >> 8);
                RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[Point * 2 + 1],
                                   aSkidmarks[C].aPoints[Point].x - aSkidmarks[C].SidesX[Point],
                                   aSkidmarks[C].aPoints[Point].y - aSkidmarks[C].SidesY[Point],
                                   aSkidmarks[C].aPoints[Point].z + 0.1f);
                RwIm3DVertexSetU(&TempVertexBuffer.m_3d[Point * 2 + 1], 1.0f);
                RwIm3DVertexSetV(&TempVertexBuffer.m_3d[Point * 2 + 1], Point * 5.01f);
            }

            LittleTest();

            if (RwIm3DTransform(TempVertexBuffer.m_3d, aSkidmarks[C].NumPoints * 2 + 2, NULL, rwIM3D_VERTEXUV))
            {
                RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, SkidmarkIndexList, aSkidmarks[C].NumPoints * 6);
                RwIm3DEnd();
            }
        }
    }

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
}

void CSkidmarks::RegisterOne(UInt32 ID, const CVector &Coors, float CarFrontX, float CarFrontY, bool *pMuddy,
                             bool *pBloody, float Width)
{
    eSkidmarkType Type;

    if (*pBloody)
        Type = SKIDMARKTYPE_BLOODY;
    else if (*pMuddy)
        Type = SKIDMARKTYPE_MUDDY;
    else
        Type = SKIDMARKTYPE_DEFAULT;

    RegisterOne(ID, Coors, CarFrontX, CarFrontY, Type, pBloody, Width);
}

void CSkidmarks::RegisterOne(UInt32 ID, const CVector &Coors, float CarFrontX, float CarFrontY, eSkidmarkType Type,
                             bool *pBloody, float Width)
{
    int32 i;

    for (i = 0; i < 32; i++)
    {
        if (aSkidmarks[i].Status == CActiveSkidmark::ACTIVE && aSkidmarks[i].ID == ID)
        {
            break;
        }
    }

    if (i < 32)
    {
        if ((aSkidmarks[i].Type == SKIDMARKTYPE_BLOODY) != *pBloody)
        {
            aSkidmarks[i].Status = CActiveSkidmark::INACTIVE;
            aSkidmarks[i].FadeOutTime = CTimer::GetTimeInMilliseconds() + 10000;
            aSkidmarks[i].RemoveTime = CTimer::GetTimeInMilliseconds() + 20000;
        }
        else
        {
            aSkidmarks[i].bUpdatedThisFrame = true;

            if (CTimer::GetTimeInMilliseconds() - aSkidmarks[i].LastPointStoredTime > 100)
            {
                aSkidmarks[i].LastPointStoredTime = CTimer::GetTimeInMilliseconds();

                if (aSkidmarks[i].NumPoints < 15)
                {
                    aSkidmarks[i].NumPoints++;
                    aSkidmarks[i].aPoints[aSkidmarks[i].NumPoints] = Coors;

                    float SideX = aSkidmarks[i].aPoints[aSkidmarks[i].NumPoints].y -
                                  aSkidmarks[i].aPoints[aSkidmarks[i].NumPoints - 1].y;
                    float SideY = -aSkidmarks[i].aPoints[aSkidmarks[i].NumPoints].x +
                                  aSkidmarks[i].aPoints[aSkidmarks[i].NumPoints - 1].x;

                    float Length = CMaths::Sqrt(SideX * SideX + SideY * SideY);

                    if (Length > 0.0f)
                    {
                        SideX /= Length;
                        SideY /= Length;
                    }
                    else
                    {
                        SideX = 1.0f;
                    }

                    float FrontLength = CMaths::Sqrt(CarFrontX * CarFrontX + CarFrontY * CarFrontY);

                    if (FrontLength > 0.0f)
                    {
                        CarFrontX /= FrontLength;
                        CarFrontY /= FrontLength;
                    }
                    else
                    {
                        CarFrontX = 1.0f;
                    }

                    float Mult = 1.0f + CMaths::Abs(SideX * CarFrontX + SideY * CarFrontY);
                    SideX *= Mult;
                    SideY *= Mult;

                    SideX *= Width;
                    SideY *= Width;

                    aSkidmarks[i].SidesX[aSkidmarks[i].NumPoints] = SideX * 0.5f;
                    aSkidmarks[i].SidesY[aSkidmarks[i].NumPoints] = SideY * 0.5f;

                    if (aSkidmarks[i].NumPoints == 1)
                    {
                        aSkidmarks[i].SidesX[0] = aSkidmarks[i].SidesX[1];
                        aSkidmarks[i].SidesY[0] = aSkidmarks[i].SidesY[1];
                    }

                    if (aSkidmarks[i].NumPoints > 8)
                        *pBloody = false;
                }
                else
                {
                    aSkidmarks[i].Status = CActiveSkidmark::INACTIVE;
                    aSkidmarks[i].LastPointStoredTime = CTimer::GetTimeInMilliseconds();
                    aSkidmarks[i].FadeOutTime = CTimer::GetTimeInMilliseconds() + 10000;
                    aSkidmarks[i].RemoveTime = CTimer::GetTimeInMilliseconds() + 20000;
                    *pBloody = false;
                }
            }
            else
            {
                aSkidmarks[i].aPoints[aSkidmarks[i].NumPoints] = Coors;
            }
        }
    }
    else
    {
        for (i = 0; i < 32; i++)
        {
            if (aSkidmarks[i].Status == CActiveSkidmark::EMPTY)
                break;
        }

        if (i >= 32)
        {
            int32 oldest = -1;
            UInt32 oldestTime = 0xFFFFFFFF;

            for (int32 j = 0; j < 32; j++)
            {
                if (!aSkidmarks[j].bUpdatedThisFrame)
                {
                    if (aSkidmarks[j].LastPointStoredTime < oldestTime)
                    {
                        CVector centre =
                            (aSkidmarks[j].aPoints[0] + aSkidmarks[j].aPoints[aSkidmarks[j].NumPoints]) * 0.5f;

                        if (!TheCamera.IsSphereVisible(centre, (aSkidmarks[j].aPoints[0] - centre).Magnitude()))
                        {
                            oldestTime = aSkidmarks[j].LastPointStoredTime;
                            oldest = j;
                        }
                    }
                }
            }

            if (oldest > -1)
                i = oldest;
        }

        if (i < 32)
        {
            aSkidmarks[i].Status = CActiveSkidmark::ACTIVE;
            aSkidmarks[i].ID = ID;
            aSkidmarks[i].aPoints[0] = Coors;
            aSkidmarks[i].SidesX[0] = 0.0f;
            aSkidmarks[i].SidesY[0] = 0.0f;
            aSkidmarks[i].bUpdatedThisFrame = true;
            aSkidmarks[i].NumPoints = 0;
            aSkidmarks[i].LastPointStoredTime = CTimer::GetTimeInMilliseconds() - 1000;

            if (*pBloody)
                aSkidmarks[i].Type = SKIDMARKTYPE_BLOODY;
            else
                aSkidmarks[i].Type = Type;
        }
        else
        {
            *pBloody = false;
        }
    }
}
