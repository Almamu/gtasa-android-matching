// Not matching yet (26 of 27 functions match with `tools/funcdiff.py`; build it from `src/Code/Audio/` to check):
// - CAEStreamingChannel::FillBuffer: 452 bytes against 456. The IsBadSample test: the original tests the masked high
//   byte with two branches (`hi > 0xf800`, then `hi < 0x800`, the second on the caller's `while` line 911 col 6, the
//   loop's branch location); InstCombine folds ours into one range check (sub 0x800; cmp 0xf000). Batch 3 found the
//   original's IR kept `or (icmp ugt hi, 0xf800), (icmp ult hi, 0x800)` unfolded and the backend split it: putting
//   that `or` into our -O2 IR and compiling backend-only gives 456 bytes and the first loop exactly. InstCombine only
//   folds an or of two compares on the same value, so the original's two compares were on different values that
//   only the backend merged; no source form found yet: `value < 0x800`, `(value >> 8) < 8`, `!(value & 0xf800)`
//   and `>= 0xf900`/`<= 0x700` give 456 bytes with other compares. Also left: the second loop's low-byte test is
//   `cmp #0xf1; blo` in the original (ours `cmp #0xf0; bls`), and the memclr/memmove address adds swap operands
//   (`add r0, r5, sb` in the original).
// - The pointer arithmetic in FillBuffer is written with integer casts (`(unsigned long)pBuf + dwBytes`); plain
//   `(char *)pBuf + dwBytes` swaps the add operands.
// - The DWARF's names for FillBuffer's locals: read, done, curSample, toRead, chopFront, amountRead, lastRead.
//   IsBadSample (line 837) has no locals.
#include "AEStreamingChannel.h"
#include <stdlib.h>
#include <string.h>
#include "AEAudioUtility.h"
#include "AESmoothFadeThread.h"
#include "AEStreamingDecoder.h"
#include "OALManagement.h"

CAEStreamingChannel::CAEStreamingChannel(UInt16 channelID)
    : CAEAudioChannel(channelID, 48000, 16)
{
    m_pCurrentStream = NULL;
    m_pNextStream = NULL;
    m_trackStatus = -6;
    m_bInitialised = false;
    m_bLoopTrack = false;
    m_bNeedSwitch = false;
    m_bSilenced = false;
    m_bNeedToFinish = false;
    m_bEQEnabled = false;
    m_lastSlot = 0;
    m_lastWrittenSlot = 0;
    numBuffered = 0;
    m_pReadBuffer = NULL;
    m_lStreamTime = 0;
    m_lStoppingFrameCount = 0;
    m_fEQScaleFactor = 1.0f;
}

CAEStreamingChannel::~CAEStreamingChannel()
{
    Stop(true);

    if (oalSource)
        oalSource->Release();
    oalSource = NULL;

    if (m_pCurrentStream)
    {
        delete m_pCurrentStream;
        m_pCurrentStream = NULL;
    }
    if (m_pNextStream)
    {
        delete m_pNextStream;
        m_pNextStream = NULL;
    }
}

long CAEStreamingChannel::GetLength()
{
    if (m_pCurrentStream)
        return m_pCurrentStream->GetStreamLengthMs();
    return -1;
}

long CAEStreamingChannel::UpdatePlayTime()
{
    if (m_trackStatus != -1 && m_trackStatus != -3)
    {
        m_lPlayTime = m_trackStatus;
        return m_lPlayTime;
    }

    UInt32 dwPos = oalSource->GetPlaybackPosition();
    m_lPlayTime = dwPos * 500 / m_frequency;
    m_timeLastUpdate = CAEAudioUtility::GetCurrentTimeInMilliseconds();
    return m_lPlayTime > 0 ? m_lPlayTime : 0;
}

long CAEStreamingChannel::GetPlayTime()
{
    if (m_trackStatus == -1 || m_trackStatus == -3)
        return UpdatePlayTime();
    return m_trackStatus;
}

int CAEStreamingChannel::GetActiveTrackID()
{
    if (m_pCurrentStream)
        return m_pCurrentStream->GetStreamID();
    return -1;
}

int CAEStreamingChannel::GetPlayingTrackID()
{
    if (m_pCurrentStream && (m_trackStatus == -1 || m_trackStatus == -3 || m_trackStatus == -4 || m_trackStatus == -5))
        return m_pCurrentStream->GetStreamID();
    return -1;
}

void CAEStreamingChannel::Stop(bool bUpdateState)
{
    if (!AESmoothFadeThread.RequestFade(oalSource, -100.0f, 35, true))
        oalSource->Stop();

    if (bUpdateState == true)
    {
        m_trackStatus = -5;
        m_lStoppingFrameCount = 0;
    }
}

bool CAEStreamingChannel::Initialise()
{
    SetOriginalFrequency(22050);
    m_pReadBuffer = m_ReadBuffer;
    m_bLooping = false;

    oalSource = new OALSource();
    oalSource->SetStream();

    return false;
}

void CAEStreamingChannel::InitialiseSilence()
{
}

static void *writeBuf = malloc(0x90000);

int CAEStreamingChannel::PrepareStream(CAEStreamingDecoder *stream, Int8 SoundFlags, bool bNeedStop)
{
    if (stream == NULL || oalSource == NULL)
        return -1;

    if (bNeedStop == true)
    {
        if (m_trackStatus == -1 || m_trackStatus == -3 || m_trackStatus == -4)
        {
            if (!AESmoothFadeThread.RequestFade(oalSource, -100.0f, 35, true))
                oalSource->Stop();
        }
        m_trackStatus = -6;
    }

    if (m_pCurrentStream)
    {
        delete m_pCurrentStream;
        m_pCurrentStream = NULL;
    }
    m_pCurrentStream = stream;

    m_bLoopTrack = SoundFlags & 1;

    m_isSmallStream = stream->GetDataSize() < 0x12000;

    unsigned long dwBytes = FillBuffer(writeBuf, 0x24000);
    if (dwBytes != 0x24000)
        memset((char *)writeBuf + dwBytes, 0, 0x24000 - dwBytes);

    m_bNeedToFinish = false;

    OALBuffer *pBuffer = new OALBuffer(writeBuf, 0x24000, m_pCurrentStream->GetSampleRate(), 1);
    oalSource->QueueBuffer(pBuffer);
    pBuffer->Release();

    if (m_trackStatus != -7 && m_trackStatus != -3 && m_trackStatus != -1)
        m_trackStatus = -2;

    m_lastSlot = 0;
    numBuffered = 1;

    SetOriginalFrequency(m_pCurrentStream->GetSampleRate());

    m_bSilenced = false;
    m_bNeedSwitch = false;
    m_bShouldStop = false;

    oalSource->SetPlaybackPosition(0);

    return 0;
}

void CAEStreamingChannel::Play(Int16 StartOffsetMs, Int8 SoundFlags, float freqFac)
{
    if (m_pCurrentStream && oalSource)
    {
        SetOriginalFrequency(m_pCurrentStream->GetSampleRate());

        if (m_trackStatus != -7)
        {
            m_bLoopTrack = SoundFlags & 1;

            if (m_trackStatus == -5)
            {
                AESmoothFadeThread.CancelFade(oalSource);
                oalSource->Stop();
                m_trackStatus = -6;
            }
        }

        m_trackStatus = -1;

        oalSource->SetVolume(m_fVol);
        oalSource->Play();
    }
}

int CAEStreamingChannel::SetNextStream(CAEStreamingDecoder *stream)
{
    if (m_pNextStream)
    {
        delete m_pNextStream;
        m_pNextStream = NULL;
    }
    m_pNextStream = stream;
    return 0;
}

inline bool IsBadSample(unsigned short value)
{
    return ((value & 0xff00) > 0xf800 || (value & 0xff00) < 0x800 || (value & 0xff) < 8 || (value & 0xff) > 0xf8);
}

unsigned long CAEStreamingChannel::FillBuffer(void *pBuf, unsigned long dwSize)
{
    int bEnd;
    unsigned long dwBytes = m_pCurrentStream->FillBuffer(pBuf, dwSize, &bEnd);

    if (bEnd)
    {
        if (m_bLoopTrack)
        {
            bEnd = 0;
            while (dwBytes < dwSize && !bEnd)
            {
                m_pCurrentStream->SetCursor(1);
                dwBytes +=
                    m_pCurrentStream->FillBuffer((void *)((unsigned long)pBuf + dwBytes), dwSize - dwBytes, &bEnd);
            }
        }
        else if (m_pNextStream)
        {
            if (m_pCurrentStream->GetSampleRate() == m_pNextStream->GetSampleRate())
            {
                if (m_pCurrentStream)
                    delete m_pCurrentStream;
                m_pCurrentStream = m_pNextStream;
                m_pNextStream = NULL;

                unsigned short *pSample = (unsigned short *)((unsigned long)pBuf + dwBytes - 2);
                while (dwBytes >= 2 && IsBadSample(*pSample))
                {
                    pSample--;
                    dwBytes -= 2;
                }

                unsigned long dwRemaining = dwSize - dwBytes;
                if (dwRemaining >= 0x480)
                {
                    dwRemaining = dwRemaining / 0x480 * 0x480;
                    char *pDest = (char *)pBuf + dwBytes;
                    unsigned long dwRead = m_pCurrentStream->FillBuffer(pDest, dwRemaining, &bEnd);
                    for (unsigned long i = 0; i < dwRead; i += 2)
                    {
                        if (!IsBadSample(*(unsigned short *)(pDest + i)))
                        {
                            memmove(pDest, pDest + i, dwRead - i);
                            dwBytes += dwRead - i;
                            break;
                        }
                    }
                }
            }
            else
            {
                memset((char *)pBuf + dwBytes, 0, dwSize - dwBytes);
                m_bSilenced = true;
                dwBytes = dwSize;
            }
        }
        else
        {
            if (oalSource->GetState(true) != AL_PLAYING)
                m_trackStatus = -4;
        }
    }

    if (m_pCurrentStream)
        m_lStreamTime = m_pCurrentStream->GetStreamPlayTimeMs();

    return dwBytes;
}

void CAEStreamingChannel::Service()
{
    UpdateStatus();

    if (oalSource && oalSource->GetState(true) == AL_PLAYING)
    {
        if (m_trackStatus != -4 && m_trackStatus != -3)
        {
            if (m_trackStatus == -1)
                m_trackStatus = -3;
            else if (m_trackStatus == -5)
            {
                if (m_lStoppingFrameCount++ >= 6)
                    oalSource->Stop();
            }
            else
            {
                m_lStoppingFrameCount = 0;
                if (m_trackStatus == -6)
                    oalSource->Stop();
            }
        }
    }
    else if (m_trackStatus == -5)
    {
        m_trackStatus = -6;
        return;
    }

    if (m_trackStatus == -3)
    {
        if (oalSource->GetState(false) != AL_PLAYING)
            m_trackStatus = oalSource->WasStopped() ? -7 : -6;
    }

    if ((m_trackStatus == -3 || m_trackStatus == -4 || m_trackStatus == -7) && m_pCurrentStream)
    {
        if (m_pCurrentStream->GetSampleRate() != m_originalFrequency)
            SetOriginalFrequency(m_pCurrentStream->GetSampleRate());

        UInt32 dwPos = oalSource->GetPlaybackPosition();
        UInt32 slot = dwPos / 0x24000;

        if (numBuffered != 7)
        {
            unsigned long dwBytes = FillBuffer(m_pReadBuffer, 0x24000);
            m_lastWrittenSlot = m_lastSlot;
            if (dwBytes != 0x24000)
                memset((char *)m_pReadBuffer + dwBytes, 0, 0x24000 - dwBytes);

            OALBuffer *pBuffer = new OALBuffer(m_pReadBuffer, 0x24000, m_pCurrentStream->GetSampleRate(), 1);
            oalSource->QueueBuffer(pBuffer);
            pBuffer->Release();

            numBuffered++;
        }

        if (m_lastSlot != (char)slot)
        {
            if (m_trackStatus == -4)
            {
                if (m_bShouldStop)
                {
                    oalSource->Stop();
                    m_trackStatus = -6;
                    m_bShouldStop = false;
                    return;
                }
                m_bShouldStop = true;
            }
            else if (m_bSilenced)
            {
                m_bNeedSwitch = true;
                m_bSilenced = false;
            }
            else if (m_bNeedSwitch)
            {
                CAEStreamingDecoder *pNextStream = m_pNextStream;
                m_pNextStream = NULL;
                m_trackStatus = -7;
                Stop(false);
                PrepareStream(pNextStream, 0, false);
                Play(0, 0, 1.0f);
                return;
            }
            else if (!m_bNeedToFinish)
                numBuffered--;
            else
            {
                if (oalSource->GetState(true) != AL_PLAYING)
                    m_trackStatus = -4;
                return;
            }

            m_lastSlot = slot;
        }
    }
}

void CAEStreamingChannel::SetBassEQ(Int8 mode, float fScalingFactor)
{
}

void CAEStreamingChannel::SetReady()
{
    switch (m_trackStatus)
    {
    case -5:
        AESmoothFadeThread.CancelFade(oalSource);
        oalSource->Stop();
        m_trackStatus = -6;
    case -6:
        if (m_pCurrentStream)
            m_trackStatus = -2;
        break;
    }
}

Bool8 CAEStreamingChannel::IsSoundPlaying()
{
    switch (m_trackStatus)
    {
    case -1:
    case -3:
    case -4:
    case -5:
        return true;
    }
    return m_trackStatus == -7;
}

bool wasPlaylistPlaying;

void CAEStreamingChannel::SetFrequencyScalingFactor(float fScalingFactor)
{
    if (fScalingFactor == 0.0f)
    {
        if (oalSource && m_trackStatus != -7)
        {
            if (IsBufferPlaying())
            {
                if (!AESmoothFadeThread.RequestFade(oalSource, -100.0f, 35, true))
                    oalSource->Pause();
                m_trackStatus = -7;
            }
        }
    }
    else
    {
        UInt32 frequency = (UInt32)((float)m_originalFrequency * fScalingFactor);
        SetFrequency(frequency);

        if (m_trackStatus == -7)
        {
            if (oalSource)
            {
                oalSource->SetVolume(m_fVol);
                oalSource->SetLooping(m_bLooping);
                oalSource->Play();
            }
            wasPlaylistPlaying = false;
            m_trackStatus = -1;
        }
    }
}

void CAEStreamingChannel::Pause()
{
    if (oalSource && IsBufferPlaying())
    {
        if (!AESmoothFadeThread.RequestFade(oalSource, -100.0f, 35, true))
            oalSource->Stop();
        m_trackStatus = -7;
    }
}
