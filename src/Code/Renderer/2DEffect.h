// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../../RWMBR/SDK/src/plcore/batypes.h"

enum e2dEffectType
{
    ET_LIGHT,
    ET_PARTICLE,
    ET_PEDQUEUE = 3,
    ET_SUNGLARE,
    ET_INTERIOR,
    ET_ENTRYEXIT,
    ET_ROADSIGN,
    ET_TRIGGERPOINT,
    ET_COVERPOINT,
    ET_ESCALATOR,
};

enum ePedQueueType
{
    QT_ATM,
    QT_SEAT,
    QT_BUS_STOP,
    QT_PIZZA,
    QT_SHELTER,
    QT_TRIGGER_SCRIPT,
    QT_LOOK_AT,
    QT_SCRIPTED,
    QT_PARK,
    QT_STEP,
    MAX_NUM_QUEUE_TYPES,
};

struct CPedQueueAttr
{
    RwV3d m_queueDir;
    RwV3d m_useDir;
    RwV3d m_forwardDir;
    uint8 m_type;
    uint8 m_interest;
    uint8 m_lookAt;
    uint8 m_flags;
    char m_scriptName[8];
};

class C2dEffect
{
public:
    CVector m_posn;
    uint8 m_type;
    union
    {
        // the other attributes (CLightAttr, the largest, CParticleAttr, ...) aren't written yet
        CPedQueueAttr q;
        uint8 m_size[0x30];
    } attr;
};
