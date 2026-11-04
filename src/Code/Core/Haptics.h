#pragma once

#if defined(__aarch64__)

// The arm64 build has no haptics: the arm64 original has no TouchSense symbol and no CHaptics in its DWARF, and its
// callers keep only what their arguments do (CPedDamageResponseCalculator::ComputeWillKillPed still calls
// FindPlayerPed for the test around CHaptics::PlayEffect, then drops it).
class CHaptics
{
public:
    static void SetLevel(int level) {}
    static void PlayEffect(int level, int effectIndex) {}
    static void StopContinuousEffect() {}
    static void StartContinuousEffect(int level, int effectIndex) {}
};

#else

#include "../../OSWrapper/OS_AND/BUILD/jnilibs/immersion/TouchSenseImm.h"

class CHaptics
{
public:
    static void SetLevel(int level) { TouchSense::instance()->setHapticsLevel(level); }
    // The level is the first argument: CExplosion::AddExplosion's copy passes 1 where the others pass 2, all with 20
    // last.
    static void PlayEffect(int level, int effectIndex)
    {
        TouchSense::instance()->playBuiltinEffect(level, effectIndex, 115, 20);
    }
    static void StopContinuousEffect() { TouchSense::instance()->stopContinuousEffect(); }
    static void StartContinuousEffect(int level, int effectIndex)
    {
        TouchSense::instance()->startContinuousBuiltinEffect(level, effectIndex, 115, 20);
    }
};

#endif
