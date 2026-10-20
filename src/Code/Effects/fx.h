// Partial: declarations are added as decompiled units need them.
#pragma once

#include "fxList.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../../RWMBR/SDK/src/plcore/bacolor.h"

class FxSystem_c;

enum FxQuality_e
{
    FX_QUALITY_LOW,
    FX_QUALITY_MEDIUM,
    FX_QUALITY_HIGH,
    FX_QUALITY_VERY_HIGH,
};

class Fx_c
{
public:
    FxSystem_c *m_fxSysBlood;
    FxSystem_c *m_fxSysBoatSplash;
    FxSystem_c *m_fxSysBubble;
    FxSystem_c *m_fxSysDebris;
    FxSystem_c *m_fxSysSmoke;
    FxSystem_c *m_fxSysGunshell;
    FxSystem_c *m_fxSysSand;
    FxSystem_c *m_fxSysSand2;
    FxSystem_c *m_fxSysSmokeHuge;
    FxSystem_c *m_fxSysSmoke2;
    FxSystem_c *m_fxSysSpark;
    FxSystem_c *m_fxSysSpark2;
    FxSystem_c *m_fxSysSplash;
    FxSystem_c *m_fxSysWake;
    FxSystem_c *m_fxSysWaterSplash;
    FxSystem_c *m_fxSysWheelDirt;
    FxSystem_c *m_fxSysGlass;
    List_c m_entityFxList;
private:
    int32 m_randomizer;
    FxQuality_e m_fxQuality;
public:
    void AddSparks(CVector &pos, CVector &dir, float speed, int32 num, CVector vecMoveSpeed, bool8 useGravity,
                   float sparkSpread, float lifeMult);
    void AddGlass(CVector &pos, RwRGBA &col, float sizeScale, int32 num);
    void SetFxQuality(FxQuality_e fxQuality);
    FxQuality_e GetFxQuality();
};

// defined in fx.cpp
extern Fx_c g_fx;
