// Partial: declarations are added as decompiled units need them.
#pragma once

#include "color.h"

class CSpecialFX
{
public:
    static bool bSnapShotActive;
};

// Every unit that includes this header gets its own copies, built by its static initializer
static const CRGBA COLMISSIONMARKER(255, 0, 0, 255);
static const CRGBA COLMISSIONARROW(255, 255, 0, 255);
static const CRGBA COLMISSIONTUBE(255, 0, 0, 100);
static const CRGBA COLMISSIONTORUS(255, 0, 0, 255);
