// Draft. Not written yet: FixVertexOnToLine, TestLineAgainstWater, RenderWater, FindNearestWaterAndItsFlow,
// RenderBoatWakes, RenderWakeSegment, RenderWaterFog, SplitWaterTriangleAlongXLine/YLine, RenderFlatWaterRectangle
// and the four _OneLayer renderers.
// Written but not matching:
// - RenderHighDetailWaterTriangle/Rectangle: the original passes nothing for PolysNeeded and VerticesNeeded, so their
//   _OneLayer callees don't read them; they should match once those are drafted here
//   (docs/symptoms/argument-left-unset-at-a-call.md). SetUpWaterFog likewise needs RenderWaterFog, the only reader of
//   gbPlayerIsInsideWaterFog, or its stores are dropped.
// - WaterLevelInitialise (register allocation of the CRenPar flow conversions), AddWaveToResult(float, ...),
//   RenderWaterTriangle/Rectangle, RenderFlatWaterTriangle: register allocation and block layout.
// - CreateBeachToy: the first early return is placed inline; the original shares the NULL return.
// - ChangeWaterConfiguration: its tail call to WaterLevelInitialise in the same section isn't relocated in our object
//   (funcdiff only; it may well be right).
#include "WaterLevel.h"
#include "../Collision/ColPoint.h"
#include "../Core/Camera.h"
#include "../Core/FileLoader.h"
#include "../Core/Game.h"
#include "../Core/General.h"
#include "../Core/ModelIndices.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/fileMgr.h"
#include "../Core/player.h"
#include "../Maths/Maths.h"
#include "../Maths/Vector.h"
#include "../Maths/matrix.h"
#include "../Objects/Object.h"
#include "../Renderer/Sprite.h"
#include "../Renderer/color.h"
#include "../Renderer/weather.h"
#include "../Renderer/worldscan.h"
#include "../RwStuff/TxdStore.h"
#include "../RwStuff/setup.h"
#include "../../RWMBR/SDK/src/bacamera.h"
#include "../../RWMBR/SDK/src/baframe.h"
#include "../../RWMBR/SDK/src/batextur.h"
#include "../../RWMBR/SDK/src/pipe/p2/baim3d.h"
#include "../../RWMBR/SDK/src/plcore/baimmedi.h"
#include "../../RWMBR/SDK/src/plcore/bavector.h"
#include <stdio.h>
#include <string.h>

Int32 CWaterLevel::m_nNumOfWaterTriangles;
Int32 CWaterLevel::m_nNumOfWaterQuads;
CWaterTriangle CWaterLevel::m_aTriangles[6];
CWaterQuad CWaterLevel::m_aQuads[301];
Int32 CWaterLevel::m_nNumOfWaterVertices;
CWaterVertex CWaterLevel::m_aVertices[1021];
UInt16 CWaterLevel::m_QuadsAndTrianglesInEachBlock[12][12];
UInt16 CWaterLevel::m_QuadsAndTrianglesList[700];
Int32 CWaterLevel::m_ElementsOnQuadsAndTrianglesList;
Int32 CWaterLevel::m_NumBlocksOutsideWorldToBeRendered;
Int16 CWaterLevel::m_BlocksToBeRenderedOutsideWorldX[70];
Int16 CWaterLevel::m_BlocksToBeRenderedOutsideWorldY[70];
float CWaterLevel::m_CurrentFlowX;
float CWaterLevel::m_CurrentFlowY;
float CWaterLevel::m_CurrentDesiredFlowX;
float CWaterLevel::m_CurrentDesiredFlowY;
Int32 CWaterLevel::m_nWaterConfiguration;
UInt32 CWaterLevel::m_nWaterTimeOffset;
bool CWaterLevel::m_bWaterFog = true;
bool CWaterLevel::m_bWaterFogScript = true;
Int32 CWaterLevel::m_WaterFogHourOfDayStart = 4;
Int32 CWaterLevel::m_WaterFogHourOfDayEnd = 9;
Int32 CWaterLevel::m_WaterFogDensity = 26;
float CWaterLevel::m_fWaterFogHeight = 12.0f;
CRGBA CWaterLevel::m_WaterFogCol(255, 255, 255, 5);
CRGBA CWaterLevel::m_WaterFogInsideCol(255, 255, 255, 40);
float CWaterLevel::m_fWaterFogInsideFadeSpeed = 0.04f;
CWaterLevel::waterFog CWaterLevel::ms_WaterFog;

extern "C"
{
    int32 DETAILEDWATERDIST = 48;
    CVector VecForWaterNormalCalculation;
    bool bSplitBigPolys = true;
    RwTexture *gpWaterTex;
    RwTexture *gpSeaBedTex;
    RwTexture *gpWaterWakeTex;
}

// defined in Pad.cpp; where the original declared it is unknown
void LittleTest();
// defined in EmuCustomShader.cpp
void emu_SetWater(unsigned char enabled);
void emu_SetWaterTime(float val);

extern "C"
{
    Int32 CameraRangeMinX;
    Int32 CameraRangeMaxX;
    Int32 CameraRangeMinY;
    Int32 CameraRangeMaxY;
}

void CWaterLevel::WaterLevelInitialise()
{
    u_native FileID;
    CVector ScanStart;

    m_nNumOfWaterTriangles = 0;
    m_nNumOfWaterQuads = 0;
    m_nNumOfWaterVertices = 0;
    m_ElementsOnQuadsAndTrianglesList = 0;

    for (Int32 C1 = 0; C1 < 12; C1++)
    {
        for (Int32 C2 = 0; C2 < 12; C2++)
        {
            m_QuadsAndTrianglesInEachBlock[C1][C2] = 0;
        }
    }

    char FileName[32];

    switch (m_nWaterConfiguration)
    {
    case 0:
        strcpy(FileName, "DATA\\water.dat");
        break;
    case 1:
        strcpy(FileName, "DATA\\water1.dat");
        break;
    }

    FileID = CFileMgr::OpenFile(FileName, "rb");

    m_nNumOfWaterTriangles = 0;
    m_nNumOfWaterQuads = 0;
    m_nNumOfWaterVertices = 0;

    bool bAlreadyProcessed = false;
    char *pLine;
    while ((pLine = CFileLoader::LoadLine(FileID)))
    {
        if (*pLine != ';' && *pLine != '\0' && *pLine != '*' && *pLine != 'p')
        {
            float X1, Y1, X2, Y2, X3, Y3, X4, Y4;
            float Z1, Z2, Z3, Z4, Big1, Big2, Big3, Big4, Small1, Small2, Small3, Small4;
            float flowX1, flowX2, flowX3, flowX4, flowY1, flowY2, flowY3, flowY4;
            Int32 Flags = 1;

            if (sscanf(pLine, "%f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %d",
                       &X1, &Y1, &Z1, &flowX1, &flowY1, &Big1, &Small1, &X2, &Y2, &Z2, &flowX2, &flowY2, &Big2, &Small2,
                       &X3, &Y3, &Z3, &flowX3, &flowY3, &Big3, &Small3, &X4, &Y4, &Z4, &flowX4, &flowY4, &Big4, &Small4,
                       &Flags) == 29 ||
                sscanf(pLine, "%f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f",
                       &X1, &Y1, &Z1, &flowX1, &flowY1, &Big1, &Small1, &X2, &Y2, &Z2, &flowX2, &flowY2, &Big2, &Small2,
                       &X3, &Y3, &Z3, &flowX3, &flowY3, &Big3, &Small3, &X4, &Y4, &Z4, &flowX4, &flowY4, &Big4,
                       &Small4) == 28)
            {
                AddWaterLevelQuad((Int32)X1, (Int32)Y1, CRenPar(Z1, Big1, Small1, flowX1, flowY1), (Int32)X2, (Int32)Y2,
                                  CRenPar(Z2, Big2, Small2, flowX2, flowY2), (Int32)X3, (Int32)Y3,
                                  CRenPar(Z3, Big3, Small3, flowX3, flowY3), (Int32)X4, (Int32)Y4,
                                  CRenPar(Z4, Big4, Small4, flowX4, flowY4), Flags);
            }
            else
            {
                Int32 Test = sscanf(pLine, "%f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %d", &X1,
                                    &Y1, &Z1, &flowX1, &flowY1, &Big1, &Small1, &X2, &Y2, &Z2, &flowX2, &flowY2, &Big2,
                                    &Small2, &X3, &Y3, &Z3, &flowX3, &flowY3, &Big3, &Small3, &Flags);

                AddWaterLevelTriangle((Int32)X1, (Int32)Y1, CRenPar(Z1, Big1, Small1, flowX1, flowY1), (Int32)X2,
                                      (Int32)Y2, CRenPar(Z2, Big2, Small2, flowX2, flowY2), (Int32)X3, (Int32)Y3,
                                      CRenPar(Z3, Big3, Small3, flowX3, flowY3), Flags);
            }
        }
    }
    CFileMgr::CloseFile(FileID);

    FillQuadsAndTrianglesList();

    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("particle"), NULL);

    if (!gpWaterTex)
    {
        gpWaterTex = RwTextureRead("waterclear256", NULL);
    }

    if (!gpSeaBedTex)
    {
        gpSeaBedTex = RwTextureRead("seabd32", NULL);
    }

    if (!gpWaterWakeTex)
    {
        gpWaterWakeTex = RwTextureRead("waterwake", NULL);
    }

    CTxdStore::PopCurrentTxd();
}

void CWaterLevel::FillQuadsAndTrianglesList()
{
    float CoorsXMin, CoorsXMax, CoorsYMin, CoorsYMax;

    for (Int32 BlockX = 0; BlockX < 12; BlockX++)
    {
        for (Int32 BlockY = 0; BlockY < 12; BlockY++)
        {
            CoorsXMin = BlockX * 500 + -3000.0f;
            CoorsXMax = CoorsXMin + 500.0f;
            CoorsYMin = BlockY * 500 + -3000.0f;
            CoorsYMax = CoorsYMin + 500.0f;

            for (Int32 Quad = 0; Quad < m_nNumOfWaterQuads; Quad++)
            {
                if (CoorsXMin < m_aVertices[m_aQuads[Quad].Index2].m_X &&
                    CoorsXMax > m_aVertices[m_aQuads[Quad].Index1].m_X &&
                    CoorsYMin < m_aVertices[m_aQuads[Quad].Index3].m_Y &&
                    CoorsYMax > m_aVertices[m_aQuads[Quad].Index1].m_Y)
                {
                    AddToQuadsAndTrianglesList(BlockX, BlockY, Quad, 1);
                }
            }

            for (Int32 Tri = 0; Tri < m_nNumOfWaterTriangles; Tri++)
            {
                float MinX = m_aVertices[m_aTriangles[Tri].Index1].m_X;
                float MaxX = m_aVertices[m_aTriangles[Tri].Index2].m_X;
                float MinY = m_aVertices[m_aTriangles[Tri].Index1].m_Y < m_aVertices[m_aTriangles[Tri].Index3].m_Y
                                 ? m_aVertices[m_aTriangles[Tri].Index1].m_Y
                                 : m_aVertices[m_aTriangles[Tri].Index3].m_Y;
                float MaxY = m_aVertices[m_aTriangles[Tri].Index1].m_Y > m_aVertices[m_aTriangles[Tri].Index3].m_Y
                                 ? m_aVertices[m_aTriangles[Tri].Index1].m_Y
                                 : m_aVertices[m_aTriangles[Tri].Index3].m_Y;

                if (CoorsXMin < MaxX && CoorsXMax > MinX && CoorsYMin < MaxY && CoorsYMax > MinY)
                {
                    AddToQuadsAndTrianglesList(BlockX, BlockY, Tri, 2);
                }
            }
        }
    }
}

void CWaterLevel::AddToQuadsAndTrianglesList(Int32 BlockX, Int32 BlockY, Int32 Element, UInt32 Type)
{
    if ((m_QuadsAndTrianglesInEachBlock[BlockX][BlockY] >> 14) == 0)
    {
        m_QuadsAndTrianglesInEachBlock[BlockX][BlockY] = Element | (Type << 14);
    }
    else if ((m_QuadsAndTrianglesInEachBlock[BlockX][BlockY] >> 14) == 1 ||
             (m_QuadsAndTrianglesInEachBlock[BlockX][BlockY] >> 14) == 2)
    {
        m_QuadsAndTrianglesList[m_ElementsOnQuadsAndTrianglesList] = m_QuadsAndTrianglesInEachBlock[BlockX][BlockY];
        m_QuadsAndTrianglesList[m_ElementsOnQuadsAndTrianglesList + 1] = Element | (Type << 14);
        m_QuadsAndTrianglesList[m_ElementsOnQuadsAndTrianglesList + 2] = 0;
        m_QuadsAndTrianglesInEachBlock[BlockX][BlockY] = m_ElementsOnQuadsAndTrianglesList | (3 << 14);
        m_ElementsOnQuadsAndTrianglesList += 3;
    }
    else
    {
        m_QuadsAndTrianglesList[m_ElementsOnQuadsAndTrianglesList - 1] = Element | (Type << 14);
        m_QuadsAndTrianglesList[m_ElementsOnQuadsAndTrianglesList] = 0;
        m_ElementsOnQuadsAndTrianglesList++;
    }
}

void CWaterLevel::MarkQuadsAndPolysToBeRendered(Int32 BlockX, Int32 BlockY, bool bInInterior)
{
    UInt16 Value = m_QuadsAndTrianglesInEachBlock[BlockX][BlockY];
    Int32 Index;
    bool bWaterInInterior;

    switch (Value >> 14)
    {
    case 1:
        Index = Value & 0x3fff;
        if (!m_aQuads[Index].bInvisible)
        {
            bWaterInInterior = m_aVertices[m_aQuads[Index].Index1].m_P.m_Z > 950.0f;
            if (bWaterInInterior == bInInterior)
            {
                m_aQuads[Index].bToBeRendered = true;
            }
        }
        break;
    case 2:
        Index = Value & 0x3fff;
        if (!m_aTriangles[Index].bInvisible)
        {
            bWaterInInterior = m_aVertices[m_aTriangles[Index].Index1].m_P.m_Z > 950.0f;
            if (bWaterInInterior == bInInterior)
            {
                m_aTriangles[Index].bToBeRendered = true;
            }
        }
        break;
    case 3:
        Index = Value & 0x3fff;
        while (m_QuadsAndTrianglesList[Index] >> 14)
        {
            Value = m_QuadsAndTrianglesList[Index];
            switch (Value >> 14)
            {
            case 1:
                if (!m_aQuads[Value & 0x3fff].bInvisible)
                {
                    bWaterInInterior = m_aVertices[m_aQuads[Value & 0x3fff].Index1].m_P.m_Z > 950.0f;
                    if (bWaterInInterior == bInInterior)
                    {
                        m_aQuads[Value & 0x3fff].bToBeRendered = true;
                    }
                }
                break;
            case 2:
                if (!m_aTriangles[Value & 0x3fff].bInvisible)
                {
                    bWaterInInterior = m_aVertices[m_aTriangles[Value & 0x3fff].Index1].m_P.m_Z > 950.0f;
                    if (bWaterInInterior == bInInterior)
                    {
                        m_aTriangles[Value & 0x3fff].bToBeRendered = true;
                    }
                }
                break;
            }
            Index++;
        }
        break;
    }
}

void CWaterLevel::Shutdown()
{
    if (gpWaterTex)
    {
        RwTextureDestroy(gpWaterTex);
        gpWaterTex = NULL;
    }

    if (gpSeaBedTex)
    {
        RwTextureDestroy(gpSeaBedTex);
        gpSeaBedTex = NULL;
    }

    if (gpWaterWakeTex)
    {
        RwTextureDestroy(gpWaterWakeTex);
        gpWaterWakeTex = NULL;
    }
}

void CWaterLevel::AddWaterLevelTriangle(Int32 X1, Int32 Y1, CRenPar P1, Int32 X2, Int32 Y2, CRenPar P2, Int32 X3,
                                        Int32 Y3, CRenPar P3, UInt32 Flags)
{
    if (X1 == X2 && X1 == X3)
        return;
    if (Y1 == Y2 && Y1 == Y3)
        return;

    Int32 Vtx1 = AddWaterLevelVertex(X1, Y1, P1);
    Int32 Vtx2 = AddWaterLevelVertex(X2, Y2, P2);
    Int32 Vtx3 = AddWaterLevelVertex(X3, Y3, P3);

    Int32 FirstIndex, SecondIndex, ThirdIndex;

    if (m_aVertices[Vtx1].m_Y == m_aVertices[Vtx2].m_Y)
    {
        ThirdIndex = Vtx3;
        if (m_aVertices[Vtx1].m_X < m_aVertices[Vtx2].m_X)
        {
            FirstIndex = Vtx1;
            SecondIndex = Vtx2;
        }
        else
        {
            FirstIndex = Vtx2;
            SecondIndex = Vtx1;
        }
    }
    else if (m_aVertices[Vtx1].m_Y == m_aVertices[Vtx3].m_Y)
    {
        ThirdIndex = Vtx2;
        if (m_aVertices[Vtx1].m_X < m_aVertices[Vtx3].m_X)
        {
            FirstIndex = Vtx1;
            SecondIndex = Vtx3;
        }
        else
        {
            FirstIndex = Vtx3;
            SecondIndex = Vtx1;
        }
    }
    else
    {
        ThirdIndex = Vtx1;
        if (m_aVertices[Vtx2].m_X < m_aVertices[Vtx3].m_X)
        {
            FirstIndex = Vtx2;
            SecondIndex = Vtx3;
        }
        else
        {
            FirstIndex = Vtx3;
            SecondIndex = Vtx2;
        }
    }

    m_aTriangles[m_nNumOfWaterTriangles].Index1 = FirstIndex;
    m_aTriangles[m_nNumOfWaterTriangles].Index2 = SecondIndex;
    m_aTriangles[m_nNumOfWaterTriangles].Index3 = ThirdIndex;
    m_aTriangles[m_nNumOfWaterTriangles].bToBeRendered = false;
    if (Flags & 1)
    {
        m_aTriangles[m_nNumOfWaterTriangles].bInvisible = false;
    }
    else
    {
        m_aTriangles[m_nNumOfWaterTriangles].bInvisible = true;
    }
    if (Flags & 2)
    {
        m_aTriangles[m_nNumOfWaterTriangles].bLimitedDepth = true;
    }
    else
    {
        m_aTriangles[m_nNumOfWaterTriangles].bLimitedDepth = false;
    }
    m_nNumOfWaterTriangles++;
}

void CWaterLevel::AddWaterLevelQuad(Int32 X1, Int32 Y1, CRenPar P1, Int32 X2, Int32 Y2, CRenPar P2, Int32 X3, Int32 Y3,
                                    CRenPar P3, Int32 X4, Int32 Y4, CRenPar P4, UInt32 Flags)
{
    if (X1 == X2 && X1 == X3 && X1 == X4)
        return;
    if (Y1 == Y2 && Y1 == Y3 && Y1 == Y4)
        return;

    Int32 Vtces[4];
    Vtces[0] = AddWaterLevelVertex(X1, Y1, P1);
    Vtces[1] = AddWaterLevelVertex(X2, Y2, P2);
    Vtces[2] = AddWaterLevelVertex(X3, Y3, P3);
    Vtces[3] = AddWaterLevelVertex(X4, Y4, P4);

    Int32 Indices[4], OfMin, OfMax;

#define VY(n) m_aVertices[Vtces[n]].m_Y
    Int16 MinY = (VY(0) < VY(1) ? VY(0) : VY(1)) < (VY(2) < VY(3) ? VY(2) : VY(3)) ? (VY(0) < VY(1) ? VY(0) : VY(1))
                                                                                   : (VY(2) < VY(3) ? VY(2) : VY(3));
    OfMin = 0;
    OfMax = 0;

    for (Int32 C = 0; C < 4; C++)
    {
        if (m_aVertices[Vtces[C]].m_Y == MinY)
        {
            Indices[OfMin] = Vtces[C];
            OfMin++;
        }
        else
        {
            Indices[OfMax + 2] = Vtces[C];
            OfMax++;
        }
    }

    if (m_aVertices[Indices[0]].m_X > m_aVertices[Indices[1]].m_X)
    {
        Int16 Temp = Indices[0];
        Indices[0] = Indices[1];
        Indices[1] = Temp;
    }
    if (m_aVertices[Indices[2]].m_X > m_aVertices[Indices[3]].m_X)
    {
        Int16 Temp = Indices[2];
        Indices[2] = Indices[3];
        Indices[3] = Temp;
    }

    m_aQuads[m_nNumOfWaterQuads].Index1 = Indices[0];
    m_aQuads[m_nNumOfWaterQuads].Index2 = Indices[1];
    m_aQuads[m_nNumOfWaterQuads].Index3 = Indices[2];
    m_aQuads[m_nNumOfWaterQuads].Index4 = Indices[3];
    m_aQuads[m_nNumOfWaterQuads].bToBeRendered = false;
    if (Flags & 1)
    {
        m_aQuads[m_nNumOfWaterQuads].bInvisible = false;
    }
    else
    {
        m_aQuads[m_nNumOfWaterQuads].bInvisible = true;
    }
    if (Flags & 2)
    {
        m_aQuads[m_nNumOfWaterQuads].bLimitedDepth = true;
    }
    else
    {
        m_aQuads[m_nNumOfWaterQuads].bLimitedDepth = false;
    }
    m_nNumOfWaterQuads++;
}

Int32 CWaterLevel::AddWaterLevelVertex(Int32 X, Int32 Y, CRenPar P)
{
    if (X <= -3000)
    {
        X = -3000;
        P.SetOutSideWorldValues();
    }
    if (X >= 3000)
    {
        X = 3000;
        P.SetOutSideWorldValues();
    }
    if (Y <= -3000)
    {
        Y = -3000;
        P.SetOutSideWorldValues();
    }
    if (Y >= 3000)
    {
        Y = 3000;
        P.SetOutSideWorldValues();
    }

    for (Int32 C = 0; C < m_nNumOfWaterVertices; C++)
    {
        if (m_aVertices[C].m_X == X && m_aVertices[C].m_Y == Y && m_aVertices[C].m_P.m_Z == P.m_Z)
        {
            return C;
        }
    }

    m_aVertices[m_nNumOfWaterVertices].m_X = X;
    m_aVertices[m_nNumOfWaterVertices].m_Y = Y;
    m_aVertices[m_nNumOfWaterVertices].m_P = P;
    m_nNumOfWaterVertices++;

    return m_nNumOfWaterVertices - 1;
}

void CWaterLevel::AddWaveToResult(float x, float y, float *pWaterZ, float BigWavesAmpl, float SmallWavesAmpl,
                                  CVector *pNormal)
{
    float Val1 = 0.0f, Val2 = 0.0f, Val3 = 0.0f;

    float AlongX = x * 0.5f - CMaths::Floor(x * 0.5f);
    float AlongY = y * 0.5f - CMaths::Floor(y * 0.5f);

    Int32 BaseX = CMaths::Floor(x * 0.5f) * 2.0f;
    Int32 BaseY = CMaths::Floor(y * 0.5f) * 2.0f;

    if (pNormal)
    {
        if (AlongX + AlongY < 1.0f)
        {
            CalculateWavesOnlyForCoordinate(BaseX, BaseY, BigWavesAmpl, SmallWavesAmpl, &Val1);
            CalculateWavesOnlyForCoordinate(BaseX + 2, BaseY, BigWavesAmpl, SmallWavesAmpl, &Val2);
            CalculateWavesOnlyForCoordinate(BaseX, BaseY + 2, BigWavesAmpl, SmallWavesAmpl, &Val3);
            *pWaterZ += Val1 + AlongX * (Val2 - Val1) + AlongY * (Val3 - Val1);
        }
        else
        {
            CalculateWavesOnlyForCoordinate(BaseX + 2, BaseY + 2, BigWavesAmpl, SmallWavesAmpl, &Val1);
            CalculateWavesOnlyForCoordinate(BaseX, BaseY + 2, BigWavesAmpl, SmallWavesAmpl, &Val2);
            CalculateWavesOnlyForCoordinate(BaseX + 2, BaseY, BigWavesAmpl, SmallWavesAmpl, &Val3);
            *pWaterZ += Val1 + (1.0f - AlongX) * (Val2 - Val1) + (1.0f - AlongY) * (Val3 - Val1);
        }
        *pNormal = CrossProduct(CVector(-2.0f, 0.0f, Val2 - Val1), CVector(0.0f, -2.0f, Val3 - Val1));
        pNormal->Normalise();
    }
    else
    {
        if (AlongX + AlongY < 1.0f)
        {
            CalculateWavesOnlyForCoordinate(BaseX, BaseY, BigWavesAmpl, SmallWavesAmpl, &Val1);
            CalculateWavesOnlyForCoordinate(BaseX + 2, BaseY, BigWavesAmpl, SmallWavesAmpl, &Val2);
            CalculateWavesOnlyForCoordinate(BaseX, BaseY + 2, BigWavesAmpl, SmallWavesAmpl, &Val3);
            *pWaterZ += Val1 + AlongX * (Val2 - Val1) + AlongY * (Val3 - Val1);
        }
        else
        {
            CalculateWavesOnlyForCoordinate(BaseX + 2, BaseY + 2, BigWavesAmpl, SmallWavesAmpl, &Val1);
            CalculateWavesOnlyForCoordinate(BaseX, BaseY + 2, BigWavesAmpl, SmallWavesAmpl, &Val2);
            CalculateWavesOnlyForCoordinate(BaseX + 2, BaseY, BigWavesAmpl, SmallWavesAmpl, &Val3);
            *pWaterZ += Val1 + (1.0f - AlongX) * (Val2 - Val1) + (1.0f - AlongY) * (Val3 - Val1);
        }
    }
}

void CWaterLevel::AddWaveToResult(Int32 x, Int32 y, float *pWaterZ, float BigWavesAmpl, float SmallWavesAmpl)
{
    CalculateWavesOnlyForCoordinate(x, y, BigWavesAmpl, SmallWavesAmpl, pWaterZ);
}

bool CWaterLevel::GetWaterLevel(float x, float y, float z, float *pWaterZ, bool bForceResult, CVector *pNormal)
{
    float BigWavesAmpl, SmallWavesAmpl;

    if (!GetWaterLevelNoWaves(x, y, z, pWaterZ, &BigWavesAmpl, &SmallWavesAmpl))
    {
        return false;
    }

    if (!bForceResult && *pWaterZ - z > 3.0f)
    {
        *pWaterZ = 0.0f;
        return false;
    }

    AddWaveToResult(x, y, pWaterZ, BigWavesAmpl, SmallWavesAmpl, pNormal);
    return true;
}

bool CWaterLevel::GetWaterLevelNoWaves(float x, float y, float z, float *pWaterZ, float *pBigWaves, float *pSmallWaves)
{
    Int32 BlockX = CMaths::Floor(x / 500.0f + 6.0f);
    Int32 BlockY = CMaths::Floor(y / 500.0f + 6.0f);

    if (BlockX < 0 || BlockX >= 12 || BlockY < 0 || BlockY >= 12)
    {
        *pWaterZ = 0.0f;
        if (pBigWaves)
            *pBigWaves = 1.0f;
        if (pSmallWaves)
            *pSmallWaves = 0.0f;
        return true;
    }

    UInt16 Value = m_QuadsAndTrianglesInEachBlock[BlockX][BlockY];
    Int32 Index;

    switch (Value >> 14)
    {
    case 1:
        return TestQuadToGetWaterLevel(&m_aQuads[Value & 0x3fff], x, y, z, pWaterZ, pBigWaves, pSmallWaves);
    case 2:
        return TestTriangleToGetWaterLevel(&m_aTriangles[Value & 0x3fff], x, y, z, pWaterZ, pBigWaves, pSmallWaves);
    case 3:
        Index = Value & 0x3fff;
        while (m_QuadsAndTrianglesList[Index] >> 14)
        {
            Value = m_QuadsAndTrianglesList[Index];
            switch (Value >> 14)
            {
            case 1:
                if (TestQuadToGetWaterLevel(&m_aQuads[Value & 0x3fff], x, y, z, pWaterZ, pBigWaves, pSmallWaves))
                    return true;
                break;
            case 2:
                if (TestTriangleToGetWaterLevel(&m_aTriangles[Value & 0x3fff], x, y, z, pWaterZ, pBigWaves,
                                                pSmallWaves))
                    return true;
                break;
            }
            Index++;
        }
        break;
    }

    return false;
}

bool CWaterLevel::TestQuadToGetWaterLevel(CWaterQuad *pQuad, float x, float y, float z, float *pWaterZ,
                                          float *pBigWaves, float *pSmallWaves)
{
    if (x >= m_aVertices[pQuad->Index1].m_X && x <= m_aVertices[pQuad->Index2].m_X &&
        y >= m_aVertices[pQuad->Index1].m_Y && y <= m_aVertices[pQuad->Index3].m_Y)
    {
        float AlongX =
            (x - m_aVertices[pQuad->Index1].m_X) / (m_aVertices[pQuad->Index2].m_X - m_aVertices[pQuad->Index1].m_X);
        float AlongY =
            (y - m_aVertices[pQuad->Index1].m_Y) / (m_aVertices[pQuad->Index3].m_Y - m_aVertices[pQuad->Index1].m_Y);

        if (AlongX + AlongY > 1.0f)
        {
            *pWaterZ = m_aVertices[pQuad->Index4].m_P.m_Z +
                       (1.0f - AlongX) * (m_aVertices[pQuad->Index3].m_P.m_Z - m_aVertices[pQuad->Index4].m_P.m_Z) +
                       (1.0f - AlongY) * (m_aVertices[pQuad->Index2].m_P.m_Z - m_aVertices[pQuad->Index4].m_P.m_Z);

            if (pBigWaves)
            {
                *pBigWaves =
                    m_aVertices[pQuad->Index4].m_P.GetBigWaves() +
                    (1.0f - AlongX) *
                        (m_aVertices[pQuad->Index3].m_P.GetBigWaves() - m_aVertices[pQuad->Index4].m_P.GetBigWaves()) +
                    (1.0f - AlongY) *
                        (m_aVertices[pQuad->Index2].m_P.GetBigWaves() - m_aVertices[pQuad->Index4].m_P.GetBigWaves());
                *pSmallWaves = m_aVertices[pQuad->Index4].m_P.GetSmallWaves() +
                               (1.0f - AlongX) * (m_aVertices[pQuad->Index3].m_P.GetSmallWaves() -
                                                  m_aVertices[pQuad->Index4].m_P.GetSmallWaves()) +
                               (1.0f - AlongY) * (m_aVertices[pQuad->Index2].m_P.GetSmallWaves() -
                                                  m_aVertices[pQuad->Index4].m_P.GetSmallWaves());

                if (*pWaterZ - 6.0f > z && pQuad->bLimitedDepth)
                    return false;
                if (*pWaterZ + 20.0f < z)
                    return false;
            }
        }
        else
        {
            *pWaterZ = m_aVertices[pQuad->Index1].m_P.m_Z +
                       AlongX * (m_aVertices[pQuad->Index2].m_P.m_Z - m_aVertices[pQuad->Index1].m_P.m_Z) +
                       AlongY * (m_aVertices[pQuad->Index3].m_P.m_Z - m_aVertices[pQuad->Index1].m_P.m_Z);

            if (pBigWaves)
            {
                *pBigWaves =
                    m_aVertices[pQuad->Index1].m_P.GetBigWaves() +
                    AlongX *
                        (m_aVertices[pQuad->Index2].m_P.GetBigWaves() - m_aVertices[pQuad->Index1].m_P.GetBigWaves()) +
                    AlongY *
                        (m_aVertices[pQuad->Index3].m_P.GetBigWaves() - m_aVertices[pQuad->Index1].m_P.GetBigWaves());
                *pSmallWaves = m_aVertices[pQuad->Index1].m_P.GetSmallWaves() +
                               AlongX * (m_aVertices[pQuad->Index2].m_P.GetSmallWaves() -
                                         m_aVertices[pQuad->Index1].m_P.GetSmallWaves()) +
                               AlongY * (m_aVertices[pQuad->Index3].m_P.GetSmallWaves() -
                                         m_aVertices[pQuad->Index1].m_P.GetSmallWaves());

                if (*pWaterZ - 6.0f > z && pQuad->bLimitedDepth)
                    return false;
                if (*pWaterZ + 20.0f < z)
                    return false;
            }
        }
        return true;
    }

    return false;
}

bool CWaterLevel::TestTriangleToGetWaterLevel(CWaterTriangle *pTriangle, float x, float y, float z, float *pWaterZ,
                                              float *pBigWaves, float *pSmallWaves)
{
    float MinY, MaxY;

    if (x >= m_aVertices[pTriangle->Index1].m_X && x <= m_aVertices[pTriangle->Index2].m_X)
    {
        if (m_aVertices[pTriangle->Index1].m_Y < m_aVertices[pTriangle->Index3].m_Y)
        {
            MinY = m_aVertices[pTriangle->Index1].m_Y;
            MaxY = m_aVertices[pTriangle->Index3].m_Y;
        }
        else
        {
            MinY = m_aVertices[pTriangle->Index3].m_Y;
            MaxY = m_aVertices[pTriangle->Index1].m_Y;
        }

        if (y >= MinY && y <= MaxY)
        {
            float AlongX = (x - m_aVertices[pTriangle->Index1].m_X) /
                           (m_aVertices[pTriangle->Index2].m_X - m_aVertices[pTriangle->Index1].m_X);
            float AlongY = (y - m_aVertices[pTriangle->Index1].m_Y) /
                           (m_aVertices[pTriangle->Index3].m_Y - m_aVertices[pTriangle->Index1].m_Y);

            if (m_aVertices[pTriangle->Index1].m_X == m_aVertices[pTriangle->Index3].m_X)
            {
                if (AlongX + AlongY > 1.0f)
                    return false;

                *pWaterZ = m_aVertices[pTriangle->Index1].m_P.m_Z +
                           AlongX * (m_aVertices[pTriangle->Index2].m_P.m_Z - m_aVertices[pTriangle->Index1].m_P.m_Z) +
                           AlongY * (m_aVertices[pTriangle->Index3].m_P.m_Z - m_aVertices[pTriangle->Index1].m_P.m_Z);

                if (pBigWaves)
                {
                    *pBigWaves = m_aVertices[pTriangle->Index1].m_P.GetBigWaves() +
                                 AlongX * (m_aVertices[pTriangle->Index2].m_P.GetBigWaves() -
                                           m_aVertices[pTriangle->Index1].m_P.GetBigWaves()) +
                                 AlongY * (m_aVertices[pTriangle->Index3].m_P.GetBigWaves() -
                                           m_aVertices[pTriangle->Index1].m_P.GetBigWaves());
                    *pSmallWaves = m_aVertices[pTriangle->Index1].m_P.GetSmallWaves() +
                                   AlongX * (m_aVertices[pTriangle->Index2].m_P.GetSmallWaves() -
                                             m_aVertices[pTriangle->Index1].m_P.GetSmallWaves()) +
                                   AlongY * (m_aVertices[pTriangle->Index3].m_P.GetSmallWaves() -
                                             m_aVertices[pTriangle->Index1].m_P.GetSmallWaves());
                }

                if (*pWaterZ - 6.0f > z && pTriangle->bLimitedDepth)
                    return false;
                return *pWaterZ + 20.0f >= z;
            }
            else
            {
                if (AlongX < AlongY)
                    return false;

                *pWaterZ = m_aVertices[pTriangle->Index2].m_P.m_Z +
                           (1.0f - AlongX) *
                               (m_aVertices[pTriangle->Index1].m_P.m_Z - m_aVertices[pTriangle->Index2].m_P.m_Z) +
                           AlongY * (m_aVertices[pTriangle->Index3].m_P.m_Z - m_aVertices[pTriangle->Index2].m_P.m_Z);

                if (pBigWaves)
                {
                    *pBigWaves = m_aVertices[pTriangle->Index2].m_P.GetBigWaves() +
                                 (1.0f - AlongX) * (m_aVertices[pTriangle->Index1].m_P.GetBigWaves() -
                                                    m_aVertices[pTriangle->Index2].m_P.GetBigWaves()) +
                                 AlongY * (m_aVertices[pTriangle->Index3].m_P.GetBigWaves() -
                                           m_aVertices[pTriangle->Index2].m_P.GetBigWaves());
                    *pSmallWaves = m_aVertices[pTriangle->Index2].m_P.GetSmallWaves() +
                                   (1.0f - AlongX) * (m_aVertices[pTriangle->Index1].m_P.GetSmallWaves() -
                                                      m_aVertices[pTriangle->Index2].m_P.GetSmallWaves()) +
                                   AlongY * (m_aVertices[pTriangle->Index3].m_P.GetSmallWaves() -
                                             m_aVertices[pTriangle->Index2].m_P.GetSmallWaves());
                }

                if (*pWaterZ - 6.0f > z && pTriangle->bLimitedDepth)
                    return false;
                return *pWaterZ + 20.0f >= z;
            }
        }
    }

    return false;
}

bool IsOnScreen(const CVector &In, float Radius, bool ClipFarPlane)
{
    float nearClip = RwCameraGetNearClipPlane(Scene.camera);
    float farClip = RwCameraGetFarClipPlane(Scene.camera);
    RwMatrix *camMatrix = &Scene.camera->viewMatrix;

    CVector vecResult;

    vecResult = CMatrix(camMatrix, false) * In;

    if (vecResult.z > nearClip - Radius && (vecResult.z < farClip || !ClipFarPlane))
        return true;

    return false;
}

void CWaterLevel::PreRenderWater()
{
    if (CGame::CanSeeWaterFromCurrArea())
    {
        emu_SetWaterTime((CTimer::GetTimeInMilliseconds() & 0xfffff) / 4096.0f);

        ScanThroughBlocks();

        if ((CTimer::m_FrameCounter & 31) == 29)
        {
            FindNearestWaterAndItsFlow();
        }

        float MaxChange = CTimer::GetTimeStep() * 0.001f;
        float Diff = m_CurrentDesiredFlowX - m_CurrentFlowX;
        if (CMaths::Abs(Diff) < MaxChange)
        {
            m_CurrentFlowX = m_CurrentDesiredFlowX;
        }
        else if (Diff < 0.0f)
        {
            m_CurrentFlowX -= MaxChange;
        }
        else
        {
            m_CurrentFlowX += MaxChange;
        }

        Diff = m_CurrentDesiredFlowY - m_CurrentFlowY;
        if (CMaths::Abs(Diff) < MaxChange)
        {
            m_CurrentFlowY = m_CurrentDesiredFlowY;
        }
        else if (Diff < 0.0f)
        {
            m_CurrentFlowY -= MaxChange;
        }
        else
        {
            m_CurrentFlowY += MaxChange;
        }

        HandleBeachToysStuff();
    }
}

void CWaterLevel::RenderSeaBedSegment(Int32 BlockX, Int32 BlockY, float MinX, float MaxX, float MinY, float MaxY)
{
    RwIm3DVertexSetU(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 0], MinX * 8.0f);
    RwIm3DVertexSetV(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 0], MinY * 8.0f);
    RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 0], (BlockX + MinX) * 500.0f - 3000.0f,
                       (BlockY + MinY) * 500.0f - 3000.0f, -70.0f);
    RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 0], 80, 80, 80, 255);

    RwIm3DVertexSetU(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1], MinX * 8.0f);
    RwIm3DVertexSetV(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1], MaxY * 8.0f);
    RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1], (BlockX + MinX) * 500.0f - 3000.0f,
                       (BlockY + MaxY) * 500.0f - 3000.0f, -70.0f);
    RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1], 80, 80, 80, 255);

    RwIm3DVertexSetU(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 2], MaxX * 8.0f);
    RwIm3DVertexSetV(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 2], MinY * 8.0f);
    RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 2], (BlockX + MaxX) * 500.0f - 3000.0f,
                       (BlockY + MinY) * 500.0f - 3000.0f, -70.0f);
    RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 2], 80, 80, 80, 255);

    RwIm3DVertexSetU(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 3], MaxX * 8.0f);
    RwIm3DVertexSetV(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 3], MaxY * 8.0f);
    RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 3], (BlockX + MaxX) * 500.0f - 3000.0f,
                       (BlockY + MaxY) * 500.0f - 3000.0f, -70.0f);
    RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 3], 80, 80, 80, 255);

    TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
    TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 1;
    TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 2;
    TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 3;
    TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 1;
    TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 2;

    TempBufferVerticesStored += 4;
    TempBufferIndicesStored += 6;
}

void CWaterLevel::RenderDetailedSeaBedSegment(Int32 BlockX, Int32 BlockY, float MinX, float MaxX, float MinY,
                                              float MaxY)
{
    const Int32 DivideX = MAX(1, (Int32)((MaxX - MinX) * 4.0f));
    const Int32 DivideY = MAX(1, (Int32)((MaxY - MinY) * 4.0f));

    for (Int32 X = 0; X < DivideX; X++)
    {
        for (Int32 Y = 0; Y < DivideY; Y++)
        {
            const float LMinX = MinX + (MaxX - MinX) * X / DivideX;
            const float LMaxX = MinX + (MaxX - MinX) * (X + 1) / DivideX;
            const float LMinY = MinY + (MaxY - MinY) * Y / DivideY;
            const float LMaxY = MinY + (MaxY - MinY) * (Y + 1) / DivideY;

            RwIm3DVertexSetU(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 0], LMinX * 8.0f);
            RwIm3DVertexSetV(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 0], LMinY * 8.0f);
            RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 0],
                               (BlockX + LMinX) * 500.0f - 3000.0f, (BlockY + LMinY) * 500.0f - 3000.0f, -70.0f);
            RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 0], 80, 80, 80, 255);

            RwIm3DVertexSetU(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1], LMinX * 8.0f);
            RwIm3DVertexSetV(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1], LMaxY * 8.0f);
            RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1],
                               (BlockX + LMinX) * 500.0f - 3000.0f, (BlockY + LMaxY) * 500.0f - 3000.0f, -70.0f);
            RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1], 80, 80, 80, 255);

            RwIm3DVertexSetU(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 2], LMaxX * 8.0f);
            RwIm3DVertexSetV(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 2], LMinY * 8.0f);
            RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 2],
                               (BlockX + LMaxX) * 500.0f - 3000.0f, (BlockY + LMinY) * 500.0f - 3000.0f, -70.0f);
            RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 2], 80, 80, 80, 255);

            RwIm3DVertexSetU(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 3], LMaxX * 8.0f);
            RwIm3DVertexSetV(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 3], LMaxY * 8.0f);
            RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 3],
                               (BlockX + LMaxX) * 500.0f - 3000.0f, (BlockY + LMaxY) * 500.0f - 3000.0f, -70.0f);
            RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 3], 80, 80, 80, 255);

            TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
            TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 1;
            TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 2;
            TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 3;
            TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 1;
            TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 2;

            TempBufferVerticesStored += 4;
            TempBufferIndicesStored += 6;
        }
    }
}

void CWaterLevel::BlockHit(Int32 BlockX, Int32 BlockY)
{
    if (BlockX >= 0 && BlockY >= 0 && BlockX < 12 && BlockY < 12)
    {
        MarkQuadsAndPolysToBeRendered(BlockX, BlockY, CGame::currArea != 0);
    }

    if (BlockX < 1 || BlockX > 10 || BlockY < 1 || BlockY > 10)
    {
        if (m_NumBlocksOutsideWorldToBeRendered < 70)
        {
            m_BlocksToBeRenderedOutsideWorldX[m_NumBlocksOutsideWorldToBeRendered] = BlockX;
            m_BlocksToBeRenderedOutsideWorldY[m_NumBlocksOutsideWorldToBeRendered] = BlockY;
            m_NumBlocksOutsideWorldToBeRendered++;
        }
    }
}

void CWaterLevel::ScanThroughBlocks()
{
    Int32 C;

    m_NumBlocksOutsideWorldToBeRendered = 0;

    const RwV2d *pVw = &TheCamera.m_pRwCamera->viewWindow;
    float farPlane = RwCameraGetFarClipPlane(TheCamera.m_pRwCamera);
    RwV3d frustumPoints[5];
    frustumPoints[0].x = -farPlane * pVw->x;
    frustumPoints[0].y = farPlane * pVw->y;
    frustumPoints[0].z = farPlane;
    frustumPoints[1].x = farPlane * pVw->x;
    frustumPoints[1].y = farPlane * pVw->y;
    frustumPoints[1].z = farPlane;
    frustumPoints[2].x = farPlane * pVw->x;
    frustumPoints[2].y = -farPlane * pVw->y;
    frustumPoints[2].z = farPlane;
    frustumPoints[3].x = -farPlane * pVw->x;
    frustumPoints[3].y = -farPlane * pVw->y;
    frustumPoints[3].z = farPlane;
    frustumPoints[4].x = 0.0f;
    frustumPoints[4].y = 0.0f;
    frustumPoints[4].z = 0.0f;

    RwV2d FrustumPoints[5];
    RwFrame *pFrame = RwCameraGetFrame(TheCamera.m_pRwCamera);
    RwMatrix *pMatrix = RwFrameGetMatrix(pFrame);

    RwV3dTransformPoints(frustumPoints, frustumPoints, 5, pMatrix);

    for (C = 0; C < 5; C++)
    {
        FrustumPoints[C].x = frustumPoints[C].x / 500.0f + 6.0f;
        FrustumPoints[C].y = frustumPoints[C].y / 500.0f + 6.0f;
    }

    CWorldScan::ScanWorld(FrustumPoints, 5, BlockHit);
}

static const float MultX[8] = {1.0f, 0.85f, 0.73f, 0.77f, 0.75f, 0.8f, 0.73f, 0.8f};
static const float MultY[8] = {0.75f, 0.9f, 0.95f, 0.82f, 0.7f, 0.75f, 0.9f, 1.0f};

void CWaterLevel::CalculateWavesForCoordinate(Int32 X, Int32 Y, float BigWavesAmpl, float SmallWavesAmpl,
                                              float *pResultHeight, float *pResultShading, float *pResultHighLight,
                                              CVector *pNormal)
{
    float Mult, ArgToSinus, CalculatedCos;

    if (X < 0)
        X = -X;
    if (Y < 0)
        Y = -Y;

    Mult = MultX[(X / 2) & 7] * MultY[(Y / 2) & 7];

    Mult *= CWeather::Wavyness;

    ArgToSinus = ((CTimer::GetTimeInMilliseconds() - m_nWaterTimeOffset) % 5000) * (TWOPI / 5000.0f) +
                 X * (TWOPI / 64.0f) + Y * (TWOPI / 64.0f);
    *pResultHeight += Mult * 2.0f * BigWavesAmpl * CMaths::SinTabel(ArgToSinus);
    CalculatedCos = Mult * 2.0f * BigWavesAmpl * (TWOPI / 64.0f) * CMaths::CosTabel(ArgToSinus);
    *pNormal = CVector(-CalculatedCos, -CalculatedCos, 1.0f);

    ArgToSinus = ((CTimer::GetTimeInMilliseconds() - m_nWaterTimeOffset) % 3500) * (TWOPI / 3500.0f) +
                 X * (TWOPI / 26.0f) + Y * (TWOPI / 52.0f);
    *pResultHeight += Mult * SmallWavesAmpl * CMaths::SinTabel(ArgToSinus);
    CalculatedCos = Mult * SmallWavesAmpl * (TWOPI / 26.0f) * CMaths::CosTabel(ArgToSinus);
    *pNormal += CVector(CalculatedCos, CalculatedCos, 0.0f);

    ArgToSinus =
        ((CTimer::GetTimeInMilliseconds() - m_nWaterTimeOffset) % 3000) * (TWOPI / 3000.0f) + Y * (TWOPI / 20.0f);
    *pResultHeight += Mult * 0.5f * SmallWavesAmpl * CMaths::SinTabel(ArgToSinus);
    CalculatedCos = Mult * 0.5f * SmallWavesAmpl * (TWOPI / 20.0f) * CMaths::CosTabel(ArgToSinus);
    *pNormal += CVector(CalculatedCos, 0.0f, 0.0f);

    pNormal->Normalise();

    float Shad1;
    float Shad2;

    *pResultShading = CMaths::Max(DotProduct(*pNormal, CVector(0.577f, 0.577f, 0.577f)), 0.0f) * 0.65f + 0.27f;
    *pResultHighLight = DotProduct(*pNormal, CVector(0.577f, 0.577f, 0.577f));
    const float Val1 = 0.0f;
    const float Val2 = 0.99f;
    *pResultHighLight = CWeather::SunGlare * MAX(Val1, MIN(Val2, *pResultHighLight * 8.0f - 5.0f));
}

void CWaterLevel::CalculateWavesOnlyForCoordinate(Int32 X, Int32 Y, float BigWavesAmpl, float SmallWavesAmpl,
                                                  float *pResultHeight)
{
    float Mult, ArgToSinus;

    if (X < 0)
        X = -X;
    if (Y < 0)
        Y = -Y;

    Mult = MultX[(X / 2) & 7] * MultY[(Y / 2) & 7];

    Mult *= CWeather::Wavyness;

    ArgToSinus = ((CTimer::GetTimeInMilliseconds() - m_nWaterTimeOffset) % 5000) * (TWOPI / 5000.0f) +
                 X * (TWOPI / 64.0f) + Y * (TWOPI / 64.0f);
    *pResultHeight += Mult * 2.0f * BigWavesAmpl * CMaths::SinTabel(ArgToSinus);

    ArgToSinus = ((CTimer::GetTimeInMilliseconds() - m_nWaterTimeOffset) % 3500) * (TWOPI / 3500.0f) +
                 X * (TWOPI / 26.0f) + Y * (TWOPI / 52.0f);
    *pResultHeight += Mult * SmallWavesAmpl * CMaths::SinTabel(ArgToSinus);

    ArgToSinus =
        ((CTimer::GetTimeInMilliseconds() - m_nWaterTimeOffset) % 3000) * (TWOPI / 3000.0f) + Y * (TWOPI / 20.0f);
    *pResultHeight += Mult * 0.5f * SmallWavesAmpl * CMaths::SinTabel(ArgToSinus);
}

void CWaterLevel::RenderHighDetailWaterTriangle(Int32 X1, Int32 Y1, CRenPar P1, Int32 X2, Int32 Y2, CRenPar P2,
                                                Int32 X3, Int32 Y3, CRenPar P3)
{
    CVector CenterPos((X1 + X2 + X3) * 0.3333333f, (Y1 + Y2 + Y3) * 0.3333333f, P1.m_Z);
    if (!TheCamera.IsSphereVisible(CenterPos, (X2 - X1) * 0.71f))
        return;

    Int32 SizeInPolys = (X2 - X1) / 2;

    Int32 PolysNeeded = SizeInPolys * SizeInPolys;
    Int32 VerticesNeeded = 0;
    for (Int32 C = 0; C <= SizeInPolys; C++)
    {
        VerticesNeeded += C + 1;
    }

    if (PolysNeeded * 3 >= 4096 || VerticesNeeded >= 2048)
    {
        SplitWaterTriangleAlongXLine(X1 + ((X2 - X1) / 4) * 2, X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
    }
    else
    {
        RenderHighDetailWaterTriangle_OneLayer(X1, Y1, P1, X2, Y2, P2, X3, Y3, P3, 0, PolysNeeded, VerticesNeeded,
                                               SizeInPolys);
    }
}

void CWaterLevel::RenderFlatWaterTriangle(Int32 X1, Int32 Y1, CRenPar P1, Int32 X2, Int32 Y2, CRenPar P2, Int32 X3,
                                          Int32 Y3, CRenPar P3)
{
    if (X2 - X1 > 168 && bSplitBigPolys)
    {
        Int32 SplitX = (X1 + X2) / 2;
        SplitWaterTriangleAlongXLine(SplitX, X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
        return;
    }

    RenderFlatWaterTriangle_OneLayer(X1, Y1, P1, X2, Y2, P2, X3, Y3, P3, 0);
}

void CWaterLevel::RenderHighDetailWaterRectangle(Int32 MinX, Int32 MaxX, Int32 Y1, Int32 Y2, CRenPar P1, CRenPar P2,
                                                 CRenPar P3, CRenPar P4)
{
    CVector CenterPos((MinX + MaxX) * 0.5f, (Y1 + Y2) * 0.5f, P1.m_Z);
    float dX = (MaxX - MinX) * 0.5f;
    float dY = (Y1 - Y2) * 0.5f;
    float Radius = CMaths::Sqrt(dX * dX + dY * dY);
    if (!TheCamera.IsSphereVisible(CenterPos, Radius))
        return;

    Int32 MinY, MaxY;

    if (Y1 < Y2)
    {
        MinY = Y1;
        MaxY = Y2;
    }
    else
    {
        MinY = Y2;
        MaxY = Y1;
    }

    Int32 XSizeInPolys = (MaxX - MinX) / 2;
    Int32 YSizeInPolys = (MaxY - MinY) / 2;

    Int32 PolysNeeded = XSizeInPolys * YSizeInPolys;
    Int32 VerticesNeeded = (XSizeInPolys + 1) * (YSizeInPolys + 1);

    if (PolysNeeded * 6 >= 4096 || VerticesNeeded >= 2048)
    {
        if (XSizeInPolys > YSizeInPolys)
        {
            SplitWaterRectangleAlongXLine(MinX + ((MaxX - MinX) / 4) * 2, MinX, MaxX, Y1, Y2, P1, P2, P3, P4);
        }
        else
        {
            SplitWaterRectangleAlongYLine(MinY + ((MaxY - MinY) / 4) * 2, MinX, MaxX, Y1, Y2, P1, P2, P3, P4);
        }
    }
    else
    {
        SetUpWaterFog(MinX, MinY, MaxX, MaxY);
        RenderHighDetailWaterRectangle_OneLayer(MinX, MaxX, Y1, Y2, P1, P2, P3, P4, 0, PolysNeeded, VerticesNeeded,
                                                XSizeInPolys, YSizeInPolys);
    }
}

void CWaterLevel::SetCameraRange()
{
    CameraRangeMinX = 2 * (Int32)CMaths::Floor((TheCamera.GetPosition().x - DETAILEDWATERDIST) * 0.5f);
    CameraRangeMaxX = 2 * (Int32)CMaths::Ceil((TheCamera.GetPosition().x + DETAILEDWATERDIST) * 0.5f);
    CameraRangeMinY = 2 * (Int32)CMaths::Floor((TheCamera.GetPosition().y - DETAILEDWATERDIST) * 0.5f);
    CameraRangeMaxY = 2 * (Int32)CMaths::Ceil((TheCamera.GetPosition().y + DETAILEDWATERDIST) * 0.5f);
}

void CWaterLevel::RenderWaterTriangle(Int32 X1, Int32 Y1, CRenPar P1, Int32 X2, Int32 Y2, CRenPar P2, Int32 X3,
                                      Int32 Y3, CRenPar P3)
{
    if (X1 >= CameraRangeMaxX || X2 <= CameraRangeMinX)
    {
        RenderFlatWaterTriangle(X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
        return;
    }

    Int32 MinY, MaxY;

    if (Y1 < Y3)
    {
        MinY = Y1;
        MaxY = Y3;
    }
    else
    {
        MinY = Y3;
        MaxY = Y1;
    }

    if (MinY >= CameraRangeMaxY || MaxY <= CameraRangeMinY)
    {
        RenderFlatWaterTriangle(X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
    }
    else if (X2 > CameraRangeMaxX)
    {
        SplitWaterTriangleAlongXLine(CameraRangeMaxX, X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
    }
    else if (X1 < CameraRangeMinX)
    {
        SplitWaterTriangleAlongXLine(CameraRangeMinX, X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
    }
    else if (MaxY > CameraRangeMaxY)
    {
        SplitWaterTriangleAlongYLine(CameraRangeMaxY, X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
    }
    else if (MinY < CameraRangeMinY)
    {
        SplitWaterTriangleAlongYLine(CameraRangeMinY, X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
    }
    else
    {
        RenderHighDetailWaterTriangle(X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
    }
}

void CWaterLevel::RenderWaterRectangle(Int32 MinX, Int32 MaxX, Int32 Y1, Int32 Y2, CRenPar P1, CRenPar P2, CRenPar P3,
                                       CRenPar P4)
{
    Int32 MinY, MaxY;

    if (Y1 < Y2)
    {
        MinY = Y1;
        MaxY = Y2;
    }
    else
    {
        MinY = Y2;
        MaxY = Y1;
    }

    if (MinX >= CameraRangeMaxX || MaxX <= CameraRangeMinX)
    {
        RenderFlatWaterRectangle(MinX, MaxX, Y1, Y2, P1, P2, P3, P4);
        SetUpWaterFog(MinX, MinY, MaxX, MaxY);
    }
    else if (MinY >= CameraRangeMaxY || MaxY <= CameraRangeMinY)
    {
        RenderFlatWaterRectangle(MinX, MaxX, Y1, Y2, P1, P2, P3, P4);
        SetUpWaterFog(MinX, MinY, MaxX, MaxY);
    }
    else if (MaxX > CameraRangeMaxX)
    {
        SplitWaterRectangleAlongXLine(CameraRangeMaxX, MinX, MaxX, Y1, Y2, P1, P2, P3, P4);
    }
    else if (MinX < CameraRangeMinX)
    {
        SplitWaterRectangleAlongXLine(CameraRangeMinX, MinX, MaxX, Y1, Y2, P1, P2, P3, P4);
    }
    else if (MinY < CameraRangeMinY)
    {
        SplitWaterRectangleAlongYLine(CameraRangeMinY, MinX, MaxX, Y1, Y2, P1, P2, P3, P4);
    }
    else if (MaxY > CameraRangeMaxY)
    {
        SplitWaterRectangleAlongYLine(CameraRangeMaxY, MinX, MaxX, Y1, Y2, P1, P2, P3, P4);
    }
    else
    {
        RenderHighDetailWaterRectangle(MinX, MaxX, Y1, Y2, P1, P2, P3, P4);
    }
}

void CWaterLevel::SplitWaterRectangleAlongXLine(Int32 SplitX, Int32 MinX, Int32 MaxX, Int32 Y1, Int32 Y2, CRenPar P1,
                                                CRenPar P2, CRenPar P3, CRenPar P4)
{
    float I = ((float)(SplitX - MinX)) / (MaxX - MinX);

    RenderWaterRectangle(MinX, SplitX, Y1, Y2, P1, CRenPar::Interpolate(P1, P2, I), P3,
                         CRenPar::Interpolate(P3, P4, I));
    RenderWaterRectangle(SplitX, MaxX, Y1, Y2, CRenPar::Interpolate(P1, P2, I), P2, CRenPar::Interpolate(P3, P4, I),
                         P4);
}

void CWaterLevel::SplitWaterRectangleAlongYLine(Int32 SplitY, Int32 MinX, Int32 MaxX, Int32 Y1, Int32 Y2, CRenPar P1,
                                                CRenPar P2, CRenPar P3, CRenPar P4)
{
    float I = ((float)(SplitY - Y1)) / (Y2 - Y1);

    RenderWaterRectangle(MinX, MaxX, Y1, SplitY, P1, P2, CRenPar::Interpolate(P1, P3, I),
                         CRenPar::Interpolate(P2, P4, I));
    RenderWaterRectangle(MinX, MaxX, SplitY, Y2, CRenPar::Interpolate(P1, P3, I), CRenPar::Interpolate(P2, P4, I), P3,
                         P4);
}

void CWaterLevel::RenderTransparentWater()
{
    if (!CGame::CanSeeWaterFromCurrArea())
    {
        return;
    }
}

void CWaterLevel::RenderAndEmptyRenderBuffer()
{
    if (TempBufferVerticesStored)
    {
        LittleTest();
        if (RwIm3DTransform(TempVertexBuffer.m_3d, TempBufferVerticesStored, NULL, rwIM3D_VERTEXUV))
        {
            RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
            RwIm3DEnd();
        }
    }

    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
}

void CWaterLevel::ChangeWaterConfiguration(Int32 NewWaterConfig)
{
    if (m_nWaterConfiguration != NewWaterConfig)
    {
        m_nWaterConfiguration = NewWaterConfig;
        WaterLevelInitialise();
    }
}

void CWaterLevel::SyncWater()
{
    m_nWaterTimeOffset = CTimer::GetTimeInMilliseconds();
}

bool CWaterLevel::GetGroundLevel(const CVector &pos, float *groundZ, ColData *pColData, float H)
{
    CColPoint TestColPoint;
    CEntity *TestEntity;

    if (CWorld::ProcessVerticalLine(pos + CVector(0.0f, 0.0f, H), -H, TestColPoint, TestEntity, true, false, false,
                                    false, true, false, NULL))
    {
        *groundZ = TestColPoint.GetPosition().z;

        if (pColData)
        {
            pColData->m_nSurfaceType = TestColPoint.GetSurfaceTypeB();
            pColData->m_nPieceType = TestColPoint.GetPieceTypeB();
        }

        return true;
    }

    return false;
}

bool CWaterLevel::GetGroundLevel_WS(const CVector &pos, float *groundZ, ColData *pColData, float H)
{
    if (IsLocationOutOfWorldBounds_WS(pos, 0))
    {
        return false;
    }

    return GetGroundLevel(pos, groundZ, pColData, H);
}

bool CWaterLevel::IsLocationOutOfWorldBounds_WS(const CVector &pos, int32 nBorderValue)
{
    Int32 nSectorX = CMaths::Floor(pos.x / 50.0f + 60.0f);
    Int32 nSectorY = CMaths::Floor(pos.y / 50.0f + 60.0f);

    if (nSectorX < nBorderValue || nSectorX >= 120 - nBorderValue)
    {
        return true;
    }

    if (nSectorY < nBorderValue || nSectorY >= 120 - nBorderValue)
    {
        return true;
    }

    return false;
}

bool CWaterLevel::GetWaterDepth(const CVector &pos, float *pWaterDepth, float *pWaterZ, float *pGroundZ)
{
    float waterZ, groundZ;

    if (!GetWaterLevelNoWaves(pos.x, pos.y, pos.z, &waterZ, NULL, NULL))
    {
        return false;
    }

    if (!GetGroundLevel(pos, &groundZ, NULL, 30.0f))
    {
        groundZ = -100.0f;
    }

    if (pWaterDepth)
    {
        *pWaterDepth = waterZ - groundZ;
    }

    if (pWaterZ)
    {
        *pWaterZ = waterZ;
    }

    if (pGroundZ)
    {
        *pGroundZ = groundZ;
    }

    return true;
}

static Int32 gWaterFogIndex;
static bool gbPlayerIsInsideWaterFog;
static float fWaterFogInsideFader;
static float fWaterFogVolumeLeaveFadeWaitTimer;

void CWaterLevel::SetUpWaterFog(Int32 minX, Int32 minY, Int32 maxX, Int32 maxY)
{
    if (!m_bWaterFog)
        return;

    if (gWaterFogIndex >= 70)
        return;

    CVector posPlayer = FindPlayerCoors(-1);

    float z;
    float bigWaves, smallWaves;
    bool ok = GetWaterLevelNoWaves(minX, minY, 0.0f, &z, &bigWaves, &smallWaves);

    if (!ok)
    {
        z = 0.0f;
    }
    else if (bigWaves == 0.0f && smallWaves == 0.0f)
    {
        return;
    }

    Int32 case1 = posPlayer.x >= minX && posPlayer.x <= maxX;
    Int32 case2 = posPlayer.y >= minY && posPlayer.y <= maxY;
    Int32 case3 = posPlayer.z < z + m_fWaterFogHeight;

    if (case1 + case2 + case3 == 3)
    {
        gbPlayerIsInsideWaterFog = true;
    }

    ms_WaterFog.minX[gWaterFogIndex] = minX;
    ms_WaterFog.minY[gWaterFogIndex] = minY;
    ms_WaterFog.maxX[gWaterFogIndex] = maxX;
    ms_WaterFog.maxY[gWaterFogIndex] = maxY;
    ms_WaterFog.z[gWaterFogIndex] = z;
    gWaterFogIndex++;
}

void CWaterLevel::RenderShipsOnHorizon()
{
}

void CWaterLevel::HandleBeachToysStuff()
{
    FindPlayerPed(-1);

    bool bIsFirstBall;
    static CVector prevBeachBallCreatedPos;
}

CObject *CWaterLevel::CreateBeachToy(const CVector &pos, eBeachToy beachToy)
{
    if (CObject::nNoTempObjects >= 150)
        return NULL;

    UInt16 ModelIndex = MI_BEACHBALL;
    bool bObjectStatic = false;

    if (beachToy == BEACHTOY_BEACHTOWEL_ANY)
    {
        const int32 b = CGeneral::GetRandomNumber() & 7;
        switch (b)
        {
        case 1:
        case 7:
            beachToy = BEACHTOY_BEACHTOWEL02;
            break;
        case 2:
        case 6:
            beachToy = BEACHTOY_BEACHTOWEL03;
            break;
        case 3:
        case 5:
            beachToy = BEACHTOY_BEACHTOWEL04;
            break;
        default:
            beachToy = BEACHTOY_BEACHTOWEL01;
            break;
        }

        if (CObject::nNoTempObjects >= 145)
            return NULL;
    }
    else if (beachToy == BEACHTOY_LOUNGE_ANY)
    {
        const int32 l = CGeneral::GetRandomNumber() & 7;
        switch (l)
        {
        case 1:
        case 7:
            beachToy = BEACHTOY_LOUNGE_WOOD_UP;
            break;
        case 3:
        case 5:
            beachToy = BEACHTOY_LOUNGE_WOOD_DN;
            break;
        default:
            beachToy = BEACHTOY_LOUNGE_TOWEL_UP;
            break;
        }
    }

    switch (beachToy)
    {
    case BEACHTOY_BEACHBALL:
        ModelIndex = MI_BEACHBALL;
        bObjectStatic = false;
        break;
    case BEACHTOY_LOUNGE_WOOD_UP:
        ModelIndex = MI_LOUNGE_WOOD_UP;
        bObjectStatic = false;
        break;
    case BEACHTOY_LOUNGE_TOWEL_UP:
        ModelIndex = MI_LOUNGE_TOWEL_UP;
        bObjectStatic = false;
        break;
    case BEACHTOY_LOUNGE_WOOD_DN:
        ModelIndex = MI_LOUNGE_WOOD_DN;
        bObjectStatic = false;
        break;
    case BEACHTOY_LOTION:
        ModelIndex = MI_LOTION;
        bObjectStatic = true;
        break;
    case BEACHTOY_BEACHTOWEL01:
        ModelIndex = MI_BEACHTOWEL01;
        bObjectStatic = true;
        break;
    case BEACHTOY_BEACHTOWEL02:
        ModelIndex = MI_BEACHTOWEL02;
        bObjectStatic = true;
        break;
    case BEACHTOY_BEACHTOWEL03:
        ModelIndex = MI_BEACHTOWEL03;
        bObjectStatic = true;
        break;
    case BEACHTOY_BEACHTOWEL04:
        ModelIndex = MI_BEACHTOWEL04;
        bObjectStatic = true;
        break;
    }

    CObject *pComponent = new CObject(ModelIndex, true);

    if (pComponent)
    {
        pComponent->SetPosition(pos);
        pComponent->UpdateRwMatrix();
        pComponent->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
        pComponent->SetTurnSpeed(CVector(0.0f, 0.0f, 0.0f));
        pComponent->ObjectCreatedBy = TEMP_OBJECT;
        pComponent->SetIsStatic(bObjectStatic);
        CObject::nNoTempObjects++;
        pComponent->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 43200000;
        CWorld::Add(pComponent);
    }

    return pComponent;
}
