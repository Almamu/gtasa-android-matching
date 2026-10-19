// Partial: declarations are added as decompiled units need them.
#pragma once

#include "AnimManagerData.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlendStaticAssociation;

class CAnimManager
{
public:
    static CAnimBlendStaticAssociation *GetAnimAssociation(AssocGroupId groupId, AnimationId animId);
    static void UncompressAnimation(CAnimBlendHierarchy *pHierarchy);
    static CAnimBlendAssociation *BlendAnimation(RpClump *pClump, AssocGroupId groupId, AnimationId animId, float delta);
};
