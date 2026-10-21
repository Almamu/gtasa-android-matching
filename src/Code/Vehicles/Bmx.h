// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "Bike.h"
class CAnimBlendAssociation;
class CColModel;
class CEntity;
class CPed;

class CBmx : public CBike
{
public:
    float m_fControlJump;
    float m_fControlPedaling;
    float m_fSprintLeanAngle;
    float m_fCrankAngle;
    float m_fPedalAngleL;
    float m_fPedalAngleR;
    float m_fMidWheelDistY;
    float m_fMidWheelFracY;
    bool m_bIsFreewheeling;
    CBmx(int, UInt8);
};
