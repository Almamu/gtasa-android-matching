#include "fxInterp.h"

#include <stddef.h>

FxInterpInfo_c::FxInterpInfo_c()
{
    m_looped = false;
    m_times = NULL;
}

FxInterpInfo_c::~FxInterpInfo_c()
{
}

FxInterpInfoFloat_c::FxInterpInfoFloat_c()
{
    m_keys = NULL;
}

FxInterpInfoFloat_c::~FxInterpInfoFloat_c()
{
}

void FxInterpInfoFloat_c::GetVal(float *values, float t)
{
    if (m_numKeys == 1)
    {
        for (int32 v = 0; v < m_numAttribs; v++)
            values[v] = m_keys[v][0];
        return;
    }

    if (m_looped)
    {
        float loopTime = m_times[m_numKeys - 1] / 256.0f;
        int32 numMults = (int32)(t / loopTime);
        t -= loopTime * numMults;
    }

    for (int32 i = 1; i < m_numKeys; i++)
    {
        float timeThis = m_times[i] / 256.0f;
        if (t < timeThis)
        {
            float timeLast = m_times[i - 1] / 256.0f;
            float d = (t - timeLast) / (timeThis - timeLast);
            for (int32 v = 0; v < m_numAttribs; v++)
                values[v] = m_keys[v][i - 1] + d * (m_keys[v][i] - m_keys[v][i - 1]);
            return;
        }
    }

    for (int32 v = 0; v < m_numAttribs; v++)
        values[v] = m_keys[v][m_numKeys - 1];
}

float FxInterpInfoFloat_c::GetVal(int32 attribId, float t, float dt)
{
    float time1;
    float val1;
    int32 i;
    float count;

    if (m_numKeys == 1)
        return m_keys[attribId][0] * dt;

    time1 = t - dt;

    for (i = 0; i < m_numKeys; i++)
    {
        float timeThis = m_times[i] / 256.0f;
        if (time1 < timeThis)
        {
            if (i > 0)
            {
                float timeLast = m_times[i - 1] / 256.0f;
                float d = (time1 - timeLast) / (timeThis - timeLast);
                val1 = m_keys[attribId][i - 1] + d * (m_keys[attribId][i] - m_keys[attribId][i - 1]);
            }
            else
            {
                val1 = m_keys[attribId][i];
            }
            break;
        }
    }

    if (i == m_numKeys)
        return m_keys[attribId][m_numKeys - 1] * dt;

    count = 0.0f;

    for (; i < m_numKeys; i++)
    {
        float timeThis = m_times[i] / 256.0f;
        float timeLast = m_times[i - 1] / 256.0f;

        if (timeThis == t)
        {
            count += (val1 + (m_keys[attribId][i] - val1) * 0.5f) * (timeThis - time1);
            break;
        }
        else if (timeThis < t)
        {
            count += (val1 + (m_keys[attribId][i] - val1) * 0.5f) * (timeThis - time1);
            val1 = m_keys[attribId][i];
            time1 = timeThis;
        }
        else if (timeThis > t)
        {
            float d = (t - timeLast) / (timeThis - timeLast);
            float val2 = m_keys[attribId][i - 1] + d * (m_keys[attribId][i] - m_keys[attribId][i - 1]);
            count += (val1 + (val2 - val1) * 0.5f) * (t - time1);
            break;
        }
    }

    if (i == m_numKeys)
        count += (val1 + (m_keys[attribId][m_numKeys - 1] - val1) * 0.5f) * (m_times[m_numKeys - 1] / 256.0f - time1);

    return count;
}

FxInterpInfoU255_c::FxInterpInfoU255_c()
{
    m_keys = NULL;
}

FxInterpInfoU255_c::~FxInterpInfoU255_c()
{
}

void FxInterpInfoU255_c::GetVal(float *values, float t)
{
    if (m_numKeys == 1)
    {
        for (int32 v = 0; v < m_numAttribs; v++)
            values[v] = m_keys[v][0] / 256.0f;
        return;
    }

    if (m_looped)
    {
        float loopTime = m_times[m_numKeys - 1] / 256.0f;
        int32 numMults = (int32)(t / loopTime);
        t -= loopTime * numMults;
    }

    for (int32 i = 1; i < m_numKeys; i++)
    {
        float timeThis = m_times[i] / 256.0f;
        if (t < timeThis)
        {
            float timeLast = m_times[i - 1] / 256.0f;
            float d = (t - timeLast) / (timeThis - timeLast);
            for (int32 v = 0; v < m_numAttribs; v++)
                values[v] = m_keys[v][i - 1] / 256.0f + d * (m_keys[v][i] / 256.0f - m_keys[v][i - 1] / 256.0f);
            return;
        }
    }

    for (int32 v = 0; v < m_numAttribs; v++)
        values[v] = m_keys[v][m_numKeys - 1] / 256.0f;
}

FxInterpInfo32_c::FxInterpInfo32_c()
{
    m_keys = NULL;
}

FxInterpInfo32_c::~FxInterpInfo32_c()
{
}

void FxInterpInfo32_c::GetVal(float *values, float t)
{
    if (m_numKeys == 1)
    {
        for (int32 v = 0; v < m_numAttribs; v++)
            values[v] = m_keys[v][0] / 1000.0f;
        return;
    }

    if (m_looped)
    {
        float loopTime = m_times[m_numKeys - 1] / 256.0f;
        int32 numMults = (int32)(t / loopTime);
        t -= loopTime * numMults;
    }

    for (int32 i = 1; i < m_numKeys; i++)
    {
        float timeThis = m_times[i] / 256.0f;
        if (t < timeThis)
        {
            float timeLast = m_times[i - 1] / 256.0f;
            float d = (t - timeLast) / (timeThis - timeLast);
            for (int32 v = 0; v < m_numAttribs; v++)
                values[v] = m_keys[v][i - 1] / 1000.0f + d * (m_keys[v][i] / 1000.0f - m_keys[v][i - 1] / 1000.0f);
            return;
        }
    }

    for (int32 v = 0; v < m_numAttribs; v++)
        values[v] = m_keys[v][m_numKeys - 1] / 1000.0f;
}

FxInterpInfo255_c::FxInterpInfo255_c()
{
    m_keys = NULL;
}

FxInterpInfo255_c::~FxInterpInfo255_c()
{
}

void FxInterpInfo255_c::GetVal(float *values, float t)
{
    if (m_numKeys == 1)
    {
        for (int32 v = 0; v < m_numAttribs; v++)
            values[v] = m_keys[v][0] / 128.0f;
        return;
    }

    if (m_looped)
    {
        float loopTime = m_times[m_numKeys - 1] / 256.0f;
        int32 numMults = (int32)(t / loopTime);
        t -= loopTime * numMults;
    }

    for (int32 i = 1; i < m_numKeys; i++)
    {
        float timeThis = m_times[i] / 256.0f;
        if (t < timeThis)
        {
            float timeLast = m_times[i - 1] / 256.0f;
            float d = (t - timeLast) / (timeThis - timeLast);
            for (int32 v = 0; v < m_numAttribs; v++)
                values[v] = m_keys[v][i - 1] / 128.0f + d * (m_keys[v][i] / 128.0f - m_keys[v][i - 1] / 128.0f);
            return;
        }
    }

    for (int32 v = 0; v < m_numAttribs; v++)
        values[v] = m_keys[v][m_numKeys - 1] / 128.0f;
}
