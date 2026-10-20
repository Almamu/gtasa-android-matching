#pragma once

#include "../../OSWrapper/OS_AND/BUILD/jnilibs/immersion/TouchSenseImm.h"

class CHaptics
{
public:
    static void SetLevel(int level);
    // Every inlined copy passes 2, the effect, 115 and the first argument: which parameter is which is guessed.
    static void PlayEffect(int level, int effectIndex)
    {
        TouchSense::instance()->playBuiltinEffect(2, effectIndex, 115, level);
    }
    static void StopContinuousEffect();
    static void StartContinuousEffect(int level, int effectIndex);
};
