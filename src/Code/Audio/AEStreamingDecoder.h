// Partial: declarations are added as decompiled units need them.
#pragma once

#include "AEDataStream.h"

class CAEStreamingDecoder
{
protected:
    CAEDataStream *m_pStream;

    CAEStreamingDecoder(CAEDataStream *dataStream);

public:
    virtual bool Initialise() = 0;
    virtual long FillBuffer(void *, unsigned long, int *) = 0;
    virtual long GetStreamLengthMs() = 0;
    virtual long GetStreamPlayTimeMs() = 0;
    virtual void SetCursor(unsigned long) = 0;
    virtual long GetSampleRate() = 0;
    virtual ~CAEStreamingDecoder();
    virtual int GetStreamID() = 0;
    virtual void *GetHeader() { return m_pStream ? m_pStream->GetHeader() : NULL; }
};
