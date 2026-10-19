// Partial: declarations are added as decompiled units need them.
#pragma once

#include "AnimManagerData.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CAnimBlendAssociation;

class CAnimManager
{
public:
    static CAnimBlendAssociation *BlendAnimation(RpClump *pClump, AssocGroupId groupId, AnimationId animId, float delta);
};
