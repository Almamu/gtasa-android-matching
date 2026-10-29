#pragma once

#include "AEBasicDefinitions.h"
#include "AEWeaponAudioEntity.h"
#include "../Core/dma.h"

class CEntity;
class CPed;

class CAEPedWeaponAudioEntity : public CAEWeaponAudioEntity
{
    Bool8 m_bInitialised;
    CPed *m_pParentPed;
public:
    CAEPedWeaponAudioEntity()
        : m_bInitialised(false),
          m_pParentPed(NULL)
    {
    }
    ~CAEPedWeaponAudioEntity() {}
    void AddAudioEvent(tAudioEvent AudioEvent);
    void Initialise(CEntity *pPed);
    void Terminate();
    void Service();
};
