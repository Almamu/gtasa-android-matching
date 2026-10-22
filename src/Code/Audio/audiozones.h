#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CAudioZoneData
{
public:
    char m_Name[8];
    Int16 m_Sound;
    Int16 m_bActive : 1;
};

class CAudioSphere : public CAudioZoneData
{
public:
    CVector m_Coors;
    float m_Range;
};

class CAudioBox : public CAudioZoneData
{
public:
    Int16 m_iMinX;
    Int16 m_iMinY;
    Int16 m_iMinZ;
    Int16 m_iMaxX;
    Int16 m_iMaxY;
    Int16 m_iMaxZ;
    float GetMinX() { return m_iMinX / 8.0f; }
    float GetMinY() { return m_iMinY / 8.0f; }
    float GetMinZ() { return m_iMinZ / 8.0f; }
    float GetMaxX() { return m_iMaxX / 8.0f; }
    float GetMaxY() { return m_iMaxY / 8.0f; }
    float GetMaxZ() { return m_iMaxZ / 8.0f; }
    CVector GetMinCoors();
    CVector GetMaxCoors();
    void SetMinCoors(CVector Val)
    {
        m_iMinX = Val.x * 8.0f;
        m_iMinY = Val.y * 8.0f;
        m_iMinZ = Val.z * 8.0f;
    }
    void SetMaxCoors(CVector Val)
    {
        m_iMaxX = Val.x * 8.0f;
        m_iMaxY = Val.y * 8.0f;
        m_iMaxZ = Val.z * 8.0f;
    }
};

class CAudioZones
{
public:
    static CAudioSphere m_aSpheres[3];
    static CAudioBox m_aBoxes[158];
    static Int32 m_NumSpheres;
    static Int32 m_NumBoxes;
    static Int32 m_NumActiveSpheres;
    static Int32 m_NumActiveBoxes;
    static Int32 m_aActiveSpheres[10];
    static Int32 m_aActiveBoxes[10];
    static bool m_bRenderAudioZones;
    static void Init();
    static void Update(bool bForceUpdate, CVector TestCoors);
    static void RegisterAudioSphere(char *pName, Int32 Sound, bool bActive, float CoorsX, float CoorsY, float CoorsZ,
                                    float Range);
    static void RegisterAudioBox(char *pName, Int32 Sound, bool bActive, float MinCoorsX, float MinCoorsY,
                                 float MinCoorsZ, float MaxCoorsX, float MaxCoorsY, float MaxCoorsZ);
    static void SwitchAudioZone(char *pName, bool bNewActive);
};
