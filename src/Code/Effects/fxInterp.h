// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../../OSWrapper/arch64define.h"

class FxInterpInfo_c
{
public:
    bool8 m_looped;
    int8 m_numKeys;
    int8 m_numAttribs;
    uint16 *m_times;
    FxInterpInfo_c();
    virtual ~FxInterpInfo_c();
    virtual void Load(u_native) = 0;
};

class FxInterpInfoFloat_c : public FxInterpInfo_c
{
public:
    float **m_keys;
    FxInterpInfoFloat_c();
    virtual ~FxInterpInfoFloat_c();
    virtual void Load(u_native fileId);
    void GetVal(float *values, float t);
    float GetVal(int32 attribId, float t, float dt);
};

class FxInterpInfoU255_c : public FxInterpInfo_c
{
public:
    uint16 **m_keys;
    FxInterpInfoU255_c();
    virtual ~FxInterpInfoU255_c();
    virtual void Load(u_native fileId);
    void GetVal(float *values, float t);
};

class FxInterpInfo32_c : public FxInterpInfo_c
{
public:
    int16 **m_keys;
    FxInterpInfo32_c();
    virtual ~FxInterpInfo32_c();
    virtual void Load(u_native fileId);
    void GetVal(float *values, float t);
};

class FxInterpInfo255_c : public FxInterpInfo_c
{
public:
    int16 **m_keys;
    FxInterpInfo255_c();
    virtual ~FxInterpInfo255_c();
    virtual void Load(u_native fileId);
    void GetVal(float *values, float t);
};
