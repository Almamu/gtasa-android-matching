// Doesn't match yet: 74 of 77 drafted functions match (with the static initializer and the array destructors); 13 of
// the unit's functions aren't drafted. Left:
// - Not drafted (the big ones and those needing more headers): GetIsLineOfSightClear (5776 bytes, the sector walk with
//   GetIsLineOfSightSectorClear inlined), ProcessLineOfSight (3688), ProcessLineOfSightSectorList (1516),
//   TriggerExplosionSectorList (2856), Process (1860), RepositionOneObject (1676), ClearExcitingStuffFromArea (804),
//   TestSphereAgainstWorld (628) and TestSphereAgainstSectorList (452, sets CColModel/CCollisionData fields directly),
//   ProcessVerticalLineSectorList_FillGlobeColPoints (520), CallOffChaseForArea (396) and its SectorListVehicles (568)
//   and SectorListPeds (364, needs the attack task headers).
// - ProcessVerticalLineSector_FillGlobeColPoints: 28 bytes over only because ProcessVerticalLineSectorList_
//   FillGlobeColPoints isn't drafted: the original passes undef for its unused refEntityPtr and pStoredPoly parameters
//   (dead argument elimination needs the callee's definition in the unit).
// - CameraToIgnoreThisObject: 4 bytes over. The case order that matches it out of line (case 0 written explicitly,
//   cases 0-3 in order) breaks its inlined copy in GetIsLineOfSightSectorListClear, so the if-chain that matches the
//   inlined copy is kept; every order of the four cases and of an if-chain was tried.
// - Add: 2 bytes over, cmp/beq where the original has cbz in the inlined CEntity::UpdateRwMatrix (a DBG_VALUE between
//   the compare and the branch? see decompiling.md 4.4); other callers of the inline match.
#include "World.h"
#include "Debug.h"
#include "Entity.h"
#include "Physical.h"
#include "Pools.h"
#include "player.h"
#include "../Animation/CutsceneMgr.h"
#include "../Buildings/IplStore.h"
#include "../Collision/ColLine.h"
#include "../Collision/ColPoint.h"
#include "../Collision/Collision.h"
#include "../Control/garages.h"
#include "../Control/pickups.h"
#include "../Objects/Object.h"
#include "../Objects/ObjectData.h"
#include "../Peds/population.h"
#include "../Weapons/ProjectileInfo.h"
#include "../Maths/Maths.h"
#include "../Maths/matrix.h"
#include "../Collision/ColSphere.h"
#include "../Collision/ColBox.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Vehicles/Vehicle.h"
#include "../Vehicles/Heli.h"
#include "../Objects/CutsceneObject.h"
#include "../Peds/copped.h"
#include "Timer.h"
#include "../Control/carctrl.h"
#include "../Peds/PedType.h"
#include "../Task/Task.h"
#include "../Task/TaskTypes.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/PlayerPed.h"
#include "Dummy.h"
#include "../Control/tag.h"
#include "../Control/pathfind.h"
#include "Fire.h"
#include "../Weapons/Weapon.h"
#include "../Weapons/WeaponInfo.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../Maths/Vector2D.h"
#include <stdio.h>

extern uint8 gCurCamColVars;

CPlayerInfo CWorld::Players[2];
uint8 CWorld::PlayerInFocus;
bool8 CWorld::bDoingCarCollisions;
bool8 CWorld::bNoMoreCollisionTorque;
bool8 CWorld::bIncludeDeadPeds;
bool8 CWorld::bIncludeCarTyres;
bool8 CWorld::bIncludeBikers;
bool8 CWorld::bForceProcessControl;
bool8 CWorld::bProcessCutsceneOnly;
bool8 CWorld::bSecondShift;
CEntity *CWorld::pIgnoreEntity;
float CWorld::fWeaponSpreadRate;
uint32 CWorld::ms_iProcessLineNumCrossings;
CVector CWorld::SnookerTableMax(2497.7925f, -1670.3999f, 13.19f);
CVector CWorld::SnookerTableMin(2495.8525f, -1671.4099f, 12.9f);
CSector CWorld::ms_aSectors[14400];
CRepeatSector CWorld::ms_aRepeatSectors[256];
CPtrListSingleLink CWorld::ms_aLodPtrLists[900];
CPtrListDoubleLink CWorld::ms_listMovingEntityPtrs;
CPtrListDoubleLink CWorld::ms_listObjectsWithControlCode;
uint16 CWorld::ms_nCurrentScanCode;
CColPoint CWorld::m_aTempColPts[32];

int FilledColPointIndex;

void CWorld::ResetLineTestOptions()
{
    bIncludeDeadPeds = false;
    bIncludeCarTyres = false;
    bIncludeBikers = false;
    pIgnoreEntity = NULL;
    fWeaponSpreadRate = 0.0f;
}

void CWorld::Initialise()
{
    bDoingCarCollisions = false;
    bNoMoreCollisionTorque = false;
    bIncludeDeadPeds = false;
    bIncludeCarTyres = false;
    bIncludeBikers = false;
    bForceProcessControl = false;
    bProcessCutsceneOnly = false;
    bSecondShift = false;
    pIgnoreEntity = NULL;
    fWeaponSpreadRate = 0.0f;
    CIplStore::Initialise();
}

void CWorld::ShutDown()
{
    CPtrNode *pNode;
    CPtrNode *pNextNode;

    CIplStore::Shutdown();

    for (int32 i = 0; i < 900; i++)
    {
        pNode = ms_aLodPtrLists[i].GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }
    }

    for (int32 i = 0; i < 256; i++)
    {
        CRepeatSector &sector = ms_aRepeatSectors[i];

        pNode = sector.GetOverlapVehiclePtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }

        pNode = sector.GetOverlapPedPtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }

        pNode = sector.GetOverlapObjectPtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }
    }

    for (int32 i = 0; i < 14400; i++)
    {
        CSector &sector = ms_aSectors[i];

        pNode = sector.GetOverlapBuildingPtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }

        pNode = sector.GetOverlapDummyPtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }

        sector.GetOverlapBuildingPtrList().Flush();
        sector.GetOverlapDummyPtrList().Flush();
    }

    for (int32 i = 0; i < 14400; i++)
    {
        CSector &sector = ms_aSectors[i];

        if (sector.GetOverlapBuildingPtrList().GetHeadPtr())
        {
            sprintf(gString, "Building overlap list %d,%d not empty\n", i % 120, i / 120);
            sector.GetOverlapBuildingPtrList().Flush();
        }
        if (sector.GetOverlapDummyPtrList().GetHeadPtr())
        {
            sprintf(gString, "Dummy overlap list %d,%d not empty\n", i % 120, i / 120);
            sector.GetOverlapDummyPtrList().Flush();
        }
    }

    for (int32 i = 0; i < 256; i++)
    {
        CRepeatSector &sector = ms_aRepeatSectors[i];

        if (sector.GetOverlapVehiclePtrList().GetHeadPtr())
        {
            sprintf(gString, "Vehicle overlap list %d,%d not empty\n", i % 120, i / 120);
            sector.GetOverlapVehiclePtrList().Flush();
        }
        if (sector.GetOverlapPedPtrList().GetHeadPtr())
        {
            sprintf(gString, "Ped overlap list %d,%d not empty\n", i % 120, i / 120);
            sector.GetOverlapPedPtrList().Flush();
        }
        if (sector.GetOverlapObjectPtrList().GetHeadPtr())
        {
            sprintf(gString, "Object overlap list %d,%d not empty\n", i % 120, i / 120);
            sector.GetOverlapObjectPtrList().Flush();
        }
    }

    ms_listMovingEntityPtrs.Flush();
    ms_listObjectsWithControlCode.Flush();

    for (UInt32 i = 0; i < 2; i++)
        Players[i].PlayerPedData.DeAllocateData();
}

void CWorld::ClearForRestart()
{
    CPtrNode *pNode;
    CPtrNode *pNextNode;

    if (CCutsceneMgr::IsCutsceneLoaded())
        CCutsceneMgr::DeleteCutsceneData();

    CProjectileInfo::RemoveAllProjectiles();

    CObject::DeleteAllTempObjects();
    CObject::DeleteAllMissionObjects();
    CPopulation::ConvertAllObjectsToDummyObjects();

    for (int32 i = 0; i < 256; i++)
    {
        CRepeatSector &sector = ms_aRepeatSectors[i];

        pNode = sector.GetOverlapPedPtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }

        pNode = sector.GetOverlapVehiclePtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }
    }

    CPickups::ReInit();

    CPools::CheckPoolsEmpty();
}

void CWorld::Add(CEntity *pEntity)
{
    pEntity->UpdateRwMatrix();
    pEntity->UpdateRwFrame();

    pEntity->Add();

    if (!pEntity->GetIsTypeBuilding() && !pEntity->GetIsTypeDummy() && !pEntity->GetIsStatic())
        ((CPhysical *)pEntity)->AddToMovingList();
}

void CWorld::Remove(CEntity *pEntity)
{
    pEntity->Remove();

    if (pEntity->GetIsPhysical())
        ((CPhysical *)pEntity)->RemoveFromMovingList();
}

bool CWorld::ProcessLineOfSightSector(CSector &sector, CRepeatSector &rsector, const CColLine &line,
                                      CColPoint &colPoint, float &fCollisionRatio, CEntity *&refEntityPtr,
                                      bool bCheckBuildings, bool bCheckVehicles, bool bCheckPeds, bool bCheckObjects,
                                      bool bCheckDummies, bool bSeeThroughStuff, bool bIgnoreSomeObjectsForCamera,
                                      bool bShootThroughStuff)
{
    float fRatio = fCollisionRatio;

    bool bDeadPeds = bIncludeDeadPeds;
    bool bBikers = bIncludeBikers;
    float fSpread = fWeaponSpreadRate;
    bIncludeDeadPeds = false;
    bIncludeBikers = false;

    fWeaponSpreadRate = 0.0f;

    if (bCheckBuildings)
    {
        ProcessLineOfSightSectorList(sector.GetOverlapBuildingPtrList(), line, colPoint, fRatio, refEntityPtr,
                                     bSeeThroughStuff, false, bShootThroughStuff);
    }

    if (fSpread > 0.0f)
        fWeaponSpreadRate = fSpread;

    if (bCheckVehicles)
    {
        ProcessLineOfSightSectorList(rsector.GetOverlapVehiclePtrList(), line, colPoint, fRatio, refEntityPtr,
                                     bSeeThroughStuff, false, bShootThroughStuff);
    }

    if (bCheckPeds)
    {
        if (bDeadPeds)
            bIncludeDeadPeds = true;
        if (bBikers)
            bIncludeBikers = true;
        ProcessLineOfSightSectorList(rsector.GetOverlapPedPtrList(), line, colPoint, fRatio, refEntityPtr,
                                     bSeeThroughStuff, false, bShootThroughStuff);
        bIncludeDeadPeds = false;
        bIncludeBikers = false;
    }

    if (bCheckObjects)
    {
        ProcessLineOfSightSectorList(rsector.GetOverlapObjectPtrList(), line, colPoint, fRatio, refEntityPtr,
                                     bSeeThroughStuff, bIgnoreSomeObjectsForCamera, bShootThroughStuff);
    }

    if (bCheckDummies)
    {
        ProcessLineOfSightSectorList(sector.GetOverlapDummyPtrList(), line, colPoint, fRatio, refEntityPtr,
                                     bSeeThroughStuff, false, bShootThroughStuff);
    }

    bIncludeDeadPeds = bDeadPeds;
    bIncludeBikers = bBikers;

    if (fRatio < fCollisionRatio)
    {
        fCollisionRatio = fRatio;
        return true;
    }
    return false;
}

bool CWorld::ProcessVerticalLine(const CVector &vecStart, float zEnd, CColPoint &colPoint, CEntity *&refEntityPtr,
                                 bool bCheckBuildings, bool bCheckVehicles, bool bCheckPeds, bool bCheckObjects,
                                 bool bCheckDummies, bool bSeeThroughStuff, CStoredCollPoly *pStoredPoly)
{
    AdvanceCurrentScanCode();

    ms_iProcessLineNumCrossings = 0;

    int32 nStartX = CMaths::Floor(vecStart.x / 50.0f + 60.0f);
    int32 nStartY = CMaths::Floor(vecStart.y / 50.0f + 60.0f);

    bool ret = ProcessVerticalLineSector(GetSector(nStartX, nStartY), GetRepeatSector(nStartX, nStartY),
                                         CColLine(vecStart, CVector(vecStart.x, vecStart.y, zEnd)), colPoint,
                                         refEntityPtr, bCheckBuildings, bCheckVehicles, bCheckPeds, bCheckObjects,
                                         bCheckDummies, bSeeThroughStuff, pStoredPoly);

    return ret;
}

bool CWorld::ProcessVerticalLine_FillGlobeColPoints(const CVector &vecStart, float zEnd, CEntity *&refEntityPtr,
                                                    bool bCheckBuildings, bool bCheckVehicles, bool bCheckPeds,
                                                    bool bCheckObjects, bool bCheckDummies, bool bSeeThroughStuff,
                                                    CStoredCollPoly *pStoredPoly)
{
    AdvanceCurrentScanCode();

    int32 nStartX = CMaths::Floor(vecStart.x / 50.0f + 60.0f);
    int32 nStartY = CMaths::Floor(vecStart.y / 50.0f + 60.0f);
    FilledColPointIndex = 0;

    return ProcessVerticalLineSector_FillGlobeColPoints(GetSector(nStartX, nStartY), GetRepeatSector(nStartX, nStartY),
                                                        CColLine(vecStart, CVector(vecStart.x, vecStart.y, zEnd)),
                                                        refEntityPtr, bCheckBuildings, bCheckVehicles, bCheckPeds,
                                                        bCheckObjects, bCheckDummies, bSeeThroughStuff, pStoredPoly);
}

bool CWorld::ProcessVerticalLineSector_FillGlobeColPoints(CSector &sector, CRepeatSector &rsector, const CColLine &Line,
                                                          CEntity *&refEntityPtr, bool bCheckBuildings,
                                                          bool bCheckVehicles, bool bCheckPeds, bool bCheckObjects,
                                                          bool bCheckDummies, bool bSeeThroughStuff,
                                                          CStoredCollPoly *pStoredPoly)
{
    float fRatio = 1.0f;
    bool result = false;
    bool collided;

    if (bCheckBuildings)
    {
        collided = ProcessVerticalLineSectorList_FillGlobeColPoints(sector.GetOverlapBuildingPtrList(), Line,
                                                                    refEntityPtr, bSeeThroughStuff, pStoredPoly);
        result |= collided;
    }

    if (bCheckVehicles)
    {
        collided = ProcessVerticalLineSectorList_FillGlobeColPoints(rsector.GetOverlapVehiclePtrList(), Line,
                                                                    refEntityPtr, bSeeThroughStuff, pStoredPoly);
        result |= collided;
    }

    if (bCheckPeds)
    {
        collided = ProcessVerticalLineSectorList_FillGlobeColPoints(rsector.GetOverlapPedPtrList(), Line, refEntityPtr,
                                                                    bSeeThroughStuff, pStoredPoly);
        result |= collided;
    }

    if (bCheckObjects)
    {
        collided = ProcessVerticalLineSectorList_FillGlobeColPoints(rsector.GetOverlapObjectPtrList(), Line,
                                                                    refEntityPtr, bSeeThroughStuff, pStoredPoly);
        result |= collided;
    }

    if (bCheckDummies)
    {
        collided = ProcessVerticalLineSectorList_FillGlobeColPoints(sector.GetOverlapDummyPtrList(), Line, refEntityPtr,
                                                                    bSeeThroughStuff, pStoredPoly);
        result |= collided;
    }

    return result;
}

bool CWorld::ProcessVerticalLineSector(CSector &sector, CRepeatSector &rsector, const CColLine &Line,
                                       CColPoint &colPoint, CEntity *&refEntityPtr, bool bCheckBuildings,
                                       bool bCheckVehicles, bool bCheckPeds, bool bCheckObjects, bool bCheckDummies,
                                       bool bSeeThroughStuff, CStoredCollPoly *pStoredPoly)
{
    float fRatio = 1.0f;

    if (bCheckBuildings)
    {
        ProcessVerticalLineSectorList(sector.GetOverlapBuildingPtrList(), Line, colPoint, fRatio, refEntityPtr,
                                      bSeeThroughStuff, pStoredPoly);
    }

    if (bCheckVehicles)
    {
        ProcessVerticalLineSectorList(rsector.GetOverlapVehiclePtrList(), Line, colPoint, fRatio, refEntityPtr,
                                      bSeeThroughStuff, pStoredPoly);
    }

    if (bCheckPeds)
    {
        ProcessVerticalLineSectorList(rsector.GetOverlapPedPtrList(), Line, colPoint, fRatio, refEntityPtr,
                                      bSeeThroughStuff, pStoredPoly);
    }

    if (bCheckObjects)
    {
        ProcessVerticalLineSectorList(rsector.GetOverlapObjectPtrList(), Line, colPoint, fRatio, refEntityPtr,
                                      bSeeThroughStuff, pStoredPoly);
    }

    if (bCheckDummies)
    {
        ProcessVerticalLineSectorList(sector.GetOverlapDummyPtrList(), Line, colPoint, fRatio, refEntityPtr,
                                      bSeeThroughStuff, pStoredPoly);
    }

    return fRatio < 1.0f;
}

bool CWorld::ProcessVerticalLineSectorList(CPtrList &list, const CColLine &Line, CColPoint &colPoint,
                                           float &fCollisionRatio, CEntity *&refEntityPtr, bool bSeeThroughStuff,
                                           CStoredCollPoly *pStoredPoly)
{
    float fRatio = fCollisionRatio;

    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        CEntity *pEntity9 = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity9->GetScanCode() != GetCurrentScanCode() && pEntity9->GetUsesCollision() &&
            pEntity9 != pIgnoreEntity)
        {
            pEntity9->SetScanCode(GetCurrentScanCode());

            if (CCollision::ProcessVerticalLine(Line, pEntity9->GetMatrix(), pEntity9->GetColModel(), colPoint, fRatio,
                                                bSeeThroughStuff, false, pStoredPoly))
            {
                refEntityPtr = pEntity9;
                ms_iProcessLineNumCrossings += CCollision::ms_iProcessLineNumCrossings;
            }
        }
    }

    if (fRatio < fCollisionRatio)
    {
        fCollisionRatio = fRatio;
        return true;
    }

    return false;
}

void CWorld::TriggerExplosion(const CVector &vecPosition, float fEffectRadius, float fImpulseMagnitude,
                              CEntity *pExplodingEntity, CEntity *pExplosionOwner, bool BlowUpQuick,
                              float DamagePercentage)
{
    int32 nLeft = CMaths::Floor((vecPosition.x - fEffectRadius) / 50.0f + 60.0f);
    int32 nBottom = CMaths::Floor((vecPosition.y - fEffectRadius) / 50.0f + 60.0f);
    int32 nRight = CMaths::Floor((vecPosition.x + fEffectRadius) / 50.0f + 60.0f);
    int32 nTop = CMaths::Floor((vecPosition.y + fEffectRadius) / 50.0f + 60.0f);

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            CRepeatSector &rsector = GetRepeatSector(x, y);

            TriggerExplosionSectorList(rsector.GetOverlapVehiclePtrList(), vecPosition, fEffectRadius,
                                       fImpulseMagnitude, pExplodingEntity, pExplosionOwner, BlowUpQuick,
                                       DamagePercentage);
            TriggerExplosionSectorList(rsector.GetOverlapPedPtrList(), vecPosition, fEffectRadius, fImpulseMagnitude,
                                       pExplodingEntity, pExplosionOwner, BlowUpQuick, DamagePercentage);
            TriggerExplosionSectorList(rsector.GetOverlapObjectPtrList(), vecPosition, fEffectRadius, fImpulseMagnitude,
                                       pExplodingEntity, pExplosionOwner, BlowUpQuick, DamagePercentage);
        }
    }
}

void CWorld::CastShadow(float xmin, float ymin, float xmax, float ymax)
{
    int32 nLeft = MAX((int32)CMaths::Floor(xmin / 50.0f + 60.0f), 0);
    int32 nBottom = MAX((int32)CMaths::Floor(ymin / 50.0f + 60.0f), 0);
    int32 nRight = MIN((int32)CMaths::Floor(xmax / 50.0f + 60.0f), 120);
    int32 nTop = MIN((int32)CMaths::Floor(ymax / 50.0f + 60.0f), 120);

    AdvanceCurrentScanCode();

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            CSector &sector = GetSector(x, y);

            CastShadowSectorList(sector.GetOverlapBuildingPtrList(), xmin, ymin, xmax, ymax);
        }
    }
}

void CWorld::CastShadowSectorList(CPtrList &list, float xmin, float ymin, float xmax, float ymax)
{
    CPtrNode *pNode = list.GetHeadPtr();

    while (pNode)
    {
        CEntity *pEntity10 = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity10->GetScanCode() != GetCurrentScanCode() && pEntity10->GetUsesCollision())
        {
            pEntity10->SetScanCode(GetCurrentScanCode());
        }
    }
}

void CWorld::ProcessForAnimViewer()
{
    CPtrNode *pNode = ms_listMovingEntityPtrs.GetHeadPtr();
    CEntity *pEntity;

    while (pNode)
    {
        pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (!pEntity->m_nFlags.bRemoveFromWorld)
        {
            pEntity->UpdateAnim();
            pEntity->UpdateRwMatrix();
            pEntity->UpdateRwFrame();
        }
    }
}

float WORLD_PLAYER_SHIFT_DAMPING = 0.707f;

void CWorld::ProcessAttachedEntities()
{
    CVehiclePool &VehPool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = VehPool.GetSize();
    while (i--)
    {
        pVehicle = VehPool.GetSlot(i);

        if (pVehicle && pVehicle->m_pAttachToEntity)
        {
            pVehicle->m_pNOCollisionVehicle = pVehicle->m_pAttachToEntity;
            pVehicle->PositionAttachedEntity();
            pVehicle->UpdateRwMatrix();
            pVehicle->UpdateRwFrame();
        }
    }

    CObjectPool &ObjPool = CPools::GetObjectPool();
    CObject *pObject;
    i = ObjPool.GetSize();
    while (i--)
    {
        pObject = ObjPool.GetSlot(i);

        if (pObject && pObject->m_pAttachToEntity)
        {
            Remove(pObject);

            pObject->PositionAttachedEntity();
            pObject->UpdateRwMatrix();
            pObject->UpdateRwFrame();

            Add(pObject);
        }
    }
}

void CWorld::ProcessPedsAfterPreRender()
{
    if (CTimer::bSkipProcessThisFrame)
        return;

    CPtrNode *pNode = ms_listMovingEntityPtrs.GetHeadPtr();
    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetType() == ENTITY_TYPE_PED)
        {
            CPed *pPed = (CPed *)pEntity;
            pPed->GetPedIntelligence()->ProcessAfterPreRender();
        }
    }
}

void CWorld::ClearScanCodes()
{
    for (int32 i = 0; i < 14400; i++)
    {
        CSector &sector = ms_aSectors[i];

        CPtrNode *pNode = sector.GetOverlapBuildingPtrList().GetHeadPtr();
        while (pNode)
        {
            ((CEntity *)pNode->GetPtr())->SetScanCode(0);
            pNode = pNode->GetNextPtr();
        }

        pNode = sector.GetOverlapDummyPtrList().GetHeadPtr();
        while (pNode)
        {
            ((CEntity *)pNode->GetPtr())->SetScanCode(0);
            pNode = pNode->GetNextPtr();
        }
    }

    for (int32 i = 0; i < 256; i++)
    {
        CRepeatSector &rsector = ms_aRepeatSectors[i];

        CPtrNode *pNode = rsector.GetOverlapVehiclePtrList().GetHeadPtr();
        while (pNode)
        {
            ((CEntity *)pNode->GetPtr())->SetScanCode(0);
            pNode = pNode->GetNextPtr();
        }

        pNode = rsector.GetOverlapPedPtrList().GetHeadPtr();
        while (pNode)
        {
            ((CEntity *)pNode->GetPtr())->SetScanCode(0);
            pNode = pNode->GetNextPtr();
        }

        pNode = rsector.GetOverlapObjectPtrList().GetHeadPtr();
        while (pNode)
        {
            ((CEntity *)pNode->GetPtr())->SetScanCode(0);
            pNode = pNode->GetNextPtr();
        }
    }
}

bool CWorld::GetIsLineOfSightSectorClear(CSector &sector, CRepeatSector &rsector, const CColLine &line,
                                         bool bCheckBuildings, bool bCheckVehicles, bool bCheckPeds, bool bCheckObjects,
                                         bool bCheckDummies, bool bSeeThroughStuff, bool bIgnoreSomeObjectsForCamera)
{
    if (bCheckBuildings)
    {
        if (!GetIsLineOfSightSectorListClear(sector.GetOverlapBuildingPtrList(), line, bSeeThroughStuff, false))
            return false;
    }

    if (bCheckVehicles)
    {
        if (!GetIsLineOfSightSectorListClear(rsector.GetOverlapVehiclePtrList(), line, bSeeThroughStuff, false))
            return false;
    }

    if (bCheckPeds)
    {
        if (!GetIsLineOfSightSectorListClear(rsector.GetOverlapPedPtrList(), line, bSeeThroughStuff, false))
            return false;
    }

    if (bCheckObjects)
    {
        if (!GetIsLineOfSightSectorListClear(rsector.GetOverlapObjectPtrList(), line, bSeeThroughStuff,
                                             bIgnoreSomeObjectsForCamera))
            return false;
    }

    if (bCheckDummies)
    {
        if (!GetIsLineOfSightSectorListClear(sector.GetOverlapDummyPtrList(), line, bSeeThroughStuff, false))
            return false;
    }

    return true;
}

bool CWorld::GetIsLineOfSightSectorListClear(CPtrList &list, const CColLine &line, bool bSeeThroughStuff,
                                             bool bIgnoreSomeObjectsForCamera)
{
    CPtrNode *pNode = list.GetHeadPtr();

    while (pNode)
    {
        CEntity *pEntity7 = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity7->GetScanCode() != GetCurrentScanCode() && pEntity7->GetUsesCollision())
        {
            pEntity7->SetScanCode(GetCurrentScanCode());

            if (pEntity7 != pIgnoreEntity)
            {
                if (!(bIgnoreSomeObjectsForCamera && CameraToIgnoreThisObject(pEntity7)))
                {
                    if (CCollision::TestLineOfSight(line, pEntity7->GetMatrix(), pEntity7->GetColModel(),
                                                    bSeeThroughStuff, false))
                        return false;
                }
            }
        }
    }

    return true;
}

void CWorld::FindObjectsInRange(const CVector &Coors, float Range, bool Dist2D, Int16 *pNum, Int16 MaxNum,
                                CEntity **ppResults, bool bCheckBuildings, bool bCheckVehicles, bool bCheckPeds,
                                bool bCheckObjects, bool bCheckDummies)
{
    int32 nLeft = CMaths::Floor((Coors.x - Range) / 50.0f + 60.0f);
    int32 nBottom = CMaths::Floor((Coors.y - Range) / 50.0f + 60.0f);
    int32 nRight = CMaths::Floor((Coors.x + Range) / 50.0f + 60.0f);
    int32 nTop = CMaths::Floor((Coors.y + Range) / 50.0f + 60.0f);

    AdvanceCurrentScanCode();

    *pNum = 0;

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            CSector &sector = GetSector(x, y);
            CRepeatSector &rsector = GetRepeatSector(x, y);

            if (bCheckBuildings == true)
            {
                FindObjectsInRangeSectorList(sector.GetOverlapBuildingPtrList(), Coors, Range, Dist2D, pNum, MaxNum,
                                             ppResults);
            }
            if (bCheckVehicles == true)
            {
                FindObjectsInRangeSectorList(rsector.GetOverlapVehiclePtrList(), Coors, Range, Dist2D, pNum, MaxNum,
                                             ppResults);
            }
            if (bCheckPeds == true)
            {
                FindObjectsInRangeSectorList(rsector.GetOverlapPedPtrList(), Coors, Range, Dist2D, pNum, MaxNum,
                                             ppResults);
            }
            if (bCheckObjects == true)
            {
                FindObjectsInRangeSectorList(rsector.GetOverlapObjectPtrList(), Coors, Range, Dist2D, pNum, MaxNum,
                                             ppResults);
            }
            if (bCheckDummies == true)
            {
                FindObjectsInRangeSectorList(sector.GetOverlapDummyPtrList(), Coors, Range, Dist2D, pNum, MaxNum,
                                             ppResults);
            }
        }
    }
}

void CWorld::FindObjectsInRangeSectorList(CPtrList &list, const CVector &Coors, float Range, bool Dist2D, Int16 *pNum,
                                          Int16 MaxNum, CEntity **ppResults)
{
    float Distance;
    CVector Diff;

    Range = Range * Range;

    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        CEntity *pEntity11 = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity11->GetScanCode() != GetCurrentScanCode())
        {
            pEntity11->SetScanCode(GetCurrentScanCode());

            Diff = Coors - pEntity11->GetPosition();

            if (Dist2D)
                Distance = Diff.Magnitude2DSqr();
            else
                Distance = Diff.MagnitudeSqr();

            if (Distance < Range && *pNum < MaxNum)
            {
                if (ppResults)
                    ppResults[*pNum] = pEntity11;

                (*pNum)++;
            }
        }
    }
}

void CWorld::FindObjectsOfTypeInRange(uint32 ModelIndx, const CVector &Coors, float Range, bool Dist2D, Int16 *pNum,
                                      Int16 MaxNum, CEntity **ppResults, bool bCheckBuildings, bool bCheckVehicles,
                                      bool bCheckPeds, bool bCheckObjects, bool bCheckDummies)
{
    int32 nLeft = CMaths::Floor((Coors.x - Range) / 50.0f + 60.0f);
    int32 nBottom = CMaths::Floor((Coors.y - Range) / 50.0f + 60.0f);
    int32 nRight = CMaths::Floor((Coors.x + Range) / 50.0f + 60.0f);
    int32 nTop = CMaths::Floor((Coors.y + Range) / 50.0f + 60.0f);

    AdvanceCurrentScanCode();

    *pNum = 0;

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            CSector &sector = GetSector(x, y);
            CRepeatSector &rsector = GetRepeatSector(x, y);

            if (bCheckBuildings == true)
            {
                FindObjectsOfTypeInRangeSectorList(ModelIndx, sector.GetOverlapBuildingPtrList(), Coors, Range, Dist2D,
                                                   pNum, MaxNum, ppResults);
            }
            if (bCheckVehicles == true)
            {
                FindObjectsOfTypeInRangeSectorList(ModelIndx, rsector.GetOverlapVehiclePtrList(), Coors, Range, Dist2D,
                                                   pNum, MaxNum, ppResults);
            }
            if (bCheckPeds == true)
            {
                FindObjectsOfTypeInRangeSectorList(ModelIndx, rsector.GetOverlapPedPtrList(), Coors, Range, Dist2D,
                                                   pNum, MaxNum, ppResults);
            }
            if (bCheckObjects == true)
            {
                FindObjectsOfTypeInRangeSectorList(ModelIndx, rsector.GetOverlapObjectPtrList(), Coors, Range, Dist2D,
                                                   pNum, MaxNum, ppResults);
            }
            if (bCheckDummies == true)
            {
                FindObjectsOfTypeInRangeSectorList(ModelIndx, sector.GetOverlapDummyPtrList(), Coors, Range, Dist2D,
                                                   pNum, MaxNum, ppResults);
            }
        }
    }
}

void CWorld::FindLodOfTypeInRange(uint32 ModelIndx, const CVector &Coors, float Range, bool Dist2D, Int16 *pNum,
                                  Int16 MaxNum, CEntity **ppResults)
{
    int32 nLeft = (Coors.x - Range) / 200.0f + 15.0f;
    int32 nBottom = (Coors.y - Range) / 200.0f + 15.0f;
    int32 nRight = (Coors.x + Range) / 200.0f + 15.0f;
    int32 nTop = (Coors.y + Range) / 200.0f + 15.0f;

    AdvanceCurrentScanCode();

    *pNum = 0;

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            FindObjectsOfTypeInRangeSectorList(ModelIndx, GetLodPtrList(x, y), Coors, Range, Dist2D, pNum, MaxNum,
                                               ppResults);
        }
    }
}

void CWorld::FindObjectsOfTypeInRangeSectorList(uint32 ModelIndx, CPtrList &list, const CVector &Coors, float Range,
                                                bool Dist2D, Int16 *pNum, Int16 MaxNum, CEntity **ppResults)
{
    float Distance;
    CVector Diff;

    Range = Range * Range;

    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        CEntity *pEntity11 = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity11->GetScanCode() != GetCurrentScanCode())
        {
            pEntity11->SetScanCode(GetCurrentScanCode());

            if (pEntity11->GetModelIndex() == ModelIndx)
            {
                Diff = Coors - pEntity11->GetPosition();

                if (Dist2D)
                    Distance = Diff.Magnitude2DSqr();
                else
                    Distance = Diff.MagnitudeSqr();

                if (Distance < Range && *pNum < MaxNum)
                {
                    if (ppResults)
                        ppResults[*pNum] = pEntity11;

                    (*pNum)++;
                }
            }
        }
    }
}

void CWorld::FindObjectsKindaColliding(const CVector &Coors, float Range, bool Dist2D, Int16 *pNum, Int16 MaxNum,
                                       CEntity **ppResults, bool bCheckBuildings, bool bCheckVehicles, bool bCheckPeds,
                                       bool bCheckObjects, bool bCheckDummies)
{
    int32 nLeft = CMaths::Floor((Coors.x - Range) / 50.0f + 60.0f);
    int32 nBottom = CMaths::Floor((Coors.y - Range) / 50.0f + 60.0f);
    int32 nRight = CMaths::Floor((Coors.x + Range) / 50.0f + 60.0f);
    int32 nTop = CMaths::Floor((Coors.y + Range) / 50.0f + 60.0f);

    AdvanceCurrentScanCode();

    *pNum = 0;

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            CSector &sector = GetSector(x, y);
            CRepeatSector &rsector = GetRepeatSector(x, y);

            if (bCheckBuildings == true)
            {
                FindObjectsKindaCollidingSectorList(sector.GetOverlapBuildingPtrList(), Coors, Range, Dist2D, pNum,
                                                    MaxNum, ppResults);
            }
            if (bCheckVehicles == true)
            {
                FindObjectsKindaCollidingSectorList(rsector.GetOverlapVehiclePtrList(), Coors, Range, Dist2D, pNum,
                                                    MaxNum, ppResults);
            }
            if (bCheckPeds == true)
            {
                FindObjectsKindaCollidingSectorList(rsector.GetOverlapPedPtrList(), Coors, Range, Dist2D, pNum, MaxNum,
                                                    ppResults);
            }
            if (bCheckObjects == true)
            {
                FindObjectsKindaCollidingSectorList(rsector.GetOverlapObjectPtrList(), Coors, Range, Dist2D, pNum,
                                                    MaxNum, ppResults);
            }
            if (bCheckDummies == true)
            {
                FindObjectsKindaCollidingSectorList(sector.GetOverlapDummyPtrList(), Coors, Range, Dist2D, pNum, MaxNum,
                                                    ppResults);
            }
        }
    }
}

void CWorld::FindObjectsKindaCollidingSectorList(CPtrList &list, const CVector &Coors, float Range, bool Dist2D,
                                                 Int16 *pNum, Int16 MaxNum, CEntity **ppResults)
{
    float Distance;
    CVector Diff;

    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        CEntity *pEntity11 = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity11->GetScanCode() != GetCurrentScanCode())
        {
            pEntity11->SetScanCode(GetCurrentScanCode());

            Diff = Coors - pEntity11->GetBoundCentre();

            if (Dist2D)
                Distance = Diff.Magnitude2D();
            else
                Distance = Diff.Magnitude();

            {
                float Temp = pEntity11->GetBoundRadius();
                if (Distance < Temp + Range)
                {
                    if (*pNum < MaxNum)
                    {
                        if (ppResults)
                            ppResults[*pNum] = pEntity11;

                        (*pNum)++;
                    }
                }
            }
        }
    }
}

void CWorld::FindObjectsIntersectingCube(const CVector &CoorsMin, const CVector &CoorsMax, Int16 *pNum, Int16 MaxNum,
                                         CEntity **ppResults, bool bCheckBuildings, bool bCheckVehicles,
                                         bool bCheckPeds, bool bCheckObjects, bool bCheckDummies)
{
    int32 nLeft = CMaths::Floor(CoorsMin.x / 50.0f + 60.0f);
    int32 nBottom = CMaths::Floor(CoorsMin.y / 50.0f + 60.0f);
    int32 nRight = CMaths::Floor(CoorsMax.x / 50.0f + 60.0f);
    int32 nTop = CMaths::Floor(CoorsMax.y / 50.0f + 60.0f);

    AdvanceCurrentScanCode();

    *pNum = 0;

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            CSector &sector = GetSector(x, y);
            CRepeatSector &rsector = GetRepeatSector(x, y);

            if (bCheckBuildings == true)
            {
                FindObjectsIntersectingCubeSectorList(sector.GetOverlapBuildingPtrList(), CoorsMin, CoorsMax, pNum,
                                                      MaxNum, ppResults);
            }
            if (bCheckVehicles == true)
            {
                FindObjectsIntersectingCubeSectorList(rsector.GetOverlapVehiclePtrList(), CoorsMin, CoorsMax, pNum,
                                                      MaxNum, ppResults);
            }
            if (bCheckPeds == true)
            {
                FindObjectsIntersectingCubeSectorList(rsector.GetOverlapPedPtrList(), CoorsMin, CoorsMax, pNum, MaxNum,
                                                      ppResults);
            }
            if (bCheckObjects == true)
            {
                FindObjectsIntersectingCubeSectorList(rsector.GetOverlapObjectPtrList(), CoorsMin, CoorsMax, pNum,
                                                      MaxNum, ppResults);
            }
            if (bCheckDummies == true)
            {
                FindObjectsIntersectingCubeSectorList(sector.GetOverlapDummyPtrList(), CoorsMin, CoorsMax, pNum, MaxNum,
                                                      ppResults);
            }
        }
    }
}

void CWorld::FindObjectsIntersectingCubeSectorList(CPtrList &list, const CVector &CoorsMin, const CVector &CoorsMax,
                                                   Int16 *pNum, Int16 MaxNum, CEntity **ppResults)
{
    CVector Diff;
    CEntity *pEntity;

    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != GetCurrentScanCode())
        {
            pEntity->SetScanCode(GetCurrentScanCode());

            if (pEntity->GetPosition().x + pEntity->GetBoundRadius() >= CoorsMin.x &&
                pEntity->GetPosition().x - pEntity->GetBoundRadius() <= CoorsMax.x &&
                pEntity->GetPosition().y + pEntity->GetBoundRadius() >= CoorsMin.y &&
                pEntity->GetPosition().y - pEntity->GetBoundRadius() <= CoorsMax.y &&
                pEntity->GetPosition().z + pEntity->GetBoundRadius() >= CoorsMin.z &&
                pEntity->GetPosition().z - pEntity->GetBoundRadius() <= CoorsMax.z)
            {
                if (*pNum < MaxNum)
                {
                    if (ppResults)
                        ppResults[*pNum] = pEntity;

                    (*pNum)++;
                }
            }
        }
    }
}

void CWorld::FindObjectsIntersectingAngledCollisionBox(const CBox &Box, const CMatrix &RotationOfBoxMatrix,
                                                       const CVector &BoxCentre, float MinX, float MinY, float MaxX,
                                                       float MaxY, Int16 *pNum, Int16 MaxNum, CEntity **ppResults,
                                                       bool bCheckBuildings, bool bCheckVehicles, bool bCheckPeds,
                                                       bool bCheckObjects, bool bCheckDummies)
{
    int32 nLeft, nBottom, nRight, nTop;
    int32 y, x;

    nLeft = CMaths::Floor(MinX / 50.0f + 60.0f);
    nBottom = CMaths::Floor(MinY / 50.0f + 60.0f);
    nRight = CMaths::Floor(MaxX / 50.0f + 60.0f);
    nTop = CMaths::Floor(MaxY / 50.0f + 60.0f);

    AdvanceCurrentScanCode();

    *pNum = 0;

    for (y = nBottom; y <= nTop; y++)
    {
        for (x = nLeft; x <= nRight; x++)
        {
            CSector &sector = GetSector(x, y);
            CRepeatSector &rsector = GetRepeatSector(x, y);

            if (bCheckBuildings == true)
            {
                FindObjectsIntersectingAngledCollisionBoxSectorList(
                    sector.GetOverlapBuildingPtrList(), Box, RotationOfBoxMatrix, BoxCentre, pNum, MaxNum, ppResults);
            }
            if (bCheckVehicles == true)
            {
                FindObjectsIntersectingAngledCollisionBoxSectorList(
                    rsector.GetOverlapVehiclePtrList(), Box, RotationOfBoxMatrix, BoxCentre, pNum, MaxNum, ppResults);
            }
            if (bCheckPeds == true)
            {
                FindObjectsIntersectingAngledCollisionBoxSectorList(
                    rsector.GetOverlapPedPtrList(), Box, RotationOfBoxMatrix, BoxCentre, pNum, MaxNum, ppResults);
            }
            if (bCheckObjects == true)
            {
                FindObjectsIntersectingAngledCollisionBoxSectorList(
                    rsector.GetOverlapObjectPtrList(), Box, RotationOfBoxMatrix, BoxCentre, pNum, MaxNum, ppResults);
            }
            if (bCheckDummies == true)
            {
                FindObjectsIntersectingAngledCollisionBoxSectorList(
                    sector.GetOverlapDummyPtrList(), Box, RotationOfBoxMatrix, BoxCentre, pNum, MaxNum, ppResults);
            }
        }
    }
}

void CWorld::FindObjectsIntersectingAngledCollisionBoxSectorList(CPtrList &list, const CBox &Box,
                                                                 const CMatrix &RotationOfBoxMatrix,
                                                                 const CVector &BoxCentre, Int16 *pNum, Int16 MaxNum,
                                                                 CEntity **ppResults)
{
    CEntity *pEntity;
    CColSphere Sphere;

    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != GetCurrentScanCode())
        {
            pEntity->SetScanCode(GetCurrentScanCode());

            Sphere.m_vecCentre = pEntity->GetPosition();
            Sphere.m_fRadius = pEntity->GetBoundRadius();
            Sphere.m_vecCentre -= BoxCentre;

            Sphere.m_vecCentre = Multiply3x3(Sphere.m_vecCentre, RotationOfBoxMatrix);

            if (CCollision::TestSphereBox(Sphere, Box))
            {
                if (*pNum < MaxNum)
                {
                    if (ppResults)
                        ppResults[*pNum] = pEntity;

                    (*pNum)++;
                }
            }
        }
    }
}

void CWorld::FindMissionEntitiesIntersectingCube(const CVector &CoorsMin, const CVector &CoorsMax, Int16 *pNum,
                                                 Int16 MaxNum, CEntity **ppResults, bool bCheckVehicles,
                                                 bool bCheckPeds, bool bCheckObjects)
{
    int32 nLeft = CMaths::Floor(CoorsMin.x / 50.0f + 60.0f);
    int32 nBottom = CMaths::Floor(CoorsMin.y / 50.0f + 60.0f);
    int32 nRight = CMaths::Floor(CoorsMax.x / 50.0f + 60.0f);
    int32 nTop = CMaths::Floor(CoorsMax.y / 50.0f + 60.0f);

    AdvanceCurrentScanCode();

    *pNum = 0;

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            CRepeatSector &rsector = GetRepeatSector(x, y);

            if (bCheckVehicles == true)
            {
                FindMissionEntitiesIntersectingCubeSectorList(rsector.GetOverlapVehiclePtrList(), CoorsMin, CoorsMax,
                                                              pNum, MaxNum, ppResults, true, false, false);
            }
            if (bCheckPeds == true)
            {
                FindMissionEntitiesIntersectingCubeSectorList(rsector.GetOverlapPedPtrList(), CoorsMin, CoorsMax, pNum,
                                                              MaxNum, ppResults, false, true, false);
            }
            if (bCheckObjects == true)
            {
                FindMissionEntitiesIntersectingCubeSectorList(rsector.GetOverlapObjectPtrList(), CoorsMin, CoorsMax,
                                                              pNum, MaxNum, ppResults, false, false, true);
            }
        }
    }
}

void CWorld::FindMissionEntitiesIntersectingCubeSectorList(CPtrList &list, const CVector &CoorsMin,
                                                           const CVector &CoorsMax, Int16 *pNum, Int16 MaxNum,
                                                           CEntity **ppResults, bool EntitiesAreVehicles,
                                                           bool EntitiesArePeds, bool EntitiesAreObjects)
{
    CVector Diff;
    CEntity *pEntity;
    Bool8 IsAMissionEntity;

    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != GetCurrentScanCode())
        {
            pEntity->SetScanCode(GetCurrentScanCode());

            IsAMissionEntity = FALSE;
            if (EntitiesAreVehicles)
            {
                if (((CVehicle *)pEntity)->GetVehicleCreatedBy() == 2 /* MISSION_VEHICLE */)
                    IsAMissionEntity = TRUE;
            }
            else if (EntitiesArePeds)
            {
                if (((CPed *)pEntity)->GetCharCreatedBy() == MISSION_CHAR)
                    IsAMissionEntity = TRUE;
            }
            else
            {
                if (((CObject *)pEntity)->ObjectCreatedBy == MISSION_OBJECT ||
                    ((CObject *)pEntity)->ObjectCreatedBy == 6)
                    IsAMissionEntity = TRUE;
            }

            if (IsAMissionEntity)
            {
                if (pEntity->GetPosition().x + pEntity->GetBoundRadius() >= CoorsMin.x &&
                    pEntity->GetPosition().x - pEntity->GetBoundRadius() <= CoorsMax.x &&
                    pEntity->GetPosition().y + pEntity->GetBoundRadius() >= CoorsMin.y &&
                    pEntity->GetPosition().y - pEntity->GetBoundRadius() <= CoorsMax.y &&
                    pEntity->GetPosition().z + pEntity->GetBoundRadius() >= CoorsMin.z &&
                    pEntity->GetPosition().z - pEntity->GetBoundRadius() <= CoorsMax.z)
                {
                    if (*pNum < MaxNum)
                    {
                        if (ppResults)
                            ppResults[*pNum] = pEntity;

                        (*pNum)++;
                    }
                }
            }
        }
    }
}

CEntity *CWorld::FindNearestObjectOfType(Int32 ModelIndex, const CVector &Coors, float Range, bool Dist2D,
                                         bool bCheckBuildings, bool bCheckVehicles, bool bCheckPeds, bool bCheckObjects,
                                         bool bCheckDummies)
{
    int32 nLeft = CMaths::Floor((Coors.x - Range) / 50.0f + 60.0f);
    int32 nBottom = CMaths::Floor((Coors.y - Range) / 50.0f + 60.0f);
    int32 nRight = CMaths::Floor((Coors.x + Range) / 50.0f + 60.0f);
    int32 nTop = CMaths::Floor((Coors.y + Range) / 50.0f + 60.0f);

    AdvanceCurrentScanCode();

    CEntity *pResult = NULL;
    float NearestDist = Range;

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            CSector &sector = GetSector(x, y);
            CRepeatSector &rsector = GetRepeatSector(x, y);

            if (bCheckBuildings == true)
            {
                FindNearestObjectOfTypeSectorList(ModelIndex, sector.GetOverlapBuildingPtrList(), Coors, Range, Dist2D,
                                                  &pResult, &NearestDist);
            }
            if (bCheckVehicles == true)
            {
                FindNearestObjectOfTypeSectorList(ModelIndex, rsector.GetOverlapVehiclePtrList(), Coors, Range, Dist2D,
                                                  &pResult, &NearestDist);
            }
            if (bCheckPeds == true)
            {
                FindNearestObjectOfTypeSectorList(ModelIndex, rsector.GetOverlapPedPtrList(), Coors, Range, Dist2D,
                                                  &pResult, &NearestDist);
            }
            if (bCheckObjects == true)
            {
                FindNearestObjectOfTypeSectorList(ModelIndex, rsector.GetOverlapObjectPtrList(), Coors, Range, Dist2D,
                                                  &pResult, &NearestDist);
            }
            if (bCheckDummies == true)
            {
                FindNearestObjectOfTypeSectorList(ModelIndex, sector.GetOverlapDummyPtrList(), Coors, Range, Dist2D,
                                                  &pResult, &NearestDist);
            }
        }
    }

    return pResult;
}

void CWorld::FindNearestObjectOfTypeSectorList(Int32 ModelIndex, CPtrList &list, const CVector &Coors, float Range,
                                               bool Dist2D, CEntity **ppResult, float *pNearestDist)
{
    float Distance;
    CVector Diff;

    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != GetCurrentScanCode())
        {
            pEntity->SetScanCode(GetCurrentScanCode());

            if (pEntity->GetModelIndex() == ModelIndex || ModelIndex < 0)
            {
                Diff = Coors - pEntity->GetPosition();

                if (Dist2D)
                    Distance = Diff.Magnitude2D();
                else
                    Distance = Diff.Magnitude();

                if (Distance < *pNearestDist)
                {
                    *pNearestDist = Distance;
                    *ppResult = pEntity;
                }
            }
        }
    }
}

float CWorld::FindGroundZForCoord(float x, float y)
{
    CVector TestCoors;
    CColPoint TestColPoint;
    CEntity *TestEntity;
    bool ReturnValue;

    TestCoors.x = x;
    TestCoors.y = y;
    TestCoors.z = 1000.0f;

    ReturnValue = ProcessVerticalLine(TestCoors, -1000.0f, TestColPoint, TestEntity, true, false, false, false, true,
                                      false, NULL);

    if (ReturnValue == false)
        return 20.0f;

    return TestColPoint.m_vecPosition.z;
}

float CWorld::FindGroundZFor3DCoord(float x, float y, float z, bool *pBool, CEntity **ppEnt)
{
    CVector TestCoors;
    CColPoint TestColPoint;
    CEntity *TestEntity;
    bool ReturnValue;

    TestCoors = CVector(x, y, z);

    ReturnValue = ProcessVerticalLine(TestCoors, -1000.0f, TestColPoint, TestEntity, true, false, false, false, false,
                                      false, NULL);

    if (ReturnValue == false)
    {
        if (pBool)
            *pBool = false;
        if (ppEnt)
            *ppEnt = NULL;
        return 0.0f;
    }
    else
    {
        if (pBool)
            *pBool = true;
        if (ppEnt)
            *ppEnt = TestEntity;
        return TestColPoint.m_vecPosition.z;
    }
}

float CWorld::FindRoofZFor3DCoord(float x, float y, float z, bool *pBool)
{
    CVector TestCoors;
    CColPoint TestColPoint;
    CEntity *TestEntity;
    bool ReturnValue;

    TestCoors = CVector(x, y, z);

    ReturnValue =
        ProcessVerticalLine(TestCoors, 1000.0f, TestColPoint, TestEntity, true, false, false, false, true, false, NULL);

    if (ReturnValue == false)
    {
        if (pBool)
            *pBool = false;
        return 20.0f;
    }
    else
    {
        if (pBool)
            *pBool = true;
        return TestColPoint.m_vecPosition.z;
    }
}

float CWorld::FindLowestZForCoord(float x, float y)
{
    CVector TestCoors;
    CColPoint TestColPoint;
    CEntity *TestEntity;
    bool ReturnValue;

    TestCoors.x = x;
    TestCoors.y = y;
    TestCoors.z = -1000.0f;

    ReturnValue =
        ProcessVerticalLine(TestCoors, 1000.0f, TestColPoint, TestEntity, true, false, false, false, true, false, NULL);

    if (ReturnValue == false)
        return 20.0f;

    return TestColPoint.m_vecPosition.z;
}

void CWorld::CheckBlockListIntegrity()
{
}

void CWorld::RemoveReferencesToDeletedObject(CEntity *pToBeDeletedEntity)
{
    CPedPool &PedPool = CPools::GetPedPool();
    CPed *pPed;
    int32 i = PedPool.GetSize();
    while (i--)
    {
        pPed = PedPool.GetSlot(i);

        if (pPed && pPed != pToBeDeletedEntity)
        {
            pPed->RemoveRefsToEntity(pToBeDeletedEntity);

            if (pPed->m_pGroundPhysical == pToBeDeletedEntity)
                pPed->m_pGroundPhysical = NULL;
        }
    }

    CVehiclePool &VehPool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    i = VehPool.GetSize();
    while (i--)
    {
        pVehicle = VehPool.GetSlot(i);

        if (pVehicle && pVehicle != pToBeDeletedEntity)
        {
            pVehicle->RemoveRefsToEntity(pToBeDeletedEntity);
            pVehicle->RemoveRefsToVehicle(pToBeDeletedEntity);
        }
    }

    CObjectPool &ObjPool = CPools::GetObjectPool();
    CObject *pObject;
    i = ObjPool.GetSize();
    while (i--)
    {
        pObject = ObjPool.GetSlot(i);

        if (pObject && pObject != pToBeDeletedEntity)
        {
            pObject->RemoveRefsToEntity(pToBeDeletedEntity);
        }
    }
}

void CWorld::SetPedsOnFire(float CenterX, float CenterY, float CenterZ, float Radius, CEntity *pCulprit)
{
    CPedPool &pool = CPools::GetPedPool();
    CPed *pPed;
    int32 i = pool.GetSize();
    while (i--)
    {
        pPed = pool.GetSlot(i);

        if (pPed && pPed->GetPedState() != PED_DEAD && !pPed->m_nPedFlags.bInVehicle && !pPed->m_pFire &&
            !pPed->m_nPhysicalFlags.bNotDamagedByFlames)
        {
            if (CMaths::Abs(pPed->GetPosition().z - CenterZ) < 5.0f)
            {
                float RadiusMultiplier = 1.0f;
                if (pPed == pCulprit)
                    RadiusMultiplier = 0.5f;

                if (CMaths::Abs(pPed->GetPosition().x - CenterX) < Radius * RadiusMultiplier &&
                    CMaths::Abs(pPed->GetPosition().y - CenterY) < Radius * RadiusMultiplier)
                {
                    if (!pCulprit || !pPed->m_nPhysicalFlags.bOnlyDamagedByPlayer ||
                        (pCulprit->GetIsTypePed() && ((CPed *)pCulprit)->IsPlayer()))
                    {
                        gFireManager.StartFire(pPed, pCulprit, 0.8f, true, 7000, 2);
                    }
                }
            }
        }
    }
}

void CWorld::SetPedsChoking(float CenterX, float CenterY, float CenterZ, float Radius, CEntity *pCulprit)
{
    CPedPool &pool = CPools::GetPedPool();
    CPed *pPed;
    int32 i = pool.GetSize();
    while (i--)
    {
        pPed = pool.GetSlot(i);

        if (pPed && pPed->GetPedState() != PED_DEAD && !pPed->m_nPedFlags.bInVehicle && !pPed->m_pFire &&
            !pPed->m_nPhysicalFlags.bNotDamagedByFlames && pPed->GetCharCreatedBy() != MISSION_CHAR)
        {
            if (CMaths::Abs(pPed->GetPosition().z - CenterZ) < 5.0f &&
                CMaths::Abs(pPed->GetPosition().x - CenterX) < Radius &&
                CMaths::Abs(pPed->GetPosition().y - CenterY) < Radius)
            {
                CVector teargasPos;
                teargasPos.x = pPed->GetPosition().x - CenterX;
                teargasPos.y = pPed->GetPosition().y - CenterY;
                int32 dir = pPed->GetLocalDirection(CVector2D(teargasPos));
                CWeapon::GenerateDamageEvent(pPed, pCulprit, WEAPONTYPE_TEARGAS, 1, PED_SPHERE_CHEST, dir);
            }
        }
    }
}

void CWorld::SetCarsOnFire(float CenterX, float CenterY, float CenterZ, float Radius, CEntity *pCulprit)
{
    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = pool.GetSize();
    while (i--)
    {
        pVehicle = pool.GetSlot(i);

        if (pVehicle && pVehicle->GetStatus() != STATUS_WRECKED && !pVehicle->m_pFire &&
            !pVehicle->m_nPhysicalFlags.bNotDamagedByFlames)
        {
            if (CMaths::Abs(pVehicle->GetPosition().z - CenterZ) < 5.0f &&
                CMaths::Abs(pVehicle->GetPosition().x - CenterX) < Radius &&
                CMaths::Abs(pVehicle->GetPosition().y - CenterY) < Radius)
            {
                gFireManager.StartFire(pVehicle, pCulprit, 0.8f, true, 7000, 100);
            }
        }
    }
}

void CWorld::SetWorldOnFire(float CenterX, float CenterY, float CenterZ, float Radius, CEntity *pCulprit)
{
    CVector pos(CenterX, CenterY, CenterZ);

    CEntity *colEntity = TestSphereAgainstWorld(pos, Radius, NULL, true, false, false, true, false, false);

    if (colEntity)
    {
        if (gFireManager.GetNumFiresInRange(&pos, 2.0f) == 0)
        {
            gFireManager.StartFire(pos, 0.8f, true, NULL, 7000, 100, true);
        }
    }
}

int CWorld::SprayPaintWorld(CVector &vecPos, CVector &vecHitNormal, float fRadius, bool bFadeUp)
{
    CEntity *pFoundEntity;
    CEntity *ppResults[16];
    int16 nAlpha, nOldAlpha;
    int16 nNum, i;
    bool bHitSomething = false, bFinishedTaggingThisFrame = false;

    FindObjectsInRange(vecPos, fRadius, false, &nNum, 15, ppResults, true, false, false, false, false);

    for (i = 0; i < nNum; i++)
    {
        if (CTagManager::IsTag(ppResults[i]) == true)
        {
            vecHitNormal = ppResults[i]->GetMatrix().GetForward();

            nOldAlpha = CTagManager::GetAlpha(ppResults[i]);
            if (bFadeUp == true)
                nAlpha = MIN(nOldAlpha + 8, 255);

            if (nAlpha == 255 && nOldAlpha != 255)
                bFinishedTaggingThisFrame = true;

            CTagManager::SetAlpha(ppResults[i], nAlpha);

            bHitSomething = true;
        }
    }

    if (bFinishedTaggingThisFrame)
        return 2;

    return bHitSomething;
}

void CWorld::RemoveFallenPeds()
{
    CPedPool &pool = CPools::GetPedPool();
    CPed *pPed;
    int32 i = pool.GetSize();
    while (i--)
    {
        pPed = pool.GetSlot(i);

        if (pPed)
        {
            if (pPed->GetPosition().z < -100.0f)
            {
                if (pPed->GetCharCreatedBy() == RANDOM_CHAR && !pPed->IsPlayer())
                {
                    CPopulation::RemovePed(pPed);
                }
                else
                {
                    // FAKEMATCH (#637): SetMoveSpeed is written in both branches below (the original tail-merges the
                    // teleport branch into the other one's SetMoveSpeed); one call after the if/else, as in
                    // RemoveFallenCars, comes out 20 bytes longer here
                    CNodeAddress NearestNode = ThePaths.FindNodeClosestToCoors(pPed->GetPosition(), 1, 999999.9f, false,
                                                                               false, false, false, false);
                    if (NearestNode.IsEmpty())
                    {
                        pPed->GetMatrix().tz = -95.0f;
                        pPed->SetMoveSpeed(0.0f, 0.0f, 0.0f);
                    }
                    else
                    {
                        pPed->Teleport(CVector(ThePaths.FindNodePointer(NearestNode)->GetCoors().x,
                                               ThePaths.FindNodePointer(NearestNode)->GetCoors().y,
                                               ThePaths.FindNodePointer(NearestNode)->GetCoors().z + 2.0f),
                                       false);
                        pPed->SetMoveSpeed(0.0f, 0.0f, 0.0f);
                    }
                }
            }
        }
    }
}

void CWorld::RemoveFallenCars()
{
    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = pool.GetSize();
    while (i--)
    {
        pVehicle = pool.GetSlot(i);

        if (pVehicle)
        {
            if (pVehicle->GetPosition().z < -100.0f)
            {
                if ((pVehicle->GetVehicleCreatedBy() == 2 /* MISSION_VEHICLE */ &&
                     !pVehicle->m_nPhysicalFlags.bRenderScorched) ||
                    FindPlayerVehicle(-1, false) == pVehicle || (pVehicle->pDriver && pVehicle->pDriver->IsPlayer()))
                {
                    CNodeAddress NearestNode = ThePaths.FindNodeClosestToCoors(pVehicle->GetPosition(), 0, 999999.9f,
                                                                               false, false, false, false, false);
                    if (NearestNode.IsEmpty())
                    {
                        pVehicle->Teleport(CVector(pVehicle->GetPosition().x, pVehicle->GetPosition().y, 0.0f), true);
                    }
                    else
                    {
                        pVehicle->Teleport(CVector(ThePaths.FindNodePointer(NearestNode)->GetCoors().x,
                                                   ThePaths.FindNodePointer(NearestNode)->GetCoors().y,
                                                   ThePaths.FindNodePointer(NearestNode)->GetCoors().z + 3.0f),
                                           true);
                    }
                    pVehicle->SetMoveSpeed(0.0f, 0.0f, 0.0f);
                }
                else if (pVehicle->GetVehicleCreatedBy() == 1 /* RANDOM_VEHICLE */ ||
                         pVehicle->GetVehicleCreatedBy() == 3 /* PARKED_VEHICLE */)
                {
                    Remove(pVehicle);
                    delete pVehicle;
                }
            }
        }
    }
}

void CWorld::RepositionCertainDynamicObjects()
{
    CDummyPool &DummyPool = CPools::GetDummyPool();
    CDummy *pDummy;
    Int32 i = DummyPool.GetSize();
    while (i--)
    {
        pDummy = DummyPool.GetSlot(i);

        if (pDummy)
            RepositionOneObject(pDummy);
    }
}

void CWorld::UseDetonator(CEntity *pUser)
{
    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    CVehicle *pVeh;
    Int32 i = VehiclePool.GetSize();
    Int16 Count;
    while (i--)
    {
        pVeh = VehiclePool.GetSlot(i);

        if (pVeh)
        {
            if (pVeh->BombOnBoard == 3 /* remote */ && pVeh->pBombOwner == pUser)
            {
                pVeh->BombOnBoard = 0;
                pVeh->DelayedExplosion = 500;
                pVeh->pDelayedExplosionInflictor = pUser;
                if (pUser)
                    pUser->RegisterReference(&pVeh->pDelayedExplosionInflictor);
            }
        }
    }

    CProjectileInfo::RemoveDetonatorProjectiles();
}

CColPoint gaTempSphereColPoints[32];

static UInt32 MIs[110];

void CWorld::PrintCarChanges()
{
    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    CVehicle *pVeh;
    Int32 i = VehiclePool.GetSize();
    Int16 Count;
    UInt32 MINow;
    while (i--)
    {
        pVeh = VehiclePool.GetSlot(i);

        if (pVeh && pVeh->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
            MINow = pVeh->GetModelIndex();
        else
            MINow = 0;

        if (MINow != MIs[i])
            MIs[i] = MINow;
    }
}

void CWorld::RemoveStaticObjects()
{
    CPtrNode *pNode;
    CPtrNode *pNextNode;

    for (int32 i = 0; i < 14400; i++)
    {
        CSector &sector = ms_aSectors[i];

        pNode = sector.GetOverlapBuildingPtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }

        pNode = sector.GetOverlapDummyPtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }

        sector.GetOverlapBuildingPtrList().Flush();
        sector.GetOverlapDummyPtrList().Flush();
    }

    for (int32 i = 0; i < 256; i++)
    {
        CRepeatSector &rsector = ms_aRepeatSectors[i];

        pNode = rsector.GetOverlapObjectPtrList().GetHeadPtr();
        while (pNode)
        {
            pNextNode = pNode->GetNextPtr();
            Remove((CEntity *)pNode->GetPtr());
            delete (CEntity *)pNode->GetPtr();
            pNode = pNextNode;
        }
    }
}

void CWorld::TestForBuildingsOnTopOfEachOther()
{
}

void CWorld::TestForBuildingsOnTopOfEachOther(CPtrList &list)
{
    CPtrNode *pNode = list.GetHeadPtr();
    CPtrNode *pCompare;

    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        CVector posn = pEntity->GetPosition();

        pCompare = pNode->GetNextPtr();
        while (pCompare)
        {
            CEntity *pEntity2 = (CEntity *)pCompare->GetPtr();
            CVector posn2 = pEntity2->GetPosition();

            pCompare = pCompare->GetNextPtr();
        }

        pNode = pNode->GetNextPtr();
    }
}

void CWorld::TestForUnusedModels()
{
    int32 modelCounts[20000];

    for (int32 i = 0; i < 20000; i++)
        modelCounts[i] = 0;

    AdvanceCurrentScanCode();

    for (int32 y = 0; y < 120; y++)
    {
        for (int32 x = 0; x < 120; x++)
        {
            CSector &sector = GetSector(x, y);
            TestForUnusedModels(sector.GetOverlapBuildingPtrList(), modelCounts);
            TestForUnusedModels(sector.GetOverlapDummyPtrList(), modelCounts);
        }
    }
}

void CWorld::TestForUnusedModels(CPtrList &list, int32 *modelCounts)
{
    CPtrNode *pNode = list.GetHeadPtr();

    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();

        if (pEntity->GetScanCode() != GetCurrentScanCode())
        {
            pEntity->SetScanCode(GetCurrentScanCode());
            modelCounts[pEntity->GetModelIndex()]++;
        }

        pNode = pNode->GetNextPtr();
    }
}

void CWorld::RemoveEntityInsteadOfProcessingIt(CEntity *pEntityToRemove)
{
    if (pEntityToRemove->GetType() == ENTITY_TYPE_PED)
    {
        if (FindPlayerPed(-1) == pEntityToRemove)
            Remove(pEntityToRemove);
        else
            CPopulation::RemovePed((CPed *)pEntityToRemove);
    }
    else
    {
        Remove(pEntityToRemove);
        delete pEntityToRemove;
    }
}

void CWorld::ClearCarsFromArea(float MinX, float MinY, float MinZ, float MaxX, float MaxY, float MaxZ)
{
    int32 nPoolSize;
    int32 loop;
    CVector vecPos;
    CVehicle *pVehicle;
    CVehiclePool &pVehPool = CPools::GetVehiclePool();

    nPoolSize = pVehPool.GetSize();

    for (loop = 0; loop < nPoolSize; loop++)
    {
        pVehicle = pVehPool.GetSlot(loop);

        if (pVehicle)
        {
            if (FindPlayerPed(-1)->m_pEntityStandingOn != pVehicle ||
                pVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BOAT)
            {
                vecPos = pVehicle->GetPosition();

                if (vecPos.x >= MinX && vecPos.x <= MaxX && vecPos.y >= MinY && vecPos.y <= MaxY && vecPos.z >= MinZ &&
                    vecPos.z <= MaxZ)
                {
                    if (!pVehicle->m_nVehicleFlags.bIsLocked && pVehicle->CanBeDeleted())
                    {
                        if (pVehicle->pDriver)
                        {
                            CPopulation::RemovePed(pVehicle->pDriver);
                            if (pVehicle->pDriver)
                                pVehicle->pDriver->CleanUpOldReference((CEntity **)&pVehicle->pDriver);
                            pVehicle->pDriver = NULL;
                        }

                        for (int i = 0; i < pVehicle->m_nMaxPassengers; i++)
                        {
                            if (pVehicle->pPassengers[i])
                            {
                                CPed *pTempPed = pVehicle->pPassengers[i];
                                pVehicle->RemovePassenger(pTempPed);
                                CPopulation::RemovePed(pTempPed);
                            }
                        }

                        if (CCarCtrl::IsThisVehicleInteresting(pVehicle))
                            CGarages::StoreCarInNearestImpoundingGarage(pVehicle);

                        CCarCtrl::RemoveFromInterestingVehicleList(pVehicle);

                        Remove(pVehicle);
                        delete pVehicle;
                    }
                }
            }
        }
    }
}

void CWorld::ClearPedsFromArea(float MinX, float MinY, float MinZ, float MaxX, float MaxY, float MaxZ)
{
    int32 nPoolSize;
    int32 loop;
    CVector vecPos;
    CPed *pPed;
    CPedPool &pPedPool = CPools::GetPedPool();

    nPoolSize = pPedPool.GetSize();

    for (loop = 0; loop < nPoolSize; loop++)
    {
        pPed = pPedPool.GetSlot(loop);

        if (pPed)
        {
            if (!pPed->IsPlayer() && pPed->CanBeDeleted())
            {
                vecPos = pPed->GetPosition();

                if (vecPos.x >= MinX && vecPos.x <= MaxX && vecPos.y >= MinY && vecPos.y <= MaxY && vecPos.z >= MinZ &&
                    vecPos.z <= MaxZ)
                {
                    CPopulation::RemovePed(pPed);
                }
            }
        }
    }
}

void CWorld::SetAllCarsCanBeDamaged(bool DmgeFlag)
{
    int32 nPoolSize;
    int32 loop;
    CVehicle *pVehicle;
    CVehiclePool &pVehPool = CPools::GetVehiclePool();

    nPoolSize = pVehPool.GetSize();

    for (loop = 0; loop < nPoolSize; loop++)
    {
        pVehicle = pVehPool.GetSlot(loop);

        if (pVehicle)
            pVehicle->SetCanBeDamaged(DmgeFlag);
    }
}

void CWorld::ExtinguishAllCarFiresInArea(CVector Centre, float Radius)
{
    int32 nPoolSize;
    int32 loop;
    CVehicle *pVehicle;
    CVehiclePool &pVehPool = CPools::GetVehiclePool();
    float DistSqr;

    nPoolSize = pVehPool.GetSize();

    for (loop = 0; loop < nPoolSize; loop++)
    {
        pVehicle = pVehPool.GetSlot(loop);

        if (pVehicle)
        {
            DistSqr = (Centre.x - pVehicle->GetPosition().x) * (Centre.x - pVehicle->GetPosition().x) +
                      (Centre.y - pVehicle->GetPosition().y) * (Centre.y - pVehicle->GetPosition().y) +
                      (Centre.z - pVehicle->GetPosition().z) * (Centre.z - pVehicle->GetPosition().z);

            if (DistSqr < Radius * Radius)
            {
                pVehicle->ExtinguishCarFire();
            }
        }
    }
}

void CWorld::HandleCollisionZoneChange(eLevelName OldZone, eLevelName NewZone)
{
}

void CWorld::DoZoneTestForChaser(CPhysical *pPhysical)
{
}

void CWorld::StopAllLawEnforcersInTheirTracks()
{
    CVehiclePool &VehPool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    Int32 i = VehPool.GetSize();
    while (i--)
    {
        pVehicle = VehPool.GetSlot(i);

        if (pVehicle && pVehicle->GetIsLawEnforcer())
            pVehicle->SetMoveSpeed(0.0f, 0.0f, 0.0f);
    }
}

bool CWorld::CameraToIgnoreThisObject(CEntity *pObject)
{
    CObject *ObTest = (CObject *)pObject;
    if (CGarages::IsModelIndexADoor(pObject->GetModelIndex()))
        return false;
    {
        uint8 flagCollide = ObTest->m_pObjectInfo->m_CamAvoidThis;

        bool bPedMode = gCurCamColVars < 10;

        if (flagCollide == 3)
            return bPedMode;
        else if (flagCollide == 2)
            return false;
        else if (flagCollide == 1)
            return !bPedMode;
        return true;
    }
}

Int32 CWorld::FindPlayerSlotWithPedPointer(void *pPlayersPed)
{
    for (Int32 C = 0; C < 2; C++)
    {
        if (Players[C].pPed == pPlayersPed)
            return C;
    }
    return -1;
}

Int32 CWorld::FindPlayerSlotWithRemoteVehiclePointer(void *pRemote)
{
    for (Int32 C = 0; C < 2; C++)
    {
        if (Players[C].pRemoteVehicle == pRemote)
            return C;
    }
    return -1;
}

Int32 CWorld::FindPlayerSlotWithVehiclePointer(CEntity *pVehicle)
{
    for (Int32 C = 0; C < 2; C++)
    {
        if (Players[C].pPed && Players[C].pPed->m_pMyVehicle == pVehicle)
            return C;
    }
    return 0;
}

CVehicle *CWorld::FindUnsuspectingTargetCar(CVector Coors, CVector AimTowardsCoors)
{
    CVehicle *pCar = NULL;
    float ClosestDist = 9999.9f;

    CVehiclePool &VehPool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = VehPool.GetSize();
    while (i--)
    {
        pVehicle = VehPool.GetSlot(i);

        if (pVehicle && pVehicle->GetVehicleType() == VEHICLE_TYPE_CAR &&
            pVehicle->GetVehicleCreatedBy() == 1 /* RANDOM_VEHICLE */ &&
            (pVehicle->GetStatus() == STATUS_SIMPLE || pVehicle->GetStatus() == STATUS_PHYSICS))
        {
            float Dist = (Coors - pVehicle->GetPosition()).Magnitude2D();

            if (Dist < ClosestDist)
            {
                float DotPr = DotProduct(AimTowardsCoors - pVehicle->GetPosition(), pVehicle->GetMatrix().GetForward());

                if (DotPr > 0.0f)
                {
                    ClosestDist = Dist;
                    pCar = pVehicle;
                }
            }
        }
    }

    return pCar;
}

CPed *CWorld::FindUnsuspectingTargetPed(CVector Coors, CVector AimTowardsCoors)
{
    CPed *pClosestPed = NULL;
    float ClosestDist = 9999.9f;

    CPedPool &PedPool = CPools::GetPedPool();
    CPed *pPed;
    int32 i = PedPool.GetSize();
    while (i--)
    {
        pPed = PedPool.GetSlot(i);

        if (pPed && pPed->GetCharCreatedBy() == RANDOM_CHAR && pPed->IsAlive())
        {
            Int32 PedType = pPed->GetPedType();

            if (PedType == PEDTYPE_CIVMALE || (PedType >= PEDTYPE_GANG1 && PedType <= PEDTYPE_GANG10))
            {
                CTask *pTaskActive = pPed->GetPedIntelligence()->GetTaskActive();

                if (!pTaskActive || pTaskActive->GetTaskType() != CTaskTypes::TASK_COMPLEX_WANDER)
                {
                    float Dist = (Coors - pPed->GetPosition()).Magnitude2D();

                    if (Dist < ClosestDist)
                    {
                        float DotPr = DotProduct(AimTowardsCoors - pPed->GetPosition(), pPed->GetMatrix().GetForward());

                        if (DotPr > 0.0f)
                        {
                            ClosestDist = Dist;
                            pClosestPed = pPed;
                        }
                    }
                }
            }
        }
    }

    return pClosestPed;
}
