// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Animation/AnimManagerData.h"
#include "../Animation/AnimBlendAssociation.h"
#include "Task.h"
#include "TaskTimer.h"

class CAccident;
class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlock;
class CEntity;
class CPed;
class CTaskUtilityLineUpPedWithCar;
class CVehicle;

class CTaskSimpleGiveCPR : public CTaskSimple
{
    uint8 m_bFirstTime : 1;
    uint8 m_bIsFinished : 1;
    CAccident *m_pAccident;
    CAnimBlendAssociation *m_pAnim;
    float m_nMedicInitialHealth;
public:
    virtual ~CTaskSimpleGiveCPR();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    static void FinishGiveCPRAnimCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    CTaskSimpleGiveCPR(CAccident *);
    void StartAnim(CPed *pPed);
    void ReviveDeadPed(CPed *pPed) const;
};
