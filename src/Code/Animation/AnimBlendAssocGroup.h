// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CAnimBlendAssociation;
class CAnimBlendStaticAssociation;
class CAnimBlock;

class CAnimBlendAssocGroup
{
    CAnimBlock *m_pAnimBlock;
    CAnimBlendStaticAssociation *m_aAssociationArray;
    int32 m_numAssociations;
    int32 m_idOffset;
    int32 m_grpId;

public:
    CAnimBlendAssocGroup();
    ~CAnimBlendAssocGroup();
    void CreateAssociations(const char *pAnimBlockName);
    void CreateAssociations(const char *pAnimBlockName, const char *pAnimNames, const char *pModelNames,
                            int32 iElementSize);
    void CreateAssociations(const char *pAnimBlockName, RpClump *pClump);
    void CreateAssociations(const char *pAnimBlockName, RpClump *pClump, const char **ppRequiredAnims, int32 num);
    void InitEmptyAssociations(RpClump *pClump);
    void DestroyAssociations();
    CAnimBlendStaticAssociation *GetAnimation(const char *pName);
    CAnimBlendAssociation *CopyAnimation(const char *pName);
    CAnimBlendStaticAssociation *GetAnimation(uint32 id);
    CAnimBlendAssociation *CopyAnimation(uint32 id);
    uint32 GetAnimationId(const char *pName);
};
