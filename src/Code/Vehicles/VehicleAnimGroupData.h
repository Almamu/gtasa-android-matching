// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Maths/Vector.h"

#include <string.h>

class CVehicleAnimGroup
{
    int8 m_firstGroup;
    int8 m_secondGroup;
    int m_flags;
    int m_specialFlags;
    float m_criticalBlendTimes[5];
    float m_processDoorStartTimes[4];
    float m_processDoorStopTimes[4];
    CVector m_offsets[7];

public:
    CVehicleAnimGroup()
        : m_firstGroup(0),
          m_secondGroup(0)
    {
        // The original zeroes 30 words from m_flags, which leaves the last two door offsets alone
        memset(&m_flags, 0, 30 * sizeof(int));
    }
    ~CVehicleAnimGroup() {}
    int GetGroup(const int index);
    float ComputeCriticalBlendTime(const int index);
    CVector ComputeAnimDoorOffsets(const int offsetType);
};

class CVehicleAnimGroupData
{
public:
    static CVehicleAnimGroup m_vehicleAnimGroups[30];
};
