#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"

class CTaskTimer
{
    int m_iStartTime;
    int m_iDuration;
    uint8 m_bIsActive;
    uint8 m_bIsStopped;
public:
    CTaskTimer();
    CTaskTimer(const int, const int);
    void Set(const int iStartTime, const int iDuration);
    void AddTime(const int iExtraTime);
    void Unset();
    bool IsSet() const;
    bool IsOutOfTime() const;
    int32 GetTimeLeft() const;
    int32 GetTimeElapsed() const;
    void Stop();
};

class CTickCounter
{
    int m_iCount;
    int m_iPeriod;
public:
    CTickCounter();
    ~CTickCounter();
    void SetPeriod(const int iPeriod);
    bool Tick();
    int GetPeriod();
    void SetCount(int c);
};
