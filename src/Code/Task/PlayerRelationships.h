#pragma once

#include "../Core/Endianness.h"

class CPed;

class CPlayerRelationshipRecord
{
public:
    const CPed *m_pPed;
    uint8 m_iType;
};

class CPlayerRelationshipRecorder
{
    CPlayerRelationshipRecord m_records[16];
public:
    ~CPlayerRelationshipRecorder();
    void RecordRelationshipWithPlayer(const CPed *pPed);
    uint8 GetRelationshipWithPlayer(const CPed *pPed) const;
    void ClearRelationshipWithPlayer(const CPed *pPed);
    void Flush();
private:
    CPlayerRelationshipRecorder();
    void AddRelationship(const CPed *pPed, const int iType);

    friend CPlayerRelationshipRecorder *GetPlayerRelationshipRecorder();
};

CPlayerRelationshipRecorder *GetPlayerRelationshipRecorder();
