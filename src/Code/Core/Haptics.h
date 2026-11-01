#pragma once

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
