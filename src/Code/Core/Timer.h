#pragma once

#include "dma.h"

class CTimer
{
public:
    static uint32 m_snTimeInMilliseconds;
    static uint32 m_snTimeInMillisecondsNonClipped;
    static uint32 m_snPreviousTimeInMilliseconds;
    static uint32 m_snPPreviousTimeInMilliseconds;
    static uint32 m_snPPPreviousTimeInMilliseconds;
    static uint32 m_snPPPPreviousTimeInMilliseconds;
    static uint32 m_snPreviousTimeInMillisecondsNonClipped;
    static uint32 m_snTimeInMillisecondsPauseMode;
    static float game_FPS;
    static float ms_fSlowMotionScale;
    static float ms_fTimeScale;
    static float ms_fTimeStep;
    static float ms_fTimeStepNonClipped;
    static float ms_fOldTimeStep;
    static UInt32 m_FrameCounter;
    static bool m_UserPause;
    static bool m_CodePause;
    static bool8 bSlowMotionActive;
    static bool8 bSkipProcessThisFrame;
    static void Initialise();
    static void Shutdown();
    static void Stop();
    static void Update();
    static void UpdateVariables(float timeElapsed);
    static void Suspend();
    static void Resume();
    static uint32 GetTimeInMilliseconds();
    static uint32 GetTimeInMillisecondsNonClipped();
    static uint32 GetPreviousTimeInMilliseconds();
    static uint32 GetPPreviousTimeInMilliseconds();
    static uint32 GetPPPreviousTimeInMilliseconds();
    static uint32 GetPPPPreviousTimeInMilliseconds();
    static uint32 GetPreviousTimeInMillisecondsNonClipped();
    static uint32 GetTimeElapsedInMilliseconds();
    static float GetTimeElapsedInSeconds();
    static uint32 GetTimeElapsedInMillisecondsNonClipped();
    static void SetTimeScale(float fTimeScale);
    static float GetTimeScale();
    static float GetTimeStep();
    static void SetTimeStep(float timeStep);
    static float GetTimeStepNonClipped();
    static float GetTimeStepInSeconds();
    static float GetTimeStepInSecondsNonClipped();
    static float GetOldTimeStep();
    static uint32 GetDebugTimer();
    static uint32 GetCyclesPerMillisecond();
    static uint32 GetCyclesPerFrame();
    static uint32 GetCurrentTimeInCycles();
    static uint32 GetCurrentTimeInMilleseconds();
    static uint32 GetCurrentTimeInPauseMode();
    static bool GetIsSlowMotionActive();
    static void StartUserPause();
    static void EndUserPause();
};
