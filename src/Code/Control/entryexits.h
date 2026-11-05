#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Rect.h"
#include "../Maths/Vector.h"
#include "../Templates/Pool.h"

class CEntity;
class CEntryExit;
class CPed;
class CPtrList;
class CQuadTreeNode;
class CVector2D;

class CEntryExit
{
public:
    char cTitle[8];
    CRect rect;
    float pz;
    float prot;
    float spawnx;
    float spawny;
    float spawnz;
    float spawnrot;
    uint16 flags;
    uint8 areacode;
    uint8 extracol;
    uint8 openTime;
    uint8 shutTime;
    int8 NumRandomPedsToCreate;
    CEntryExit *pLink;
    static CEntryExit *ms_spawnPoint;
    static CEntity *ms_pDoor;
    static bool ms_bWarping;
    void SetFlag(uint16 flag) { flags |= flag; }
    bool IsInArea(const CVector &posn);
    bool TransitionStarted(CPed *pPed);
    bool TransitionFinished(CPed *pPed);
    void WarpGangWithPlayer(CPed *pPed);
    void FindValidTeleportPoint(CVector &posn);
    void GetCentre(CVector &c)
    {
        rect.GetCentre(c.x, c.y);
        c.z = pz;
    }
    void GetPositionRelativeToOutsideWorld(CVector &posn);
    void RequestAmbientPeds();
    void GenerateAmbientPeds(const CVector &spawn);
    void ProcessStealableObjects(CPed *pPed);
    void RequestObjectsInFrustum();
    CEntryExit *GetEntryExitToDisplayNameOf();
};

typedef class CPool<CEntryExit, CEntryExit> CEntryExitPool;

// CEntryExitManager's ms_exitEnterState
enum
{
    EE_DOING_NOTHING,
    EE_ENTERING,
    EE_CAMERA_FADE,
    EE_JUST_ENTERED,
    EE_JUST_ENTERED2,
};

// The DWARF makes the statics and the last few functions private; they're public here for the units that reach them
class CEntryExitManager
{
public:
    static CQuadTreeNode *mp_QuadTree;
    static CEntryExitPool *mp_poolEntryExits;
    static CEntryExit *mp_Active;
    static CEntryExit *mp_CurrentWarpEntryExit;
    static CEntryExit *ms_entryExitStack[4];
    static int32 ms_entryExitStackPosn;
    static CEntity *ms_visibleEntityList[32];
    static int32 ms_numVisibleEntities;
    static int32 ms_oldAreaCode;
    static int32 ms_exitEnterState;
    static bool ms_bDisabled;
    static bool ms_bBurglaryHousesEnabled;
    static void Init();
    static void Shutdown();
    static void ShutdownForRestart();
    static void Update();
    static void Render();
    static int32 AddOne(float px, float py, float pz, float prot, float wx, float wy, float wz, float spawnx,
                        float spawny, float spawnz, float spawnrot, int32 areacode, int32 flags, int32 extracol,
                        int32 openTime, int32 shutTime, Int32 ArgNumRandomPedsToCreate, const char *p_cTitle);
    static void DeleteOne(int32 index);
    static int32 GetEntryExitIndex(const char *pName, uint16 flagsSet, uint16 flagsClear);
    static int32 GetEnterState() { return ms_exitEnterState; }
    static CEntryExit *GetEntryExit(int32 index) { return mp_poolEntryExits->GetSlot(index); }
    static void SetEnabled(int32 index, bool enabled);
    static void SetEnabledByName(const char *p_cName, bool enabled);
    static void SetEntryExitFlag(const char *pName, uint32 flag, bool bSet);
    static void SetEntryExitFlagWithIndex(const int32 index, uint32 flag, bool bSet);
    static void DisableAllEntryExits(bool bDisable) { ms_bDisabled = bDisable; }
    static int32 FindNearestEntryExit(const CVector2D &pos, float range, int32 areaLeaving);
    static void PostEntryExitsCreation();
    static void LinkEntryExit(CEntryExit *pEntryExit);
    static bool WeAreInInteriorTransition();
    static CEntryExit *GetActive();
    static void AddEntryExitToStack(CEntryExit *pEE);
    static void ClearEntryExitStack() { ms_entryExitStackPosn = 0; }
    static void GetPositionRelativeToOutsideWorld(CVector &posn);
    static CEntity *FindNearestDoor(const CEntryExit &entryExit, float range);
    static void EnableBurglaryHouses(bool bEnable);
    static CEntryExitPool &GetEntryExitPool() { return *mp_poolEntryExits; }
    static bool Save();
    static bool Load();
    static void FindNearestDoorSectorList(CPtrList &, const CVector &, float *, CEntity **);
    static void SetAreaCodeForVisibleObjects();
    static void ResetAreaCodeForVisibleObjects();
    static void GotoEntryExit(CEntryExit *pEE);
    static void GotoEntryExitVC(const char *pName);
    static void GotoNextEntryExit();
    static void GotoPreviousEntryExit();
};
