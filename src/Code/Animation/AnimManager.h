// Partial: declarations are added as decompiled units need them.
#pragma once

#include "AnimBlendHierarchy.h"
#include "AnimManagerData.h"
#include "../Core/dma.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlendStaticAssociation;

class CAnimBlock
{
public:
    char m_name[16];
    bool m_loaded;
    int16 m_numRefs;
    int32 m_animIndex;
    int32 m_numAnims;
    AssocGroupId m_firstAssocGroup;
    CAnimBlock();
    void SetName(const char *pName);
};

class CAnimManager
{
public:
    typedef struct
    {
        AnimationId id;
        uint32 defaultFlags;
    } AnimDescriptor;
    typedef struct
    {
        char pName[16];
        char pBlockName[16];
        int32 associatedClumpId;
        int32 numReqAnims;
        const char **aReqAnims;
        CAnimManager::AnimDescriptor *aAnimDesc;
    } AnimAssocDefinition;
    static CAnimManager::AnimAssocDefinition ms_aAnimAssocDefinitions[145];
    static CAnimBlock ms_aAnimBlocks[180];
    static CAnimBlendHierarchy ms_aAnimations[2500];

    static CAnimBlendHierarchy *GetAnimation(int32 iAnimationNum) { return &ms_aAnimations[iAnimationNum]; }
    static CAnimBlock *GetAnimationBlock(int32 index) { return &ms_aAnimBlocks[index]; }
    static CAnimBlock *GetAnimationBlock(const char *pName);
    static int32 GetAnimationBlockIndex(const char *pName);
    static CAnimBlendHierarchy *GetAnimation(uint32 hashKey, const CAnimBlock *pAnimBlock);
    static CAnimBlendHierarchy *GetAnimation(const char *pName, const CAnimBlock *pAnimBlock);
    static CAnimBlendStaticAssociation *GetAnimAssociation(AssocGroupId groupId, AnimationId animId);
    static void UncompressAnimation(CAnimBlendHierarchy *pHierarchy);
    static void RemoveFromUncompressedCache(CAnimBlendHierarchy *pHierarchy);
    static void AddAnimBlockRef(int32 index);
    static void RemoveAnimBlockRef(int32 index);
    static CAnimBlendAssociation *BlendAnimation(RpClump *pClump, AssocGroupId groupId, AnimationId animId,
                                                 float delta);
    static CAnimBlendAssociation *BlendAnimation(RpClump *pClump, CAnimBlendHierarchy *pHier, int32 flags, float delta);
};
