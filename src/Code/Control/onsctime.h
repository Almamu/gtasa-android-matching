// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"

class COnscreenCounterEntry
{
public:
    UInt32 CounterIndex;
    UInt32 CounterIndex2;
    Char CounterTextKey[10];
    UInt16 CounterDisplayMethod;
    char CounterString[42];
    Bool8 Counter;
    Bool8 bFlashWhenFirstDisplayed;
private:
    uint8 iColour_id;

public:
    uint8 GetColourID() { return iColour_id; }
};

class COnscreenTimerEntry
{
public:
    UInt32 ClockIndex;
    Char ClockTextKey[10];
    char ClockString[42];
    bool Clock;
    bool bCountDown;
    UInt32 SecsToStartBeeping;
};

class COnscreenTimer
{
public:
    COnscreenTimerEntry TimerEntry[1];
    COnscreenCounterEntry CounterEntry[4];
    Bool8 ClockOrCountersToDisplay;
    Bool8 FreezeTimers;
    void Init();
    void Process();
};
