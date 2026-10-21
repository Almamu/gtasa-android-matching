#include "ObjectData.h"
#include "Object.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Collision/ColModel.h"

CObjectInfo CObjectData::ms_aObjectInfo[160];

void CObjectData::SetObjectData(int32 nModelIndex, CObject &obj)
{
    int32 nIndex = CModelInfo::GetModelInfo(nModelIndex)->GetDynamicIndex();

    if (nIndex != -1)
    {
        CObjectInfo *pInfo = &ms_aObjectInfo[nIndex];
        obj.m_pObjectInfo = pInfo;

        obj.SetMass(pInfo->m_fMass);
        obj.SetTurnMass(pInfo->m_fTurnMass);
        obj.SetAirResistance(pInfo->m_fAirResistance);
        obj.SetElasticity(pInfo->m_fElasticity);
        obj.SetBuoyancyConstant(pInfo->m_fBuoyancyConstant);
        obj.SetDamageEffect(pInfo->m_nCollisionDamageEffect);

        if (pInfo->m_fMass >= 99998.0f)
        {
            obj.m_nPhysicalFlags.bInfiniteMass = true;
            obj.m_nPhysicalFlags.bInfiniteMassFixed = true;
            obj.m_nPhysicalFlags.bDoGravity = false;

            if (pInfo->m_nCollisionDamageEffect == 0)
                obj.SetIgnoresExplosions(true);
        }

        switch (ms_aObjectInfo[nIndex].m_nCollisionSpecial)
        {
        case 6:
            obj.m_nPhysicalFlags.bDoorPhysics = true;
            obj.m_nObjectFlags.bWasDoorLocked = false;
            obj.m_nObjectFlags.bDoorOpenedEnough = false;
            break;
        case 7:
            obj.m_nPhysicalFlags.bDoorPhysics = true;
            obj.m_nPhysicalFlags.bInfiniteMass = true;
            obj.m_nPhysicalFlags.bInfiniteMassFixed = true;
            obj.m_nObjectFlags.bWasDoorLocked = true;
            obj.m_nObjectFlags.bDoorOpenedEnough = false;
            break;
        case 8:
            obj.m_nPhysicalFlags.bHangingPhysics = true;
            obj.SetCentreOfMass(0.0f, 0.0f,
                                CModelInfo::GetModelInfo(nModelIndex)->GetColModel().GetBoundBoxMin().z * 0.8f);
            break;
        case 9:
            obj.m_nPhysicalFlags.bPoolBallPhysics = true;
            obj.m_nPhysicalFlags.bDoGravity = false;
            break;
        }
    }
    else
    {
        obj.m_pObjectInfo = &ms_aObjectInfo[0];
        obj.SetMass(99999.0f);
        obj.SetTurnMass(99999.0f);
        obj.m_nPhysicalFlags.bInfiniteMass = true;
        obj.m_nPhysicalFlags.bInfiniteMassFixed = true;
        obj.m_nPhysicalFlags.bDoGravity = false;
        obj.SetIgnoresExplosions(true);
    }
}
