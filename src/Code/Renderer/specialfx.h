// Partial: declarations are added as decompiled units need them.
#pragma once

#include "color.h"
#include "../Maths/Vector.h"
#include "../../RWMBR/SDK/src/baraster.h"

class CSpecialFX
{
public:
    static void Init();
    static UInt32 SnapShotFrames;
    static bool bSnapShotActive;
    static void TriggerCameraFlash()
    {
        bSnapShotActive = true;
        SnapShotFrames = 0;
    }
};

class CBrightLights
{
public:
    static void RenderOutGeometryBuffer();
    static void RegisterOne(CVector Coors, CVector Up, CVector Side, CVector Front, UInt8 Type, UInt8 Red, UInt8 Green,
                            UInt8 Blue);
};

class CShinyTexts
{
public:
    static void RegisterOne(CVector Coors1, CVector Coors2, CVector Coors3, CVector Coors4, float Tex1U, float Tex1V,
                            float Tex2U, float Tex2V, float Tex3U, float Tex3V, float Tex4U, float Tex4V, UInt8 Type,
                            UInt8 Red, UInt8 Green, UInt8 Blue, float Range);
};

// Every unit that includes this header gets its own copies, built by its static initializer
static const CRGBA COLMISSIONMARKER(255, 0, 0, 255);
static const CRGBA COLMISSIONARROW(255, 255, 0, 255);
static const CRGBA COLMISSIONTUBE(255, 0, 0, 100);
static const CRGBA COLMISSIONTORUS(255, 0, 0, 255);

class C3dMarkers
{
public:
    struct user3dMarkers
    {
        bool bActive;
        CVector pos;
        Int32 r;
        Int32 g;
        Int32 b;
    };
    struct directionArrows
    {
        bool bActive;
        CVector pos;
        float fSize;
        CVector normal;
        Int32 r;
        Int32 g;
        Int32 b;
        Int32 a;
    };
    static Int32 User3dMarkerSet(float x, float y, float z, Int32 colID);
    static void User3dMarkerDelete(Int32 n);
    static void ForceRender(bool8 value);
    static bool LoadUser3dMarkers();
    static bool SaveUser3dMarkers();
    static void PlaceMarkerSet(uint32 id, uint16 type, CVector &posn, float size, uint8 r, uint8 g, uint8 b, uint8 a,
                               uint16 pulsePeriod, float pulseFraction, int16 rotateRate);
    static void PlaceMarkerCone(uint32 id, CVector &posn, float size, uint8 r, uint8 g, uint8 b, uint8 a,
                                uint16 pulsePeriod, float pulseFraction, int16 rotateRate, uint8 bEnableCollision);
};

class CMirrors
{
public:
    static Int32 TypeOfMirror;
    static RwRaster *reflBuffer[2];
    static void BeforeConstructRenderList();
};

class CCheckpoint
{
public:
    uint16 m_nType;
    bool m_bIsUsed;
    bool m_rotFlag;
    uint32 m_nIdentifier;
    RwRGBA rwColour;
    uint16 m_nPulsePeriod;
    int16 m_nRotateRate;
    CVector m_pos;
    CVector m_pointDir;
    float m_fPulseFraction;
    float m_fSize;
    float m_fCameraRange;
    float m_multiSize;
    void Render();
};

class CCheckpoints
{
public:
    static CCheckpoint m_aCheckPtArray[32];
    static int32 NumActiveCPts;
    static void UpdatePos(uint32 nIdentifier, CVector &newPos);
};
