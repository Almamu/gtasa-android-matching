#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "AtomicModelInfo.h"
#include "LodAtomicModelInfo.h"

class CTimeInfo;

class CTimeInfo
{
protected:
    uint8 m_on;
    uint8 m_off;
    int16 m_otherModel;
public:
    CTimeInfo();
    void SetTimes(uint8 timeOn, uint8 timeOff);
    int32 GetTimeOn();
    int32 GetTimeOff();
    CTimeInfo *FindOtherTimeModel(const char *pName);
    void SetOtherTimeModel(int32 index);
    int32 GetOtherTimeModel();
};

class CTimeModelInfo : public CAtomicModelInfo
{
protected:
    CTimeInfo m_time;
public:
    CTimeModelInfo();
    virtual uint8 GetModelType();  // vtable 5
    virtual CTimeInfo *GetTimeInfo();  // vtable 6
};

class CLodTimeModelInfo : public CLodAtomicModelInfo
{
protected:
    CTimeInfo m_time;
public:
    CLodTimeModelInfo();
    virtual uint8 GetModelType();  // vtable 5
    virtual CTimeInfo *GetTimeInfo();  // vtable 6
};
