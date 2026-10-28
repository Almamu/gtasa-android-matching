#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CEntity;
class CRect;
class CVector;

class CTagManager
{
public:
    typedef struct
    {
        CEntity *m_pEntity;
        uint8 m_alpha;
    } TagDesc;
private:
    static CTagManager::TagDesc ms_tagDesc[150];
    static uint32 ms_numTags;
    static uint32 ms_numTagged;
public:
    static void Init();
    static void ShutdownForRestart();
    static bool IsTag(const CEntity *pEntity);
    static void SetAlpha(CEntity *pEntity, uint8 alpha);
    static uint8 GetAlpha(CEntity *pEntity);
    static uint8 GetAlpha(RpAtomic *pAtomic);
    static void ResetAlpha(CEntity *pEntity);
    static uint32 GetNumTags() { return ms_numTags; }
    static CVector &GetTagPos(int32 i);
    static void SetupAtomic(RpAtomic *pAtomic);
    static void AddTag(CEntity *pEntity);
    static int GetPercentageTaggedInArea(CRect &area);
    static int GetPercentageTagged();
    static uint32 GetNumTagged() { return ms_numTagged; }
    static void UpdateNumTagged();
    static void SetAlphaInArea(CRect &area, uint8 alpha);
    static CEntity *GetNearestTag(const CVector &posn);
    static void RenderTagForPC(RpAtomic *pAtomic);
    static bool Save();
    static bool Load();
private:
    static void SetAlpha(RpAtomic *pAtomic, uint8 alpha);
    static RpAtomic *RenderCB(RpAtomic *);
    static CTagManager::TagDesc *FindTagDesc(CEntity *pEntity);
    static void CreateTagPipeline();
};
