#pragma once

#include "AEAudioChannel.h"
#include "AEStreamingDecoder.h"
#include "../Core/dma.h"

class CAEStreamingDecoder;

enum BassEQMode
{
    BASS_EQ_NORMAL,
    BASS_EQ_BOOST,
    BASS_EQ_CUT,
};

class CAEStreamingChannel : public CAEAudioChannel
{
    bool m_bInitialised;
    bool m_bLoopTrack;
    bool m_bNeedSwitch;
    bool m_bSilenced;
    bool m_bNeedToFinish;
    bool m_bEQEnabled;
    char m_lastSlot;
    char m_lastWrittenSlot;
    char numBuffered;
    void *m_pReadBuffer;
    char m_ReadBuffer[147456];
    CAEStreamingDecoder *m_pCurrentStream;
    CAEStreamingDecoder *m_pNextStream;
    int m_trackStatus;
    long m_lStreamTime;
    long m_lPlayTime;
    long m_lLastTimer;
    long m_lStoppingFrameCount;
    uint64 m_timeLastUpdate;
    bool m_isSmallStream;
    float m_fEQScaleFactor;

public:
    CAEStreamingChannel(UInt16);
    virtual ~CAEStreamingChannel();
    virtual long GetLength();
    virtual long GetPlayTime();
    long UpdatePlayTime();
    int GetActiveTrackID();
    int GetPlayingTrackID();
    void Stop(bool bUpdateState);
    virtual void Stop() { Stop(true); }
    void Pause();
    virtual Bool8 IsSoundPlaying();
    bool Initialise();
    int PrepareStream(CAEStreamingDecoder *stream, Int8 SoundFlags, bool bNeedStop);
    virtual void Play(Int16 StartOffsetMs, Int8 SoundFlags, float freqFac);
    int SetNextStream(CAEStreamingDecoder *stream);
    virtual void Service();
    void SetReady();
    virtual void SetFrequencyScalingFactor(float fScalingFactor);
    virtual void SynchPlayback() {}
    void SetBassEQ(Int8 mode, float fScalingFactor);
    void *GetActiveTrackHeader()
    {
        if (m_pCurrentStream)
            return m_pCurrentStream->GetHeader();
        return NULL;
    }
    bool IsSmallStream() { return m_isSmallStream; }
    unsigned int GetDataSize();

private:
    unsigned long FillBuffer(void *pBuf, unsigned long dwSize);
    bool InitialiseEQ();
    void RemoveEQ();
    void InitialiseSilence();
};
