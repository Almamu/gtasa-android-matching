#pragma once

#include <stddef.h>
#include "../Core/SArray.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"

class C2dEffect;
class CEntity;
class CMatrix;
class CPed;
class CPedAttractor;
class CTask;
class CVector;

class CPedTaskPair
{
public:
    CPed *m_pPed;
    CTask *m_pTask;
    int m_iSlot;
    int m_matchID;
    bool m_bUsedTask;
    CPedTaskPair();
    CPedTaskPair(CPed *, CTask *, const int);
    void Flush();
};

class CPedAttractor
{
protected:
    C2dEffect *m_pEffect;
    CEntity *m_pEntity;
    SArray<CPed *> m_attractPeds;
    SArray<CPed *> m_arrivedPeds;
    SArray<CPedTaskPair> m_pedTaskPairs;
    int m_iMaxNoOfPeds;
    float m_fSpacing;
    float m_fAchieveQueueTime;
    float m_fAchieveQueueShuffleTime;
    float m_fArriveRange;
    float m_fHeadingRange;
    float m_fDeltaPos;
    float m_fDeltaHeading;
    CVector m_vPos;
    CVector m_vQueueDir;
    CVector m_vUseDir;
    int m_iMoveState;
    char m_scriptName[64];
    static SArray<const CTask *> ms_tasks;
public:
    static void Shutdown();
    C2dEffect *GetEffect() const;
    CEntity *GetEntity() const;
    CTask *GetTaskForPed(CPed *pPed) const;
    const CVector &GetPos() const;
    const CVector &GetUseDir() const;
    const CVector &GetQueueDir() const;
    static int32 GetUnusedTaskCount(SArray<CTask *> &);
    void AbortPedTasks();
    CPed *GetHeadOfQueue() const;
    CPed *GetTailOfQueue() const;
    int GetQueueSlot(const CPed *pPed) const;
    virtual int GetType() const = 0;  // vtable 0
    const char *GetScriptName() const;
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
protected:
    CPedAttractor(C2dEffect *, CEntity *, const int, const int, const float, const float, const float, const float,
                  const float, const float, const float);
    virtual ~CPedAttractor();  // vtable 0
    bool HasEmptySlot() const;
    virtual bool IsAtHeadOfQueue(CPed *pPed) const;  // vtable 3
    int GetNoOfRegisteredPeds() const;
    virtual void ComputeAttractPos(const int iSlot, CVector &vAttractPos) const;  // vtable 4
    virtual void ComputeAttractHeading(const int iSlot, float &fAttractHeading) const;  // vtable 5
    void ComputeAttractTime(const int iSlot, bool bHasArrived, float &fAttractTime) const;
    int ComputeFreeSlot() const;
    float ComputeDeltaPos() const;
    float ComputeDeltaHeading() const;
    bool RegisterPed(CPed *pPed);
    bool DeRegisterPed(CPed *pPed);
    bool BroadcastArrival(CPed *pPed);
    virtual bool BroadcastDeparture(CPed *pLeavingPed);  // vtable 6
    bool IsRegisteredWithPed(const CPed *pPed) const;
    void SetTaskForPed(CPed *pPed, CTask *pTask);
};

class CPedAtmAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
public:
    virtual ~CPedAtmAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
private:
    CPedAtmAttractor(C2dEffect *, CEntity *, const int);
};

class CPedSeatAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
public:
    virtual ~CPedSeatAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
private:
    CPedSeatAttractor(C2dEffect *, CEntity *, const int);
};

class CPedStopAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
public:
    virtual ~CPedStopAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
private:
    CPedStopAttractor(C2dEffect *, CEntity *, const int);
};

class CPedPizzaAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
    static const float ms_fPizzaOrderTime;
public:
    virtual ~CPedPizzaAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
    virtual float GetHeadOfQueueWaitTime();  // vtable 7
private:
    CPedPizzaAttractor(C2dEffect *, CEntity *, const int);
};

class CPedShelterAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
    static SArray<CVector> ms_displacements;
public:
    virtual ~CPedShelterAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
private:
    CPedShelterAttractor(C2dEffect *, CEntity *, const int);
    virtual void ComputeAttractPos(const int iSlot, CVector &vAttractPos) const;  // vtable 4
    virtual void ComputeAttractHeading(const int iSlot, float &fAttractHeading) const;  // vtable 5
    virtual bool BroadcastDeparture(CPed *pLeavingPed);  // vtable 6
    virtual bool IsAtHeadOfQueue(CPed *pPed) const;  // vtable 3
    static const CVector &GetDisplacement(const int iSlot);
};

class CPedTriggerScriptAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
public:
    virtual ~CPedTriggerScriptAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
private:
    CPedTriggerScriptAttractor(C2dEffect *, CEntity *, const int);
};

class CPedLookAtAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
public:
    virtual ~CPedLookAtAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
private:
    CPedLookAtAttractor(C2dEffect *, CEntity *, const int);
};

class CPedScriptedAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
public:
    virtual ~CPedScriptedAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
private:
    CPedScriptedAttractor(C2dEffect *, CEntity *, const int);
};

class CPedParkAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
public:
    virtual ~CPedParkAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
private:
    CPedParkAttractor(C2dEffect *, CEntity *, const int);
};

class CPedStepAttractor : public CPedAttractor
{
    static const int ms_iMaxSlots;
    static const float ms_fSpacing;
    static const float ms_fAchieveQueueTime;
    static const float ms_fAchieveQueueShuffleTime;
    static const float ms_fArriveRange;
    static const float ms_fHeadingRange;
    static const float ms_fDeltaPos;
    static const float ms_fDeltaHeading;
public:
    virtual ~CPedStepAttractor();  // vtable 0
    virtual int GetType() const;  // vtable 0
private:
    CPedStepAttractor(C2dEffect *, CEntity *, const int);
};

class CPedAttractorManager
{
public:
    static const float ms_fSearchDistance;
    static const float ms_fInfluenceDistance;
    static const float ms_fInfluenceCosTheta;
private:
    SArray<CPedAttractor *> m_seats;
    SArray<CPedAttractor *> m_atms;
    SArray<CPedAttractor *> m_stops;
    SArray<CPedAttractor *> m_pizzas;
    SArray<CPedAttractor *> m_shelters;
    SArray<CPedAttractor *> m_triggerScripts;
    SArray<CPedAttractor *> m_lookAts;
    SArray<CPedAttractor *> m_scripted;
    SArray<CPedAttractor *> m_parks;
    SArray<CPedAttractor *> m_steps;
public:
    ~CPedAttractorManager();
    CPedAttractor *RegisterPedWithAttractor(CPed *pPed, C2dEffect *pEffect, CEntity *pEntity, const int iMoveState);
    bool BroadcastArrival(CPed *pPed, CPedAttractor *pAttractor);
    bool BroadcastDeparture(CPed *pPed, CPedAttractor *pAttractor);
    bool IsPedRegisteredWithEffect(CPed *pPed) const;
    bool IsPedRegisteredWithEffect(CPed *pPed, const C2dEffect *pEffect, const CEntity *pEntity) const;
    bool HasEmptySlot(const C2dEffect *pEffect, const CEntity *pEntity) const;
    bool DeRegisterPed(CPed *pPed, CPedAttractor *pAttractor);
    bool RemoveEffect(const C2dEffect *pEffect) const;
    bool HasQueueTailArrivedAtSlot(const C2dEffect *pEffect, const CEntity *pEntity);
    static void ComputeEffectPos(const C2dEffect *pEffect, const CMatrix &mat, CVector &vPos);
    static void ComputeEffectQueueDir(const C2dEffect *pEffect, const CMatrix &mat, CVector &vQueueDir);
    static void ComputeEffectUseDir(const C2dEffect *pEffect, const CMatrix &mat, CVector &vUseDir);
    static void ComputeEffectForwardDir(const C2dEffect *pEffect, const CMatrix &mat, CVector &vForwardDir);
    static bool IsApproachable(C2dEffect *pEffect, const CMatrix &mat, const int iSlot, CPed *pPed);
    CPed *GetPedUsingEffect(const C2dEffect *pEffect, const CEntity *pEntity);
    const CPedAttractor *GetRelevantAttractor(const CPed *pPed, const C2dEffect *pEffect, const CEntity *pEntity) const;
    void RestoreStuffFromMem();
private:
    CPedAttractor *FindAssociatedAttractor(const C2dEffect *pEffect, const CEntity *pEntity,
                                           const SArray<CPedAttractor *> &attractors) const;
    bool IsPedRegistered(CPed *pPed, const SArray<CPedAttractor *> &attractors) const;
    bool IsPedRegisteredWithEffect(CPed *pPed, const C2dEffect *pEffect, const CEntity *pEntity,
                                   const SArray<CPedAttractor *> &attractors) const;
    CPedAttractor *RegisterPed(CPed *pPed, C2dEffect *pEffect, CEntity *pEntity, const int iMoveState,
                               SArray<CPedAttractor *> &attractors);
    bool BroadcastArrival(CPed *pPed, CPedAttractor *pInputAttractor, SArray<CPedAttractor *> &attractors);
    bool BroadcastDeparture(CPed *pPed, CPedAttractor *pInputAttractor, SArray<CPedAttractor *> &attractors);
    bool DeRegisterPed(CPed *pPed, CPedAttractor *pInputAttractor, SArray<CPedAttractor *> &attractors);
    bool RemoveEffect(const C2dEffect *pEffect, const SArray<CPedAttractor *> &attractors) const;
    CPed *GetPedUsingEffect(const C2dEffect *pEffect, const CEntity *pEntity,
                            const SArray<CPedAttractor *> &attractors);
    const CPedAttractor *GetRelevantAttractor(const CPed *pPed, const C2dEffect *pEffect, const CEntity *pEntity,
                                              const SArray<CPedAttractor *> &attractors) const;
    CPedAttractorManager();
};
// defined in PedAttractor.cpp
CPedAttractorManager *GetPedAttractorManager();

class CPedAttractorPedPlacer
{
public:
    float m_dist;
    CPedAttractorPedPlacer();
    ~CPedAttractorPedPlacer();
    static void PlacePedAtEffect(const C2dEffect &effect, CEntity *pEntity, CPed *pPed, float dist);
};
