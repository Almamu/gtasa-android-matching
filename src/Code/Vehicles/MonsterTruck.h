// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "Automobile.h"
class CColModel;
class CColPoint;
class CEntity;

class CMonsterTruck : public CAutomobile
{
public:
    float m_aBigTyreCompression[4];
    float m_fWheelRadius;
    static float DUMPER_COL_ANGLEMULT;
    CMonsterTruck(int, UInt8);
};
