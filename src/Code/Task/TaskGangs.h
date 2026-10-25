// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Animation/AnimManagerData.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "Task.h"
#include "TaskTimer.h"

class CEntity;
class CEvent;
class CPed;
class CPedGroup;
class CTask;

class CTaskComplexGangLeader : public CTaskComplex
{
    CPedGroup *m_pPedGroup;
    CTaskTimer m_wanderTimer;
    CTaskTimer m_scanTimer;
    CTaskTimer m_exhaleTimer;
    bool8 m_animsReferenced;
public:
    CTaskComplexGangLeader(CPedGroup *);
    virtual ~CTaskComplexGangLeader();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void ScanForStuff(CPed *pPed);  // vtable 13
    static AnimationId GetRandomGangAmbientAnim(CPed *pPed, CEntity *objectBeingHeld);
    static AnimationId GetDrinkAnim(CPed *pPed);
    static AnimationId GetSmokeAnim(CPed *pPed);
    static bool8 ShouldLoadGangAnims();
    static void DoGangAbuseSpeech(CPed *pPed1, CPed *pPed2);
    static void DoGangAttackSpeech(CPed *pPed1, CPed *pPed2);
    static CPed *TryToPassObject(CPed *pPed, CPedGroup *pPedGroup);
};

class CTaskSimpleDoHandSignal : public CTaskSimple
{
    bool8 m_initialised;
public:
    CTaskSimpleDoHandSignal();
    virtual ~CTaskSimpleDoHandSignal();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual int GetTaskType() const;  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
};

class CTaskComplexSignalAtPed : public CTaskComplex
{
    CPed *m_pPed;
    int32 m_initialPause;
    bool8 m_playAnimAtEnd;
    bool8 m_animsReferenced;
public:
    CTaskComplexSignalAtPed(CPed *pPed, int32 initialPause, bool8 playAnimAtEnd);
    virtual ~CTaskComplexSignalAtPed();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
};

class CTaskComplexProstituteSolicit : public CTaskComplex
{
public:
    static const float ms_fMaxSolicitDistanceSqr;
    static const int ms_iGiveUpTime;
    static const float ms_fMaxSolicitSpeedSqr;
    static const float ms_fSlowEnoughSpeedForSexSqr;
    static const float ms_fMinSecludedDistForSexSqr;
    static const float ms_fTooCloseDistForSexSqr;
    static const int ms_iScanForPedsFreq;
    static const float ms_fGiveUpDistanceSqr;
    static const int ms_iChargePerSec;
    static const int ms_iHealthPerSec;
    static const int ms_iShagFreqSlow;
    static const int ms_iShagFreqMid;
    static const int ms_iShagFreqFast;
private:
    CPed *m_pPunterPed;
    CVector m_InitialVehiclePos;
    uint32 m_iLastTimeCarMoving;
    uint32 m_iNextTimeToScanForPeds;
    uint32 m_iSecondsCounter;
    int16 m_iShaggingFreq;
    int16 m_iShagTimeLeft;
    uint16 m_bWaitingToStopInSecludedSpot : 1;
    uint16 m_bHavingSex : 1;
    uint16 m_bHadEnough : 1;
    uint16 m_bPedsNearby : 1;
    uint16 m_bPedsReallyNear : 1;
    uint16 m_bCopNearby : 1;
    uint16 m_bFirstTime : 1;
    uint16 m_bWaitAfterEnteringCar : 1;
    uint16 m_bSexCamModeEnabled : 1;
    uint16 m_bDoSexAudio : 1;
    uint16 m_bAgreedToSex : 1;
    uint16 m_bNoMoreHealth : 1;
    uint16 m_bHavePrintedSecludedMessage : 1;
public:
    CTaskComplexProstituteSolicit(CPed *);
    virtual ~CTaskComplexProstituteSolicit();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    static bool IsTaskValid(CPed *pProzzyPed, CPed *pPunterPed);
    static void GetRidOfPlayerProstitute();
    bool IsInSexCamMode();
    virtual void Serialize();
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
    void SetHadEnough();
};
