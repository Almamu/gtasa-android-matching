// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../RWMBR/SDK/src/batextur.h"
#include "../Maths/Rect.h"
#include "color.h"

class CSprite2d
{
public:
    RwTexture *mpTexture;

    ~CSprite2d();
    static void DrawRect(const CRect &Rectangle, const CRGBA &rgba);
};
