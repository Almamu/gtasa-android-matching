#include "VehicleAnimGroupData.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimBlendHierarchy.h"
#include "../Animation/AnimManager.h"
#include "../Maths/Maths.h"
CVehicleAnimGroup CVehicleAnimGroupData::m_vehicleAnimGroups[30];

int CVehicleAnimGroup::GetGroup(const int index)
{
    int k;
    switch (index)
    {
    case ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS:
    case ANIM_VEH_OPEN_OUTSIDE_FRONT_RHS:
        k = 1;
        break;
    case ANIM_VEH_OPEN_OUTSIDE_REAR_LHS:
    case ANIM_VEH_OPEN_OUTSIDE_REAR_RHS:
        k = 2;
        break;
    case ANIM_VEH_GETIN_FRONT_LHS:
    case ANIM_VEH_GETIN_FRONT_RHS:
    case ANIM_VEH_GETIN_WINDOW:
        k = 3;
        break;
    case ANIM_VEH_GETIN_REAR_LHS:
    case ANIM_VEH_GETIN_REAR_RHS:
        k = 4;
        break;
    case ANIM_VEH_PULLOUT_LHS:
    case ANIM_VEH_PULLOUT_RHS:
    case ANIM_VEH_PULLOUT_WINDOW:
        k = 5;
        break;
    case ANIM_VEH_CLOSE_INSIDE_FRONT_LHS:
    case ANIM_VEH_CLOSE_INSIDE_FRONT_RHS:
        k = 6;
        break;
    case ANIM_VEH_CLOSE_INSIDE_REAR_LHS:
    case ANIM_VEH_CLOSE_INSIDE_REAR_RHS:
        k = 7;
        break;
    case ANIM_VEH_SHUFFLE_LHS:
    case ANIM_VEH_SHUFFLE_RHS:
        k = 8;
        break;
    case ANIM_VEH_GETOUT_FRONT_LHS:
    case ANIM_VEH_GETOUT_FRONT_RHS:
        k = 9;
        break;
    case ANIM_VEH_GETOUT_REAR_LHS:
    case ANIM_VEH_GETOUT_REAR_RHS:
        k = 10;
        break;
    case ANIM_VEH_JACKED_LHS:
    case ANIM_VEH_JACKED_RHS:
        k = 11;
        break;
    case ANIM_VEH_CLOSE_OUTSIDE_FRONT_LHS:
    case ANIM_VEH_CLOSE_OUTSIDE_FRONT_RHS:
        k = 12;
        break;
    case ANIM_VEH_CLOSE_OUTSIDE_REAR_LHS:
    case ANIM_VEH_CLOSE_OUTSIDE_REAR_RHS:
        k = 13;
        break;
    case ANIM_VEH_JUMPOUT_LHS:
    case ANIM_VEH_JUMPOUT_RHS:
        k = 14;
        break;
    case ANIM_VEH_CLOSE_DOOR_ROLLING:
        k = 15;
        break;
    case ANIM_VEH_FALL_OUT_LHS:
    case ANIM_VEH_FALL_OUT_RHS:
        k = 16;
        break;
    case ANIM_VEH_OPEN_OUTSIDE_LOCKED_LHS:
    case ANIM_VEH_OPEN_OUTSIDE_LOCKED_RHS:
        k = 17;
        break;
    default:
        k = 0;
        break;
    }

    int compressedIndex = (int)CMaths::Pow(2.0f, k);
    return (m_flags & compressedIndex) ? m_secondGroup : m_firstGroup;
}

float CVehicleAnimGroup::ComputeCriticalBlendTime(const int index)
{
    switch (index)
    {
    // An empty case (the function spans lines 101-175 in the original): SimplifyCFG drops it and moves the last case
    // into its slot. The first case in the list fills the holes of arm64's lookup table (its bit mask skips them), and
    // the original's holes hold 4; unconfirmed which value it was
    case ANIM_VEH_PULLOUT_LHS:
        break;
    case ANIM_VEH_JUMPOUT_LHS:
    case ANIM_VEH_JUMPOUT_RHS:
        return m_criticalBlendTimes[1];
    case ANIM_VEH_ALIGN_LHS:
    case ANIM_VEH_ALIGN_RHS:
    case ANIM_VEH_ALIGNHI_LHS:
    case ANIM_VEH_ALIGNHI_RHS:
    case ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS:
    case ANIM_VEH_OPEN_OUTSIDE_FRONT_RHS:
    case ANIM_VEH_OPEN_OUTSIDE_REAR_LHS:
    case ANIM_VEH_OPEN_OUTSIDE_REAR_RHS:
    case ANIM_VEH_GETIN_FRONT_LHS:
    case ANIM_VEH_GETIN_FRONT_RHS:
    case ANIM_VEH_GETIN_REAR_LHS:
    case ANIM_VEH_GETIN_REAR_RHS:
    case ANIM_VEH_GETIN_WINDOW:
        return m_criticalBlendTimes[0];
    case ANIM_VEH_GETOUT_FRONT_LHS:
    case ANIM_VEH_GETOUT_FRONT_RHS:
    case ANIM_VEH_GETOUT_REAR_LHS:
    case ANIM_VEH_GETOUT_REAR_RHS:
        return m_criticalBlendTimes[2];
    case ANIM_VEH_JACKED_LHS:
    case ANIM_VEH_JACKED_RHS:
        return m_criticalBlendTimes[3];
    case ANIM_VEH_FALL_OUT_LHS:
    case ANIM_VEH_FALL_OUT_RHS:
        return m_criticalBlendTimes[4];
    }

    return 0.0f;
}

CVector CVehicleAnimGroup::ComputeAnimDoorOffsets(const int offsetType)
{
    if (m_offsets[offsetType].MagnitudeSqr() == 0.0f)
    {
        int animID;
        switch (offsetType)
        {
        case 1:
            animID = ANIM_VEH_GETIN_REAR_LHS;
            break;
        case 2:
            animID = ANIM_VEH_GETIN_WINDOW;
            break;
        case 3:
            animID = ANIM_VEH_GETOUT_FRONT_LHS;
            break;
        case 4:
            animID = ANIM_VEH_GETOUT_REAR_LHS;
            break;
        case 5:
            animID = ANIM_VEH_JACKED_LHS;
            break;
        case 6:
            animID = ANIM_VEH_JACKED_RHS;
            break;
        case 0:
        default:
            animID = ANIM_VEH_GETIN_FRONT_LHS;
            break;
        }

        const int animGroup = GetGroup(animID);
        CAnimBlendStaticAssociation *pAnim =
            CAnimManager::GetAnimAssociation((AssocGroupId)animGroup, (AnimationId)animID);
        CAnimBlendHierarchy *pAnimBlendHierarchy = pAnim->GetAnimHierarchy();
        CAnimBlendSequence *pAnimBlendSequence = pAnimBlendHierarchy->GetAnimSequence(0);
        CAnimManager::UncompressAnimation(pAnimBlendHierarchy);

        if (pAnimBlendSequence->GetNumKeyFrames() > 0)
        {
            CAnimBlendKeyFrame *pKF = &pAnimBlendSequence->GetKeyFrame(pAnimBlendSequence->GetNumKeyFrames() - 1);
            m_offsets[offsetType] = pKF->m_vecTranslation;
        }
    }

    return m_offsets[offsetType];
}
