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
    bool RunSpecialLockedDoor() const { return (m_specialFlags & 0x20) != 0; }
};

class CVehicleAnimGroupData
{
public:
    static CVehicleAnimGroup m_vehicleAnimGroups[30];
    static int GetAnimGroup(const int groupIndex, const int animIndex)
    {
        return m_vehicleAnimGroups[groupIndex].GetGroup(animIndex);
    }
    static float ComputeCriticalBlendTime(const int groupIndex, const int animIndex)
    {
        GetAnimGroup(groupIndex, animIndex);
        return m_vehicleAnimGroups[groupIndex].ComputeCriticalBlendTime(animIndex);
    }
    static CVector ComputeAnimDoorOffsets(const int groupIndex, const int offsetType)
    {
        return m_vehicleAnimGroups[groupIndex].ComputeAnimDoorOffsets(offsetType);
    }
    static bool RunSpecialLockedDoor(const int groupIndex)
    {
        return m_vehicleAnimGroups[groupIndex].RunSpecialLockedDoor();
    }
};
