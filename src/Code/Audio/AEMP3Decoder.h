#pragma once

#include "AEStreamingDecoder.h"
#include "../../OSWrapper/MPG123/mpg123/Mobile/mpg123.h.in"

class CAEDataStream;

class CAEMP3Decoder : public CAEStreamingDecoder
{
    bool m_bInitialised;
    bool m_bEnforceMinLength;
    CAEDataStream *m_pStream;
    long int rate;
    int channels;
    int encoding;
    int length;
    int streamedTime;
    int frameSize;
    mpg123_handle *mh;
    mpg123_frameinfo mi;
    unsigned char *dataBuffer;

public:
    CAEMP3Decoder(CAEDataStream *, bool);
    virtual ~CAEMP3Decoder();
    virtual long int FillBuffer(void *dest, long unsigned int destSize, int *done);
    virtual long int GetStreamLengthMs();
    virtual long int GetStreamPlayTimeMs();
    virtual void SetCursor(long unsigned int ms);
    virtual long int GetSampleRate();
    virtual bool Initialise();
    static bool IsAvailable();
    virtual int GetStreamID()
    {
        return m_pStream->GetID();
    }
    static void *DecodeEntireFile(unsigned char *data, unsigned int size, unsigned int *finalSize, unsigned int *channels,
                                  unsigned int *freq, unsigned int *msLength);

private:
    unsigned int Feed(unsigned int numBytes);
};
