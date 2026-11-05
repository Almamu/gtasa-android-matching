#include "ModelInfo.h"
#include "AtomicModelInfo.h"
#include "ClumpModelInfo.h"
#include "LodAtomicModelInfo.h"
#include "PedModelInfo.h"
#include "TimeModelInfo.h"
#include "VehicleModelInfo.h"
#include "WeaponModelInfo.h"
#include "modelinfoaccel.h"
#include "../Collision/TempColModels.h"
#include "../Core/KeyGen.h"
#include "../Renderer/2DEffect.h"
#include "../RwStuff/handy.h"
#include <string.h>

static CStore<CAtomicModelInfo, 14000> ms_atomicModelStore;
static CStore<CDamageAtomicModelInfo, 70> ms_damageAtomicModelStore;
static CStore<CLodAtomicModelInfo, 1> ms_lodModelStore;
static CStore<CTimeModelInfo, 169> ms_timeModelStore;
static CStore<CLodTimeModelInfo, 1> ms_lodTimeModelStore;
static CStore<CWeaponModelInfo, 51> ms_weaponModelStore;
static CStore<CClumpModelInfo, 92> ms_clumpModelStore;
static CStore<CVehicleModelInfo, 212> ms_vehicleModelStore;
static CStore<CPedModelInfo, 278> ms_pedModelStore;
static CStore<C2dEffect, 100> ms_2dEffectStore;

CBaseModelInfo *CModelInfo::ms_modelInfoPtrs[NUM_MODEL_INFOS];
int32 CModelInfo::ms_lastPositionSearched;

void CModelInfo::Initialise()
{
    CBaseModelInfo *pModelInfo;

    memset(ms_modelInfoPtrs, 0, sizeof(ms_modelInfoPtrs));

    ms_atomicModelStore.Init();
    ms_damageAtomicModelStore.Init();
    ms_lodModelStore.Init();
    ms_timeModelStore.Init();
    ms_lodTimeModelStore.Init();
    ms_weaponModelStore.Init();
    ms_clumpModelStore.Init();
    ms_vehicleModelStore.Init();
    ms_pedModelStore.Init();
    ms_2dEffectStore.Init();

    pModelInfo = AddAtomicModel(MODELID_CAR_DOOR);
    pModelInfo->SetColModel(&CTempColModels::ms_colModelDoor1, false);
    pModelInfo->SetTexDictionary("generic", "txd");
    pModelInfo->SetLodDistance(80.0f);

    pModelInfo = AddAtomicModel(MODELID_CAR_BUMPER);
    pModelInfo->SetColModel(&CTempColModels::ms_colModelBumper1, false);
    pModelInfo->SetTexDictionary("generic", "txd");
    pModelInfo->SetLodDistance(80.0f);

    pModelInfo = AddAtomicModel(MODELID_CAR_PANEL);
    pModelInfo->SetColModel(&CTempColModels::ms_colModelPanel1, false);
    pModelInfo->SetTexDictionary("generic", "txd");
    pModelInfo->SetLodDistance(80.0f);

    pModelInfo = AddAtomicModel(MODELID_CAR_BONNET);
    pModelInfo->SetColModel(&CTempColModels::ms_colModelBonnet1, false);
    pModelInfo->SetTexDictionary("generic", "txd");
    pModelInfo->SetLodDistance(80.0f);

    pModelInfo = AddAtomicModel(MODELID_CAR_BOOT);
    pModelInfo->SetColModel(&CTempColModels::ms_colModelBoot1, false);
    pModelInfo->SetTexDictionary("generic", "txd");
    pModelInfo->SetLodDistance(80.0f);

    pModelInfo = AddAtomicModel(MODELID_CAR_WHEEL);
    pModelInfo->SetColModel(&CTempColModels::ms_colModelWheel1, false);
    pModelInfo->SetTexDictionary("generic", "txd");
    pModelInfo->SetLodDistance(80.0f);

    pModelInfo = AddAtomicModel(MODELID_BODYPART_1);
    pModelInfo->SetColModel(&CTempColModels::ms_colModelBodyPart1, false);
    pModelInfo->SetTexDictionary("generic", "txd");
    pModelInfo->SetLodDistance(80.0f);

    pModelInfo = AddAtomicModel(MODELID_BODYPART_2);
    pModelInfo->SetColModel(&CTempColModels::ms_colModelBodyPart2, false);
    pModelInfo->SetTexDictionary("generic", "txd");
    pModelInfo->SetLodDistance(80.0f);
}

void CModelInfo::PrintModelInfoStoreUsage()
{
}

void CModelInfo::ReInit2dEffects()
{
    ms_2dEffectStore.Init();

    for (int32 i = 0; i < NUM_MODEL_INFOS; i++)
    {
        if (ms_modelInfoPtrs[i])
            ms_modelInfoPtrs[i]->Init2dEffects();
    }
}

void CModelInfo::ShutDown()
{
    ms_atomicModelStore.ForAllItemsUsed(&CAtomicModelInfo::Shutdown);
    ms_damageAtomicModelStore.ForAllItemsUsed(&CDamageAtomicModelInfo::Shutdown);
    ms_lodModelStore.ForAllItemsUsed(&CLodAtomicModelInfo::Shutdown);
    ms_timeModelStore.ForAllItemsUsed(&CTimeModelInfo::Shutdown);
    ms_lodTimeModelStore.ForAllItemsUsed(&CLodTimeModelInfo::Shutdown);
    ms_weaponModelStore.ForAllItemsUsed(&CWeaponModelInfo::Shutdown);
    ms_clumpModelStore.ForAllItemsUsed(&CClumpModelInfo::Shutdown);
    ms_vehicleModelStore.ForAllItemsUsed(&CVehicleModelInfo::Shutdown);
    ms_pedModelStore.ForAllItemsUsed(&CPedModelInfo::Shutdown);
    ms_2dEffectStore.ForAllItemsUsed(&C2dEffect::Shutdown);

    ms_atomicModelStore.SetItemsUsed(0);
    ms_damageAtomicModelStore.SetItemsUsed(0);
    ms_lodModelStore.SetItemsUsed(0);
    ms_timeModelStore.SetItemsUsed(0);
    ms_lodTimeModelStore.SetItemsUsed(0);
    ms_weaponModelStore.SetItemsUsed(0);
    ms_clumpModelStore.SetItemsUsed(0);
    ms_vehicleModelStore.SetItemsUsed(0);
    ms_pedModelStore.SetItemsUsed(0);
    ms_2dEffectStore.SetItemsUsed(0);
}

CBaseModelInfo *CModelInfo::GetModelInfo(const char *pName, int32 *pIndex)
{
    CBaseModelInfo *pModelInfo;
    uint32 key = CKeyGen::GetUppercaseKey(pName);
    int32 i;

    for (i = ms_lastPositionSearched; i < NUM_MODEL_INFOS; i++)
    {
        pModelInfo = ms_modelInfoPtrs[i];

        if (pModelInfo && pModelInfo->GetHashKey() == key)
        {
            if (pIndex)
                *pIndex = i;

            ms_lastPositionSearched = i;
            return pModelInfo;
        }
    }

    for (int32 j = ms_lastPositionSearched; j >= 0; j--)
    {
        pModelInfo = ms_modelInfoPtrs[j];

        if (pModelInfo && pModelInfo->GetHashKey() == key)
        {
            if (pIndex)
                *pIndex = j;

            ms_lastPositionSearched = j;
            return pModelInfo;
        }
    }

    return NULL;
}

CBaseModelInfo *CModelInfo::GetModelInfoFromHashKey(uint32 key, int32 *pIndex)
{
    CBaseModelInfo *pModelInfo;

    for (int32 i = 0; i < NUM_MODEL_INFOS; i++)
    {
        pModelInfo = ms_modelInfoPtrs[i];

        if (pModelInfo && pModelInfo->GetHashKey() == key)
        {
            if (pIndex)
                *pIndex = i;

            return pModelInfo;
        }
    }

    return NULL;
}

CBaseModelInfo *CModelInfo::GetModelInfoUInt16(const char *pName, UInt16 *pIndex)
{
    int32 index = 0;
    CBaseModelInfo *pModelInfo = GetModelInfo(pName, &index);

    if (pIndex)
        *pIndex = index;

    return pModelInfo;
}

CBaseModelInfo *CModelInfo::GetModelInfo(const char *pName, int32 start, int32 end)
{
    CBaseModelInfo *pModelInfo;
    uint32 key = CKeyGen::GetUppercaseKey(pName);

    for (int32 i = start; i <= end; i++)
    {
        pModelInfo = ms_modelInfoPtrs[i];

        if (pModelInfo && pModelInfo->GetHashKey() == key)
            return pModelInfo;
    }

    return NULL;
}

CBaseModelInfo *CModelInfo::GetModelInfoFast(CModelInfoAccelerator *pAccel, const char *pName, int32 *pIndex)
{
    uint16 index = pAccel->GetNextModelInfoId();

    if (index != (uint16)-1)
    {
        CBaseModelInfo *pModelInfo = ms_modelInfoPtrs[index];

        if (pModelInfo && pModelInfo->GetHashKey() == CKeyGen::GetUppercaseKey(pName))
        {
            if (pIndex)
                *pIndex = index;

            return pModelInfo;
        }
    }

    return NULL;
}

CAtomicModelInfo *CModelInfo::AddAtomicModel(int32 index)
{
    CAtomicModelInfo *pModelInfo = ms_atomicModelStore.GetNextItem();

    pModelInfo->Init();
    SetModelInfo(index, pModelInfo);

    return pModelInfo;
}

CDamageAtomicModelInfo *CModelInfo::AddDamageAtomicModel(int32 index)
{
    CDamageAtomicModelInfo *pModelInfo = ms_damageAtomicModelStore.GetNextItem();

    pModelInfo->Init();
    SetModelInfo(index, pModelInfo);

    return pModelInfo;
}

CLodAtomicModelInfo *CModelInfo::AddLodAtomicModel(int32 index)
{
    CLodAtomicModelInfo *pModelInfo = ms_lodModelStore.GetNextItem();

    pModelInfo->Init();
    SetModelInfo(index, pModelInfo);

    return pModelInfo;
}

CTimeModelInfo *CModelInfo::AddTimeModel(int32 index)
{
    CTimeModelInfo *pModelInfo = ms_timeModelStore.GetNextItem();

    pModelInfo->Init();
    SetModelInfo(index, pModelInfo);

    return pModelInfo;
}

CLodTimeModelInfo *CModelInfo::AddLodTimeModel(int32 index)
{
    CLodTimeModelInfo *pModelInfo = ms_lodTimeModelStore.GetNextItem();

    pModelInfo->Init();
    SetModelInfo(index, pModelInfo);

    return pModelInfo;
}

CWeaponModelInfo *CModelInfo::AddWeaponModel(int32 index)
{
    CWeaponModelInfo *pModelInfo = ms_weaponModelStore.GetNextItem();

    pModelInfo->Init();
    SetModelInfo(index, pModelInfo);

    return pModelInfo;
}

CClumpModelInfo *CModelInfo::AddClumpModel(int32 index)
{
    CClumpModelInfo *pModelInfo = ms_clumpModelStore.GetNextItem();

    pModelInfo->Init();
    SetModelInfo(index, pModelInfo);

    return pModelInfo;
}

CVehicleModelInfo *CModelInfo::AddVehicleModel(int32 index)
{
    CVehicleModelInfo *pModelInfo = ms_vehicleModelStore.GetNextItem();

    pModelInfo->Init();
    SetModelInfo(index, pModelInfo);

    return pModelInfo;
}

CPedModelInfo *CModelInfo::AddPedModel(int32 index)
{
    CPedModelInfo *pModelInfo = ms_pedModelStore.GetNextItem();

    pModelInfo->Init();
    SetModelInfo(index, pModelInfo);

    return pModelInfo;
}

CStore<C2dEffect, 100> &CModelInfo::Get2dEffectStore()
{
    return ms_2dEffectStore;
}

Bool8 CModelInfo::IsBoatModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_BOAT)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsCarModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_CAR)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsTrainModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_TRAIN)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsHeliModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_HELI)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsPlaneModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_PLANE)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsBikeModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_BIKE)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsFakePlaneModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_FAKE_PLANE)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsMonsterTruckModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_MONSTERTRUCK)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsQuadBikeModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_QUADBIKE)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsBmxModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_BMX)
            return true;
    }

    return false;
}

Bool8 CModelInfo::IsTrailerModel(int32 index)
{
    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return false;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        if (((CVehicleModelInfo *)GetModelInfo(index))->GetVehicleClass() == VEHICLE_TYPE_TRAILER)
            return true;
    }

    return false;
}

int32 CModelInfo::IsVehicleModelType(int32 index)
{
    if (index >= NUM_MODEL_INFOS)
        return -1;

    CBaseModelInfo *pModelInfo = GetModelInfo(index);

    if (pModelInfo == NULL)
        return -1;

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
        return ((CVehicleModelInfo *)pModelInfo)->GetVehicleClass();

    return -1;
}
