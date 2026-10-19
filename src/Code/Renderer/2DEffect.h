// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../../RWMBR/SDK/src/plcore/batypes.h"
#include "../../RWMBR/SDK/src/plcore/bacolor.h"
#include "../../RWMBR/SDK/src/batextur.h"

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

struct CLightAttr
{
    RwRGBA_Base m_colour;
    float m_lodDistance;
    float m_size;
    float m_coronaSize;
    float m_shadowSize;
    uint16 m_flags;
    uint8 m_flashiness;
    uint8 m_reflectionType;
    uint8 m_lensFlareType;
    uint8 m_shadowAlpha;
    uint8 m_shadowDepth;
    int8 m_lightDirX;
    int8 m_lightDirY;
    int8 m_lightDirZ;
    RwTexture *m_pCoronaTex;
    RwTexture *m_pShadowTex;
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
        CLightAttr l;
        CPedQueueAttr q;
        uint8 m_size[0x30];
    } attr;
};
