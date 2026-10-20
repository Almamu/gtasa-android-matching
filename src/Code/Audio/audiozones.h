// Partial: declarations are added as decompiled units need them.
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
};
