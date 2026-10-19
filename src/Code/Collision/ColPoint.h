#pragma once

#include "ColData.h"
#include "../Core/Endianness.h"
#include "../Maths/Vector.h"

class CColPoint;
class CVector;

enum eColPieceType
{
    COLPOINT_PIECETYPE_DEFAULT,
    COLPOINT_PIECETYPE_BONNET,
    COLPOINT_PIECETYPE_TRUNK,
    COLPOINT_PIECETYPE_FRONTBUMPER,
    COLPOINT_PIECETYPE_REARBUMPER,
    COLPOINT_PIECETYPE_FRONTLEFTDOOR,
    COLPOINT_PIECETYPE_FRONTRIGHTDOOR,
    COLPOINT_PIECETYPE_REARLEFTDOOR,
    COLPOINT_PIECETYPE_REARRIGHTDOOR,
    COLPOINT_PIECETYPE_FRONTLEFTWING,
    COLPOINT_PIECETYPE_FRONTRIGHTWING,
    COLPOINT_PIECETYPE_REARLEFTWING,
    COLPOINT_PIECETYPE_REARRIGHTWING,
    COLPOINT_PIECETYPE_FRONTLEFTWHEEL,
    COLPOINT_PIECETYPE_FRONTRIGHTWHEEL,
    COLPOINT_PIECETYPE_REARLEFTWHEEL,
    COLPOINT_PIECETYPE_REARRIGHTWHEEL,
    COLPOINT_PIECETYPE_FRONTBIKEWHEEL,
    COLPOINT_PIECETYPE_REARBIKEWHEEL,
    COLPOINT_PIECETYPE_WINDSCREEN,
    COLPOINT_PIECETYPE_PED_SPHERE_LEG,
    COLPOINT_PIECETYPE_PED_SPHERE_MID,
    COLPOINT_PIECETYPE_PED_SPHERE_HEAD,
    COLPOINT_PIECETYPE_PED_ZONE_CHEST,
    COLPOINT_PIECETYPE_PED_ZONE_MIDSECTION,
    COLPOINT_PIECETYPE_PED_ZONE_UPPERARM_L,
    COLPOINT_PIECETYPE_PED_ZONE_UPPERARM_R,
    COLPOINT_PIECETYPE_PED_ZONE_LEG_L,
    COLPOINT_PIECETYPE_PED_ZONE_LEG_R,
    COLPOINT_PIECETYPE_PED_ZONE_HEAD,
    COLPOINT_PIECETYPE_LAST,
};

class CColPoint
{
    CVector m_vecPosition;
    float pad;
    CVector m_vecNormal;
    float pad2;
    ColData m_dataA;
    ColData m_dataB;
    float m_fDepth;
public:
    void SetPosition(float x, float y, float z);
    void SetPosition(const CVector &vec);
    CVector &GetPosition();
    void SetNormal(float x, float y, float z);
    void SetNormal(const CVector &vec);
    CVector &GetNormal();
    void SetDataA(const ColData &data);
    ColData GetDataA();
    void SetSurfaceTypeA(uint8 nSurfaceType);
    uint8 GetSurfaceTypeA();
    void SetPieceTypeA(uint8 nPieceType);
    uint8 GetPieceTypeA();
    void SetLightingA(uint8);
    uint8 GetLightingA();
    void SetDataB(const ColData &data);
    ColData GetDataB();
    void SetSurfaceTypeB(uint8 nSurfaceType);
    uint8 GetSurfaceTypeB();
    void SetPieceTypeB(uint8 nPieceType);
    uint8 GetPieceTypeB();
    void SetLightingB(uint8 light);
    uint8 GetLightingB();
    void SetDepth(float fDepth);
    float GetDepth();
    CColPoint &operator=(const CColPoint &p);
};
