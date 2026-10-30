// Not matching yet (18 of 19 functions match with `tools/funcdiff.py`; build it from `src/Code/Audio/` to check):
// - ReportCollision: same size (980 bytes) since the m_nActiveCollisionSounds test is written first (the line table
//   puts both tests at the if's column, 92:5, so it doesn't say their order; this order gives the original's sound bank
//   test, then fRelVelSqr, then the count). Left: the pOtherEntity/pvNormal null tests come out the other way round
//   (writing them the other way round changes nothing), and with them SurfaceB's register (r2 against r3). The
//   DWARF has no `pVehicle` local (only pEntity, pOtherEntity, bBottomedOut, CollisionIndex, vEntityPositions, i), so
//   the original casts pEntity in place; the line table puts that condition on lines 119-120 (pOtherEntity's test
//   at column 30, pvNormal's at 67, the dot product's at 120:67, the BMX test last at 119:7).
// The SurfaceInfos_c members at the top (asm labels) belong in Core/SurfaceTable.h.
// HEADER-TEMP: Core/SurfaceTable.h lacks SurfaceInfos_c::GetFrictionEffect and the IsAudio* members; they are
// declared below through asm labels until the header has them.
#include "AECollisionAudioEntity.h"
#include "AEAudioHardware.h"
#include "AEAudioUtility.h"
#include "AESoundManager.h"
#include "AudioEngine.h"
#include "CollisionLookup.h"
#include "../Collision/ColModel.h"
#include "../Collision/ColTriangle.h"
#include "../Core/Entity.h"
#include "../Core/ModelIndices.h"
#include "../Core/Physical.h"
#include "../Core/SurfaceTable.h"
#include "../Core/Timer.h"
#include "../Maths/Maths.h"
#include "../Maths/Vector.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Vehicles/Vehicle.h"

// SurfaceInfos_c members SurfaceTable.h doesn't declare yet (see the HEADER-TEMP note at the top)
int32 SurfaceInfos_GetFrictionEffect(SurfaceInfos_c *pThis,
                                     uint32 surfaceId) __asm__("_ZN14SurfaceInfos_c17GetFrictionEffectEj");
bool8 SurfaceInfos_IsAudioGrass(SurfaceInfos_c *pThis, uint32 surfaceId) __asm__("_ZN14SurfaceInfos_c12IsAudioGrassEj");
bool8 SurfaceInfos_IsAudioWater(SurfaceInfos_c *pThis, uint32 surfaceId) __asm__("_ZN14SurfaceInfos_c12IsAudioWaterEj");
bool8 SurfaceInfos_IsAudioMetal(SurfaceInfos_c *pThis, uint32 surfaceId) __asm__("_ZN14SurfaceInfos_c12IsAudioMetalEj");
bool8 SurfaceInfos_IsAudioWood(SurfaceInfos_c *pThis, uint32 surfaceId) __asm__("_ZN14SurfaceInfos_c11IsAudioWoodEj");
bool8 SurfaceInfos_IsAudioConcrete(SurfaceInfos_c *pThis,
                                   uint32 surfaceId) __asm__("_ZN14SurfaceInfos_c15IsAudioConcreteEj");
bool8 SurfaceInfos_IsAudioGravel(SurfaceInfos_c *pThis,
                                 uint32 surfaceId) __asm__("_ZN14SurfaceInfos_c13IsAudioGravelEj");
bool8 SurfaceInfos_IsAudioTile(SurfaceInfos_c *pThis, uint32 surfaceId) __asm__("_ZN14SurfaceInfos_c11IsAudioTileEj");

// one row per surface: first sound ID, last sound ID, max start percentage, hardness
// clang-format off
int gCollisionLookup[195][4] = {
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {-1, -1, 0, 20},
    {-1, -1, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {35, 37, 90, 50},
    {33, 33, 0, 50},
    {40, 40, 60, 40},
    {-1, -1, 0, 30},
    {-1, -1, 0, 30},
    {-1, -1, 0, 30},
    {-1, -1, 0, 0},
    {-1, -1, 0, 0},
    {46, 46, 90, 80},
    {65, 65, 60, 100},
    {62, 62, 80, 100},
    {32, 32, 40, 100},
    {69, 71, 80, 40},
    {69, 71, 80, 40},
    {65, 65, 60, 100},
    {54, 54, 50, 100},
    {30, 30, 60, 100},
    {38, 38, 70, 60},
    {60, 60, 0, 30},
    {12, 14, 0, 40},
    {-1, -1, 0, 20},
    {20, 28, 90, 100},
    {20, 28, 90, 100},
    {20, 28, 90, 100},
    {-1, -1, 1, 20},
    {60, 60, 0, 30},
    {4, 4, 60, 30},
    {34, 34, 70, 100},
    {19, 19, 80, 50},
    {31, 31, 0, 20},
    {33, 33, 0, 50},
    {33, 33, 0, 50},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {33, 33, 0, 50},
    {33, 33, 0, 50},
    {33, 33, 0, 50},
    {33, 33, 0, 50},
    {33, 33, 0, 50},
    {33, 33, 0, 50},
    {-1, -1, 0, 20},
    {-1, -1, 0, 20},
    {-1, -1, 0, 20},
    {-1, -1, 0, 20},
    {-1, -1, 0, 20},
    {34, 34, 70, 100},
    {33, 33, 0, 50},
    {34, 34, 70, 100},
    {33, 33, 0, 50},
    {33, 33, 0, 50},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {33, 33, 0, 50},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {31, 31, 0, 20},
    {-1, -1, 0, 20},
    {-1, -1, 0, 20},
    {-1, -1, 0, 20},
    {31, 31, 0, 20},
    {33, 33, 0, 70},
    {4, 4, 60, 30},
    {31, 31, 0, 20},
    {34, 34, 70, 100},
    {65, 65, 60, 100},
    {31, 31, 0, 20},
    {65, 65, 60, 100},
    {34, 34, 70, 100},
    {10, 10, 40, 10},
    {63, 64, 50, 80},
    {55, 55, 60, 80},
    {59, 59, 30, 20},
    {4, 4, 60, 30},
    {39, 39, 50, 80},
    {45, 45, 70, 40},
    {40, 40, 70, 50},
    {40, 40, 70, 50},
    {51, 51, 30, 50},
    {52, 52, 50, 20},
    {47, 49, 30, 20},
    {65, 65, 60, 100},
    {-1, -1, 0, 0},
    {-1, -1, 0, 0},
    {-1, -1, 0, 0},
    {-1, -1, 0, 0},
    {-1, -1, 0, 0},
    {-1, -1, 0, 0},
    {-1, -1, 0, 0},
    {-1, -1, 0, 0},
    {-1, -1, 0, 0},
    {5, 9, 90, 60},
    {11, 11, 0, 30},
    {61, 61, 0, 40},
    {50, 50, 0, 30},
    {0, 2, 0, 70},
    {0, 2, 0, 30},
    {4, 6, 0, 40},
};
// clang-format on

void CAECollisionAudioEntity::InitialisePostLoading()
{
    AEAudioHardware.LoadSoundBank(39, 2);
    AEAudioHardware.LoadSoundBank(27, 3);
}

void CAECollisionAudioEntity::ReportCollision(CEntity *pEntityA, CEntity *pEntityB, UInt8 SurfaceA, UInt8 SurfaceB,
                                              CVector &vPosition, CVector *pvNormal, float fImpulseMagnitude,
                                              float fRelVelSqr, Bool8 bForceOneShot, Bool8 bForceLooping)
{
    Bool8 bBottomedOut;
    int CollisionIndex;
    CVector vEntityPositions[2];
    CEntity *pEntity, *pOtherEntity;

    if (!AEAudioHardware.IsSoundBankLoaded(39, 2))
        return;

    if (m_nActiveCollisionSounds != 300 && fRelVelSqr > 0.0f)
    {
        for (int i = 0; i < 2; i++)
        {
            if (i == 0)
            {
                pEntity = pEntityA;
                pOtherEntity = pEntityB;
            }
            else
            {
                pEntity = pEntityB;
                pOtherEntity = pEntityA;
            }

            if (pEntity->GetIsTypeVehicle())
            {
                CVehicle *pVehicle = (CVehicle *)pEntity;

                if (pOtherEntity && pvNormal && pOtherEntity->GetIsTypeBuilding() &&
                    DotProduct(*pvNormal, pVehicle->GetMatrix().GetUp()) > 0.6f &&
                    pVehicle->GetVehicleType() != VEHICLE_TYPE_BMX)
                {
                    if (i == 0)
                    {
                        if (SurfaceInfos_GetFrictionEffect(&g_surfaceInfos, SurfaceB) != 1)
                        {
                            SurfaceA = 67;
                            continue;
                        }
                    }
                    else if (i == 1)
                    {
                        if (SurfaceInfos_GetFrictionEffect(&g_surfaceInfos, SurfaceA) != 1)
                        {
                            SurfaceB = 67;
                            continue;
                        }
                    }
                }

                if (pVehicle->GetVehicleType() == VEHICLE_TYPE_BMX)
                {
                    if (i == 0)
                        SurfaceA = 188;
                    else
                        SurfaceB = 188;
                    continue;
                }
                else
                {
                    if (i == 0)
                        SurfaceA = 63;
                    else
                        SurfaceB = 63;
                    continue;
                }
            }
            else
            {
                switch (pEntity->GetModelIndex())
                {
                case 344:
                    if (i == 0)
                        SurfaceA = 45;
                    else
                        SurfaceB = 45;
                    break;
                case 363:
                    if (i == 0)
                        SurfaceA = 190;
                    else
                        SurfaceB = 190;
                    break;
                case 342:
                case 343:
                case 364:
                    if (i == 0)
                        SurfaceA = 191;
                    else
                        SurfaceB = 191;
                    break;
                default:
                    if (pEntity->GetModelIndex() == MI_BASKETBALL)
                    {
                        if (i == 0)
                            SurfaceA = 193;
                        else
                            SurfaceB = 193;
                    }
                    else if (pEntity->GetModelIndex() == MI_PUNCHBAG)
                    {
                        if (i == 0)
                            SurfaceA = 194;
                        else
                            SurfaceB = 194;
                    }
                    else if (pEntity->GetModelIndex() == MI_GRASSHOUSE)
                    {
                        if (i == 0)
                            SurfaceA = 175;
                        else
                            SurfaceB = 175;
                    }
                    else if (pEntity->GetModelIndex() == MI_IMY_GRAY_CRATE)
                    {
                        if (i == 0)
                            SurfaceA = 43;
                        else
                            SurfaceB = 43;
                    }
                    else if (pEntity->GetIsPhysical() && ((CPhysical *)pEntity)->m_nPhysicalFlags.bPoolBallPhysics)
                    {
                        if (i == 0)
                            SurfaceA = 192;
                        else
                            SurfaceB = 192;
                    }
                    break;
                }
            }
        }

        if (bForceOneShot)
            PlayOneShotCollisionSound(pEntityA, pEntityB, SurfaceA, SurfaceB, fImpulseMagnitude, vPosition);
        else
        {
            Int8 SoundStatus = GetCollisionSoundStatus(pEntityA, pEntityB, SurfaceA, SurfaceB, &CollisionIndex);

            if (bForceLooping)
            {
                if (SoundStatus == COLLISION_SOUND_LOOPING)
                {
                    m_CollisionSoundList[CollisionIndex].LoopStopTimeMs = CTimer::GetTimeInMilliseconds() + 100;

                    if (m_CollisionSoundList[CollisionIndex].pSound)
                        UpdateLoopingCollisionSound(
                            m_CollisionSoundList[CollisionIndex].pSound, m_CollisionSoundList[CollisionIndex].pEntityA,
                            m_CollisionSoundList[CollisionIndex].pEntityB,
                            m_CollisionSoundList[CollisionIndex].SurfaceA,
                            m_CollisionSoundList[CollisionIndex].SurfaceB, fImpulseMagnitude, vPosition, bForceLooping);
                }
                else
                    PlayLoopingCollisionSound(pEntityA, pEntityB, SurfaceA, SurfaceB, fImpulseMagnitude, vPosition,
                                              bForceLooping);
            }
            else
            {
                switch (SoundStatus)
                {
                case COLLISION_SOUND_ONE_SHOT:
                    PlayLoopingCollisionSound(pEntityA, pEntityB, SurfaceA, SurfaceB, fImpulseMagnitude, vPosition,
                                              false);
                    break;
                case COLLISION_SOUND_LOOPING:
                    m_CollisionSoundList[CollisionIndex].LoopStopTimeMs = CTimer::GetTimeInMilliseconds() + 100;

                    if (m_CollisionSoundList[CollisionIndex].pSound)
                        UpdateLoopingCollisionSound(
                            m_CollisionSoundList[CollisionIndex].pSound, m_CollisionSoundList[CollisionIndex].pEntityA,
                            m_CollisionSoundList[CollisionIndex].pEntityB,
                            m_CollisionSoundList[CollisionIndex].SurfaceA,
                            m_CollisionSoundList[CollisionIndex].SurfaceB, fImpulseMagnitude, vPosition, false);
                    break;
                default:
                    PlayOneShotCollisionSound(pEntityA, pEntityB, SurfaceA, SurfaceB, fImpulseMagnitude, vPosition);
                    break;
                }
            }
        }
    }
}

void CAECollisionAudioEntity::ReportBulletHit(CEntity *pHitEntity, UInt8 HitSurface, CVector &vPosition,
                                              float fAngleOfIncidence)
{
    if (!AEAudioHardware.IsSoundBankLoaded(27, 3))
        return;

    if (pHitEntity && pHitEntity->GetIsTypeVehicle())
    {
        CVehicle *pVehicle = (CVehicle *)pHitEntity;

        if (pVehicle->GetVehicleType() == VEHICLE_TYPE_BMX)
            HitSurface = 188;
        else
            HitSurface = 63;
    }

    PlayBulletHitCollisionSound(HitSurface, vPosition, fAngleOfIncidence);
}

void CAECollisionAudioEntity::ReportObjectDestruction(CEntity *pEntity)
{
    UInt8 Surface;
    short SoundID = -1;
    float fEventVolume, fFrequencyScaling;

    if (!pEntity)
        return;

    if (pEntity->GetModelIndex() == 344)
        Surface = 45;
    else if (pEntity->GetModelIndex() == MI_GRASSHOUSE)
    {
        ReportGlassCollisionEvent(125, pEntity->GetPosition(), 0);
        ReportGlassCollisionEvent(128, pEntity->GetPosition(), 600);
        return;
    }
    else
    {
        CColModel &ColModel = CModelInfo::GetModelInfo(pEntity->GetModelIndex())->GetColModel();
        CCollisionData *pColData = ColModel.GetCollisionData();

        if (!pColData)
            return;

        if (pColData->m_nNoOfSpheres > 0)
            Surface = pColData->m_pSphereArray[0].m_data.m_nSurfaceType;
        else if (pColData->m_nNoOfBoxes > 0)
            Surface = pColData->m_pBoxArray[0].m_data.m_nSurfaceType;
        else if (pColData->m_nNoOfTriangles > 0)
            Surface = pColData->m_pTriangleArray[0].m_nSurfaceType;
        else
            return;
    }

    switch (Surface)
    {
    case 45:
        SoundID = 11;
        break;
    case 42:
    case 70:
    case 172:
    case 173:
    case 174:
        SoundID = CAEAudioUtility::GetRandomNumberInRange(41, 44);
        break;
    }

    if (SoundID >= 0)
    {
        fEventVolume = m_pAudioEventVolumes[116];
        fFrequencyScaling = 1.0f;
        ScratchSound.Initialise(2, SoundID, this, pEntity->GetPosition(), fEventVolume, 2.0f, fFrequencyScaling, 1.0f,
                                0, 0, 0.0588f, 0);
        AESoundManager.RequestNewSound(&ScratchSound);
    }
}

void CAECollisionAudioEntity::ReportGlassCollisionEvent(tAudioEvent AudioEvent, CVector &vPosition, UInt32 PlayDelayMs)
{
    float fEventVolume, fFrequencyScaling = 1.0f;
    short SoundID;

    switch (AudioEvent)
    {
    case 123:
        SoundID = 51;
        break;
    case 124:
        SoundID = 68;
        break;
    case 125:
        SoundID = 56;
        fFrequencyScaling = 0.75f;
        break;
    case 126:
        SoundID = 56;
        break;
    case 127:
        SoundID = CAEAudioUtility::GetRandomNumberInRange(15, 18);
        break;
    case 128:
        SoundID = CAEAudioUtility::GetRandomNumberInRange(15, 18);
        fFrequencyScaling = 0.56f;
        break;
    default:
        return;
    }

    fEventVolume = m_pAudioEventVolumes[AudioEvent];
    ScratchSound.Initialise(2, SoundID, this, vPosition, fEventVolume, 1.5f, fFrequencyScaling, 1.0f, 0, 0, 0.0f, 0);

    if (PlayDelayMs)
    {
        ScratchSound.SetRelativeFrequency(0.0f);
        ScratchSound.SetClientVariable(CTimer::GetTimeInMilliseconds() + PlayDelayMs);
        ScratchSound.SetAudioEvent(AudioEvent);
        ScratchSound.SetEnvironment(4);
    }

    AESoundManager.RequestNewSound(&ScratchSound);
}

void CAECollisionAudioEntity::ReportWaterSplash(CPhysical *pPhysical, float fForcedVolumeOffsetdB, Bool8 bForceSplash)
{
    float fEventVolume, fFrequencyScaling;
    int OsshCategory;
    UInt32 OoshTimeMs;

    // The line table puts the z test first (the member at column 32); the other two tests' order is the one that
    // matches
    if (pPhysical->m_vecMoveSpeed.z > -0.1f && fForcedVolumeOffsetdB == -100.0f && !bForceSplash)
        return;

    if (!bForceSplash && (AESoundManager.AreSoundsOfThisEventPlayingForThisEntityAndPhysical(1, this, pPhysical) ||
                          AESoundManager.AreSoundsOfThisEventPlayingForThisEntityAndPhysical(2, this, pPhysical) ||
                          AESoundManager.AreSoundsOfThisEventPlayingForThisEntityAndPhysical(3, this, pPhysical)))
        return;

    if (!AEAudioHardware.IsSoundBankLoaded(39, 2))
    {
        if (!AudioEngine.IsLoadingTuneActive())
            AEAudioHardware.LoadSoundBank(39, 2);
        return;
    }

    fEventVolume = m_pAudioEventVolumes[118];
    OoshTimeMs = CTimer::GetTimeInMilliseconds();

    if (pPhysical->GetIsTypePed())
    {
        if (!bForceSplash)
            return;
        if (((CPed *)pPhysical)->GetPedIntelligence()->GetTaskSwim())
            return;
        OoshTimeMs += 166;
        fFrequencyScaling = 1.26f;
        OsshCategory = 2;
        fEventVolume += -6.0f;
    }
    else if (pPhysical->GetIsTypeVehicle())
    {
        OoshTimeMs += 248;
        fFrequencyScaling = 0.94f;
        OsshCategory = 3;
    }
    else
    {
        OoshTimeMs += 166;
        fFrequencyScaling = 1.26f;
        OsshCategory = 2;
        fEventVolume += -12.0f;
    }

    if (fForcedVolumeOffsetdB > -100.0f)
        fEventVolume += fForcedVolumeOffsetdB;
    else
        fEventVolume += MAX(CMaths::Log10(MIN(pPhysical->m_vecMoveSpeed.Magnitude(), 0.6f) / 0.6f) * 20.0f, -18.0f);

    ScratchSound.Initialise(2, 67, this, pPhysical->GetPosition(), fEventVolume, 2.5f, fFrequencyScaling, 1.0f, 0, 132,
                            0.0f, 0);
    ScratchSound.RegisterWithPhysicalEntity(pPhysical);
    ScratchSound.SetAudioEvent(1);
    AESoundManager.RequestNewSound(&ScratchSound);

    ScratchSound.Initialise(2, 66, this, pPhysical->GetPosition(), fEventVolume, 2.5f, 0.0f, 1.0f, 0, 132, 0.0f, 0);
    ScratchSound.RegisterWithPhysicalEntity(pPhysical);
    ScratchSound.SetAudioEvent(OsshCategory);
    ScratchSound.SetClientVariable(OoshTimeMs);
    AESoundManager.RequestNewSound(&ScratchSound);
}

void CAECollisionAudioEntity::ReportWaterSplash(CVector vPosition, float fForcedVolumeOffsetdB)
{
    float fEventVolume;

    if (!AEAudioHardware.IsSoundBankLoaded(39, 2))
    {
        if (!AudioEngine.IsLoadingTuneActive())
            AEAudioHardware.LoadSoundBank(39, 2);
        return;
    }

    fEventVolume = m_pAudioEventVolumes[118] + fForcedVolumeOffsetdB;

    ScratchSound.Initialise(2, 67, this, vPosition, fEventVolume, 2.5f, 1.26f, 1.0f, 0, 4, 0.0f, 0);
    ScratchSound.SetAudioEvent(1);
    AESoundManager.RequestNewSound(&ScratchSound);

    ScratchSound.Initialise(2, 66, this, vPosition, fEventVolume, 2.5f, 0.0f, 1.0f, 0, 4, 0.0f, 0);
    ScratchSound.SetAudioEvent(2);
    ScratchSound.SetClientVariable(CTimer::GetTimeInMilliseconds() + 166);
    AESoundManager.RequestNewSound(&ScratchSound);
}

void CAECollisionAudioEntity::Service()
{
    UInt32 CurrentTimeMs = CTimer::GetTimeInMilliseconds();

    for (int CollisionIndex = 0; CollisionIndex < 300; CollisionIndex++)
    {
        if (m_CollisionSoundList[CollisionIndex].SoundStatus == COLLISION_SOUND_LOOPING &&
            CurrentTimeMs >= m_CollisionSoundList[CollisionIndex].LoopStopTimeMs)
        {
            if (m_CollisionSoundList[CollisionIndex].pSound)
                m_CollisionSoundList[CollisionIndex].pSound->StopSoundAndForget();

            m_CollisionSoundList[CollisionIndex].pEntityA = NULL;
            m_CollisionSoundList[CollisionIndex].pEntityB = NULL;
            m_CollisionSoundList[CollisionIndex].SurfaceA = 195;
            m_CollisionSoundList[CollisionIndex].SurfaceB = 195;
            m_CollisionSoundList[CollisionIndex].pSound = NULL;

            m_CollisionSoundList[CollisionIndex].SoundStatus = COLLISION_SOUND_INACTIVE;

            m_nActiveCollisionSounds--;
        }
    }
}

void CAECollisionAudioEntity::Reset()
{
    for (int CollisionIndex = 0; CollisionIndex < 300; CollisionIndex++)
    {
        if (m_CollisionSoundList[CollisionIndex].SoundStatus == COLLISION_SOUND_LOOPING)
        {
            if (m_CollisionSoundList[CollisionIndex].pSound)
                m_CollisionSoundList[CollisionIndex].pSound->StopSoundAndForget();

            m_CollisionSoundList[CollisionIndex].pEntityA = NULL;
            m_CollisionSoundList[CollisionIndex].pEntityB = NULL;
            m_CollisionSoundList[CollisionIndex].SurfaceA = 195;
            m_CollisionSoundList[CollisionIndex].SurfaceB = 195;
            m_CollisionSoundList[CollisionIndex].pSound = NULL;

            m_CollisionSoundList[CollisionIndex].SoundStatus = COLLISION_SOUND_INACTIVE;

            m_nActiveCollisionSounds--;
        }
    }
}

void CAECollisionAudioEntity::UpdateParameters(CAESound *pSound, Int16 PlayTime)
{
    switch (pSound->GetAudioEvent())
    {
    case 128:
        if (PlayTime > -1)
        {
            if (CTimer::GetTimeInMilliseconds() >= (UInt32)pSound->GetClientVariable())
                pSound->SetRelativeFrequency(0.56f);
        }
        break;
    case 1:
        break;
    case 2:
        if (PlayTime > -1)
        {
            if (CTimer::GetTimeInMilliseconds() >= (UInt32)pSound->GetClientVariable())
                pSound->SetRelativeFrequency(1.26f);
        }
        break;
    case 3:
        if (PlayTime > -1)
        {
            if (CTimer::GetTimeInMilliseconds() >= (UInt32)pSound->GetClientVariable())
                pSound->SetRelativeFrequency(0.94f);
        }
        break;
    default:
        if (PlayTime == -1)
        {
            for (int CollisionIndex = 0; CollisionIndex < 300; CollisionIndex++)
            {
                if (m_CollisionSoundList[CollisionIndex].pSound == pSound)
                {
                    m_CollisionSoundList[CollisionIndex].pEntityA = NULL;
                    m_CollisionSoundList[CollisionIndex].pEntityB = NULL;
                    m_CollisionSoundList[CollisionIndex].SurfaceA = 195;
                    m_CollisionSoundList[CollisionIndex].SurfaceB = 195;
                    m_CollisionSoundList[CollisionIndex].pSound = NULL;

                    m_CollisionSoundList[CollisionIndex].SoundStatus = COLLISION_SOUND_INACTIVE;

                    m_nActiveCollisionSounds--;
                    return;
                }
            }
        }
        break;
    }
}

float CAECollisionAudioEntity::GetSurfaceHardnessVolumeOffset(UInt8 Surface)
{
    return CMaths::Log10(gCollisionLookup[Surface][AE_COLLISION_SURFACE_HARDNESS] / 100.0f) * 20.0f;
}

void CAECollisionAudioEntity::PlayOneShotCollisionSound(CEntity *pEntityA, CEntity *pEntityB, UInt8 SurfaceA,
                                                        UInt8 SurfaceB, float fImpulseMagnitude, CVector &vPosition)
{
    UInt8 Surface, OtherSurface;
    short SoundID, BankSlotID;
    Int16 PlayPercentage;
    float fVolume, fSurfaceImpulseMagnitude;
    CEntity *pEntity, *pOtherEntity;
    CAESound newSound;
    CAESound *pSound;

    for (int i = 0; i < 2; i++)
    {
        if (i == 0)
        {
            Surface = SurfaceA;
            OtherSurface = SurfaceB;
            pEntity = pEntityA;
            pOtherEntity = pEntityB;
        }
        else
        {
            Surface = SurfaceB;
            OtherSurface = SurfaceA;
            pEntity = pEntityB;
            pOtherEntity = pEntityA;
        }

        if (Surface >= 195)
            continue;

        if (Surface == 192 && OtherSurface == 192)
        {
            if (!AEAudioHardware.IsSoundBankLoaded(296, 29))
                return;
            fImpulseMagnitude *= 5.0f;
            BankSlotID = 29;
        }
        else if (Surface == 192 || OtherSurface == 192)
            return;
        else
        {
            switch (Surface)
            {
            case 193:
                if (!AEAudioHardware.IsSoundBankLoaded(160, 29))
                    return;
                BankSlotID = 29;
                break;
            case 194:
                if (!AEAudioHardware.IsSoundBankLoaded(226, 29))
                    return;
                BankSlotID = 29;
                break;
            default:
                BankSlotID = 2;
                break;
            }
        }

        SoundID = ChooseCollisionSoundID(Surface);
        if (SoundID == -1)
            continue;

        fSurfaceImpulseMagnitude = fImpulseMagnitude * gCollisionLookup[OtherSurface][AE_COLLISION_SURFACE_HARDNESS];
        fSurfaceImpulseMagnitude /= 100.0f;

        if (Surface == 188 && OtherSurface == 62)
            fSurfaceImpulseMagnitude *= 10.0f;

        PlayPercentage = 100 - MIN((int)CMaths::Floor(fSurfaceImpulseMagnitude * 500.0f), 100);
        if (PlayPercentage > 99)
            continue;

        fVolume = m_pAudioEventVolumes[116] + -3.0f;

        if (PlayPercentage > gCollisionLookup[Surface][AE_COLLISION_SURFACE_MAX_START_PERCENTAGE])
        {
            fVolume +=
                CMaths::Log10((float)(100 - PlayPercentage) /
                              (float)(100 - gCollisionLookup[Surface][AE_COLLISION_SURFACE_MAX_START_PERCENTAGE])) *
                20.0f;
            PlayPercentage = gCollisionLookup[Surface][AE_COLLISION_SURFACE_MAX_START_PERCENTAGE];
        }

        if (fVolume > -100.0f)
        {
            newSound.Initialise(BankSlotID, SoundID, this, vPosition, fVolume, 2.0f, 1.0f, 1.0f, 0, 0x424, 0.02f,
                                PlayPercentage);
            pSound = AESoundManager.RequestNewSound(&newSound);
            AddCollisionSoundIDToHistory(Surface, SoundID);

            if (pSound)
                AddCollisionSoundToList(pEntity, pOtherEntity, SurfaceA, SurfaceB, pSound, COLLISION_SOUND_ONE_SHOT);
        }
    }
}

void CAECollisionAudioEntity::PlayLoopingCollisionSound(CEntity *pEntityA, CEntity *pEntityB, UInt8 SurfaceA,
                                                        UInt8 SurfaceB, float fImpulseMagnitude, CVector &vPosition,
                                                        Bool8 bForceLooping)
{
    short SoundID;
    float fRelSpeed = 0.0f, fScalingFactor = 0.0f, fVolume = -100.0f, fRelativeFrequency;
    CAESound newSound;
    CAESound *pSound;
    CPhysical *pPhysicalA = (CPhysical *)pEntityA;
    CPhysical *pPhysicalB = (CPhysical *)pEntityB;

    if (SurfaceA == 63 && SurfaceB == 63)
    {
        fRelSpeed = CMaths::Sqrt((pPhysicalA->m_vecMoveSpeed - pPhysicalB->m_vecMoveSpeed).MagnitudeSqr() >
                                         (pPhysicalA->m_vecTurnSpeed - pPhysicalB->m_vecTurnSpeed).MagnitudeSqr()
                                     ? (pPhysicalA->m_vecMoveSpeed - pPhysicalB->m_vecMoveSpeed).MagnitudeSqr()
                                     : (pPhysicalA->m_vecTurnSpeed - pPhysicalB->m_vecTurnSpeed).MagnitudeSqr());
    }
    else if ((SurfaceB != 62 && SurfaceA == 63) || (SurfaceB == 63 && SurfaceA != 62))
    {
        fRelSpeed = CMaths::Sqrt((pPhysicalA->m_vecMoveSpeed.MagnitudeSqr() > pPhysicalA->m_vecTurnSpeed.MagnitudeSqr()
                                      ? pPhysicalA->m_vecMoveSpeed
                                      : pPhysicalA->m_vecTurnSpeed)
                                     .MagnitudeSqr());
    }

    if (fRelSpeed != 0.0f)
    {
        fScalingFactor = fRelSpeed * ((float)gCollisionLookup[SurfaceA][AE_COLLISION_SURFACE_HARDNESS] *
                                      gCollisionLookup[SurfaceB][AE_COLLISION_SURFACE_HARDNESS] / 10000.0f);
        fScalingFactor = CMaths::Min(CMaths::Sqrt(fScalingFactor) * 3.0f, 0.3f);

        if (bForceLooping)
            fScalingFactor /= 6.0f;

        fVolume = m_pAudioEventVolumes[116] + CMaths::Log10(CMaths::Min(fScalingFactor / 0.75f, 1.0f)) * 20.0f;
    }

    fRelativeFrequency = CMaths::Max(fScalingFactor, 0.75f) * 0.8f;

    if (SurfaceInfos_IsAudioGrass(&g_surfaceInfos, SurfaceA) || SurfaceInfos_IsAudioGrass(&g_surfaceInfos, SurfaceB))
        SoundID = 0;
    else if (SurfaceInfos_IsAudioWater(&g_surfaceInfos, SurfaceA) ||
             SurfaceInfos_IsAudioWater(&g_surfaceInfos, SurfaceB))
        SoundID = 3;
    else if (SurfaceInfos_IsAudioMetal(&g_surfaceInfos, SurfaceA) ||
             SurfaceInfos_IsAudioMetal(&g_surfaceInfos, SurfaceB))
        SoundID = 2;
    else
        SoundID = 1;

    newSound.Initialise(2, SoundID, this, vPosition, fVolume, 2.0f, fRelativeFrequency, 1.0f, 0, 4, 0.0f, 0);
    pSound = AESoundManager.RequestNewSound(&newSound);

    if (pSound)
        AddCollisionSoundToList(pEntityA, pEntityB, SurfaceA, SurfaceB, pSound, COLLISION_SOUND_LOOPING);
}

void CAECollisionAudioEntity::PlayBulletHitCollisionSound(UInt8 HitSurface, CVector &vPosition, float fAngleOfIncidence)
{
    short SoundID = -1;
    float fVolume, fRolloff;
    CAESound newSound;

    if (HitSurface >= 195)
        return;

    fVolume = m_pAudioEventVolumes[117];

    if (HitSurface == 62)
    {
        fRolloff = 1.5f;
        do
            SoundID = CAEAudioUtility::GetRandomNumberInRange(7, 9);
        while (SoundID == m_nLastBulletHitSoundID);
    }
    else if (SurfaceInfos_IsAudioWater(&g_surfaceInfos, HitSurface))
    {
        do
            SoundID = CAEAudioUtility::GetRandomNumberInRange(16, 18);
        while (SoundID == m_nLastBulletHitSoundID);
        fVolume += 6.0f;
        fRolloff = 2.0f;
    }
    else if (SurfaceInfos_IsAudioWood(&g_surfaceInfos, HitSurface))
    {
        fRolloff = 1.5f;
        do
            SoundID = CAEAudioUtility::GetRandomNumberInRange(19, 21);
        while (SoundID == m_nLastBulletHitSoundID);
    }
    else if (SurfaceInfos_IsAudioMetal(&g_surfaceInfos, HitSurface))
    {
        fRolloff = 1.5f;
        if (CAEAudioUtility::ResolveProbability((90.0f - fAngleOfIncidence) / 180.0f))
        {
            do
                SoundID = CAEAudioUtility::GetRandomNumberInRange(10, 12);
            while (SoundID == m_nLastBulletHitSoundID);
        }
        else
        {
            do
                SoundID = CAEAudioUtility::GetRandomNumberInRange(4, 6);
            while (SoundID == m_nLastBulletHitSoundID);
        }
    }
    else if (SurfaceInfos_IsAudioConcrete(&g_surfaceInfos, HitSurface) ||
             SurfaceInfos_IsAudioGravel(&g_surfaceInfos, HitSurface) ||
             SurfaceInfos_IsAudioTile(&g_surfaceInfos, HitSurface))
    {
        fRolloff = 1.5f;
        do
            SoundID = CAEAudioUtility::GetRandomNumberInRange(13, 15);
        while (SoundID == m_nLastBulletHitSoundID);
    }
    else
    {
        fRolloff = 1.5f;
        do
            SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 3);
        while (SoundID == m_nLastBulletHitSoundID);
    }

    if (SoundID >= 0)
    {
        newSound.Initialise(3, SoundID, this, vPosition, fVolume, fRolloff, 1.0f, 1.0f, 0, 0, 0.02f, 0);
        AESoundManager.RequestNewSound(&newSound);
        m_nLastBulletHitSoundID = SoundID;
    }
}

void CAECollisionAudioEntity::UpdateLoopingCollisionSound(CAESound *pSound, CEntity *pEntityA, CEntity *pEntityB,
                                                          UInt8 SurfaceA, UInt8 SurfaceB, float fImpulseMagnitude,
                                                          CVector &vPosition, Bool8 bForceLooping)
{
    float fRelSpeed = 0.0f, fScalingFactor, fVolume, fCurrentVolume, fRelativeFrequency;
    float fCurrentRelativeFrequency;
    CPhysical *pPhysicalA = (CPhysical *)pEntityA;
    CPhysical *pPhysicalB = (CPhysical *)pEntityB;

    if (SurfaceA == 63 && SurfaceB == 63)
    {
        fRelSpeed = CMaths::Sqrt((pPhysicalA->m_vecMoveSpeed - pPhysicalB->m_vecMoveSpeed).MagnitudeSqr() >
                                         (pPhysicalA->m_vecTurnSpeed - pPhysicalB->m_vecTurnSpeed).MagnitudeSqr()
                                     ? (pPhysicalA->m_vecMoveSpeed - pPhysicalB->m_vecMoveSpeed).MagnitudeSqr()
                                     : (pPhysicalA->m_vecTurnSpeed - pPhysicalB->m_vecTurnSpeed).MagnitudeSqr());
    }
    else if ((SurfaceB != 62 && SurfaceA == 63) || (SurfaceB == 63 && SurfaceA != 62))
    {
        fRelSpeed = CMaths::Sqrt((pPhysicalA->m_vecMoveSpeed.MagnitudeSqr() > pPhysicalA->m_vecTurnSpeed.MagnitudeSqr()
                                      ? pPhysicalA->m_vecMoveSpeed
                                      : pPhysicalA->m_vecTurnSpeed)
                                     .MagnitudeSqr());
    }

    fScalingFactor = fRelSpeed * ((float)gCollisionLookup[SurfaceA][AE_COLLISION_SURFACE_HARDNESS] *
                                  gCollisionLookup[SurfaceB][AE_COLLISION_SURFACE_HARDNESS] / 10000.0f);
    fScalingFactor = CMaths::Min(fScalingFactor * 3.0f, 1.0f);

    if (bForceLooping)
        fScalingFactor /= 6.0f;

    fVolume = m_pAudioEventVolumes[116] + CMaths::Log10(CMaths::Min(fScalingFactor / 0.75f, 1.0f)) * 20.0f;
    fRelativeFrequency = CMaths::Max(fScalingFactor, 0.75f) * 0.8f;

    fCurrentVolume = pSound->GetEmittedVolume();
    if (fVolume > fCurrentVolume)
        pSound->SetEmittedVolume(CMaths::Min(fCurrentVolume + 1.0f, fVolume));
    else if (fVolume < fCurrentVolume)
        pSound->SetEmittedVolume(CMaths::Max(fCurrentVolume + -1.0f, fVolume));

    fCurrentRelativeFrequency = pSound->GetRelativeFrequency();
    if (fRelativeFrequency > fCurrentRelativeFrequency)
        pSound->SetRelativeFrequency(CMaths::Min(fCurrentRelativeFrequency + 0.1f, fRelativeFrequency));
    else if (fRelativeFrequency < fCurrentRelativeFrequency)
        pSound->SetRelativeFrequency(CMaths::Max(fCurrentRelativeFrequency + -0.1f, fRelativeFrequency));

    pSound->SetPosition(vPosition);
}

Int8 CAECollisionAudioEntity::GetCollisionSoundStatus(CEntity *pEntityA, CEntity *pEntityB, UInt8 SurfaceA,
                                                      UInt8 SurfaceB, int *pCollisionIndex)
{
    int CollisionIndex;
    Int8 SoundStatus = COLLISION_SOUND_INACTIVE;

    for (CollisionIndex = 0; CollisionIndex < 300; CollisionIndex++)
    {
        if ((m_CollisionSoundList[CollisionIndex].pEntityA == pEntityA &&
             m_CollisionSoundList[CollisionIndex].pEntityB == pEntityB) ||
            (m_CollisionSoundList[CollisionIndex].pEntityA == pEntityB &&
             m_CollisionSoundList[CollisionIndex].pEntityB == pEntityA))
        {
            SoundStatus = m_CollisionSoundList[CollisionIndex].SoundStatus;
            if (SoundStatus == COLLISION_SOUND_LOOPING)
                break;
        }
    }

    *pCollisionIndex = CollisionIndex;
    return SoundStatus;
}

short CAECollisionAudioEntity::ChooseCollisionSoundID(UInt8 Surface)
{
    short SoundID = gCollisionLookup[Surface][AE_COLLISION_SURFACE_FIRST_SOUND_ID];

    if (gCollisionLookup[Surface][AE_COLLISION_SURFACE_FIRST_SOUND_ID] !=
        gCollisionLookup[Surface][AE_COLLISION_SURFACE_LAST_SOUND_ID])
    {
        do
            SoundID =
                CAEAudioUtility::GetRandomNumberInRange(gCollisionLookup[Surface][AE_COLLISION_SURFACE_FIRST_SOUND_ID],
                                                        gCollisionLookup[Surface][AE_COLLISION_SURFACE_LAST_SOUND_ID]);
        while (SoundID == m_CollisionSoundIDHistory[Surface]);
    }

    return SoundID;
}

void CAECollisionAudioEntity::AddCollisionSoundIDToHistory(UInt8 Surface, short SoundID)
{
    m_CollisionSoundIDHistory[Surface] = SoundID;
}

void CAECollisionAudioEntity::AddCollisionSoundToList(CEntity *pEntityA, CEntity *pEntityB, UInt8 SurfaceA,
                                                      UInt8 SurfaceB, CAESound *pSound, int SoundStatus)
{
    for (int CollisionIndex = 0; CollisionIndex < 300; CollisionIndex++)
    {
        if (m_CollisionSoundList[CollisionIndex].pSound == NULL)
        {
            m_CollisionSoundList[CollisionIndex].pEntityA = pEntityA;
            m_CollisionSoundList[CollisionIndex].pEntityB = pEntityB;
            m_CollisionSoundList[CollisionIndex].SurfaceA = SurfaceA;
            m_CollisionSoundList[CollisionIndex].SurfaceB = SurfaceB;
            m_CollisionSoundList[CollisionIndex].pSound = pSound;
            m_CollisionSoundList[CollisionIndex].SoundStatus = SoundStatus;

            if (SoundStatus == COLLISION_SOUND_LOOPING)
                m_CollisionSoundList[CollisionIndex].LoopStopTimeMs = CTimer::GetTimeInMilliseconds() + 100;
            else
                m_CollisionSoundList[CollisionIndex].LoopStopTimeMs = 0;

            m_nActiveCollisionSounds++;
            return;
        }
    }
}
