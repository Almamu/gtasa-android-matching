// Not matching yet (3 of 5 functions match with `tools/funcdiff.py`; build it from `src/Code/Audio/` to check):
// - CAEWeatherAudioEntity::UpdateParameters: 2740 bytes against 2764. In the wind-frequency step-down (line 408) the
//   original computes `Max(sfOldFreqLeft - 0.1f, 1.0f)` as vcmpe + a predicated vorrgt into the 1.0 in s0 and keeps
//   the "equal" path as its own block (SetRelativeFrequency(old) without storing sfOldFreqLeft); ours folds it into
//   vmax (ternary, >=/<, if/else, diamonds and chained assignments tried).
//   Deep dive 2026-10-31: the original's IR kept that MAX as a branch, not a select. In our -O2 IR (with
//   `sfOldFreqLeft = MIN(...)` / `= MAX(...)` in the two arms and one SetRelativeFrequency(sfOldFreqLeft) at line 413,
//   as the line table says), replacing `select (fcmp ogt a, 1.0), a, 1.0` by `br` to a block passing `a` (the false
//   edge passing 1.0 straight to the shared store block's phi) and compiling backend-only matches all 2764 bytes:
//   the if-converter predicates the phi copy (`vorrgt` is a widened COPY). SimplifyCFG's SpeculativelyExecuteBB
//   refuses branches on an fcmp, so only FoldTwoEntryPHINode could have made the select: in the original something
//   kept it from folding the MAX's diamond (a phi with more than two entries, or arms too costly to speculate).
//   Dropping `nnan` from the fcmp instead gives 2764 bytes with `vmovgt.f32` for `vorrgt`. Not found: MIN/MAX
//   argument orders, `fWindFreq` (the DWARF has it, no location) as the phi, nested else, a static bound.
// - CAEWeatherAudioEntity::AddAudioEvent: 652 bytes against 656, register allocation only: the original keeps the
//   SetAudioEvent value (1, then 2) in r8 and rematerialises the -100.0 volume; ours keeps -100.0 in r8.
//   The line table writes the frequency `0.4f *` (649:55) then `gfThunderFrequencyVariations[ThunderFrequencyIndex] *
//   0.8909f` on the next line (650:3, 650:55), and the volume of the last two as `MIN(fEventVolume, 0.0f)` (a macro
//   at 663:3); the original computes fEventVolume (`vol + Log10(...) * 20.0f`, line 639) only at its first use.
//   Neither form changes the allocation (tried 2026-10-31).
#include "AEWeatherAudioEntity.h"
#include "AEAudioHardware.h"
#include "AEAudioUtility.h"
#include "AESoundManager.h"
#include "AETwinLoopSoundManager.h"
#include "../Collision/ColPoint.h"
#include "../Core/Camera.h"
#include "../Core/Game.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Maths/Maths.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/weather.h"
#include "../Renderer/zonecull.h"
#include "../Vehicles/Vehicle.h"

float gfThunderFrequencyVariations[3] = {1.15f, 1.0f, 0.85f};

float CAEWeatherAudioEntity::m_sfRainVolume = -100.0f;
Int16 CAEWeatherAudioEntity::m_snLastRainDropSoundID = 2;
CAETwinLoopSoundEntity CAEWeatherAudioEntity::m_sRainSoundL;
CAETwinLoopSoundEntity CAEWeatherAudioEntity::m_sRainSoundR;

static float sfWindOffset;
static bool sbWindOffset = true;
static float sfWindFreq;
static float sfOldFreqLeft = 1.0f;
static float fWindRatioLowerRange[3][2] = {{0.0f, 0.0f}, {0.3f, 0.4f}, {1.0001f, 0.5f}};
static float fWindRatioUpperRange[3][2] = {{0.0f, 0.5f}, {0.3f, 1.0f}, {1.0001f, 1.0f}};

void CAEWeatherAudioEntity::StaticReset()
{
    m_sfRainVolume = -100.0f;

    if (m_sRainSoundL.GetCurrentlyInUse())
        m_sRainSoundL.StopSoundAndForget();
    if (m_sRainSoundR.GetCurrentlyInUse())
        m_sRainSoundR.StopSoundAndForget();
}

void CAEWeatherAudioEntity::Service()
{
    Int16 RainDropSoundID;
    float fNewRainVolume, fRainDropVolume;
    CVector vLeft(-1.0f, 0.0f, 0.0f);
    CVector vLeft65(-0.906f, 0.423f, 0.0f);
    CVector vLeft115(-0.906f, -0.423f, 0.0f);
    CVector vRight(1.0f, 0.0f, 0.0f);
    CVector vRight65(0.906f, 0.423f, 0.0f);
    CVector vRight115(0.906f, -0.423f, 0.0f);
    CVector vRainDropPosition;
    CAESound newSound;

    if (CGame::currArea == 0)
    {
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(3, this))
        {
            if (AEAudioHardware.IsSoundBankLoaded(59, 0))
            {
                newSound.Initialise(0, 0, this, vLeft65, -50.0f, 1.0f, 1.0f, 1.0f, 0, 0x1005, 0.0f, 0);
                newSound.SetAudioEvent(3);
                AESoundManager.RequestNewSound(&newSound);

                newSound.Initialise(0, 0, this, vRight65, -50.0f, 1.0f, 1.0f, 1.0f, 0, 0x1025, 0.0f, 50);
                newSound.SetAudioEvent(3);
                AESoundManager.RequestNewSound(&newSound);
            }
            else
                AEAudioHardware.LoadSoundBank(59, 0);
        }

        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(4, this))
        {
            if (AEAudioHardware.IsSoundBankLoaded(59, 0))
            {
                newSound.Initialise(0, 29, this, vLeft65, -50.0f, 1.0f, 1.0f, 1.0f, 0, 0x1005, 0.0f, 0);
                newSound.SetAudioEvent(4);
                AESoundManager.RequestNewSound(&newSound);
            }
            else
                AEAudioHardware.LoadSoundBank(59, 0);
        }

        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(5, this))
        {
            if (AEAudioHardware.IsSoundBankLoaded(59, 0))
            {
                newSound.Initialise(0, 30, this, vRight65, -50.0f, 1.0f, 1.0f, 1.0f, 0, 0x1025, 0.0f, 50);
                newSound.SetAudioEvent(5);
                AESoundManager.RequestNewSound(&newSound);
            }
            else
                AEAudioHardware.LoadSoundBank(59, 0);
        }
    }

    fNewRainVolume = -100.0f;
    if (CWeather::Rain > 0.0f && !CCullZones::PlayerNoRain() && !CCullZones::CamNoRain())
    {
        if (!CGame::currArea)
        {
            m_sfRainVolume = m_sfRainVolume > -50.0f ? m_sfRainVolume : -50.0f;
            fNewRainVolume =
                m_pAudioEventVolumes[143] +
                CMaths::Log10((CWeather::Rain - 0.2f > 0.0f ? CWeather::Rain - 0.2f : 0.0f) / 0.8f) * 20.0f;
        }
    }

    if (fNewRainVolume < m_sfRainVolume)
        m_sfRainVolume = m_sfRainVolume - 0.5f > fNewRainVolume ? m_sfRainVolume - 0.5f : fNewRainVolume;
    else if (fNewRainVolume > m_sfRainVolume)
        m_sfRainVolume = m_sfRainVolume + 0.5f < fNewRainVolume ? m_sfRainVolume + 0.5f : fNewRainVolume;

    if (fNewRainVolume == -100.0f && m_sfRainVolume <= -50.0f)
    {
        m_sfRainVolume = -100.0f;

        if (m_sRainSoundL.GetCurrentlyInUse())
            m_sRainSoundL.StopSoundAndForget();
        if (m_sRainSoundR.GetCurrentlyInUse())
            m_sRainSoundR.StopSoundAndForget();
    }
    else
    {
        if (m_sRainSoundL.GetCurrentlyInUse())
        {
            m_sRainSoundL.UpdateTwinLoopSound(vLeft65, m_sfRainVolume, 1.0f);

            if (m_sRainSoundL.DoSoundsSwitchThisFrame())
            {
                RainDropSoundID = m_snLastRainDropSoundID + 1;
                if (RainDropSoundID > 11)
                    RainDropSoundID = 2;

                fRainDropVolume = m_sfRainVolume + -15.0f + CAEAudioUtility::GetRandomNumberInRange(-6.0f, 6.0f);

                if (CAEAudioUtility::ResolveProbability(0.5f))
                    vRainDropPosition = vLeft65;
                else
                    vRainDropPosition = vLeft115;

                newSound.Initialise(6, RainDropSoundID, this, vRainDropPosition, fRainDropVolume, 1.0f, 1.0f, 1.0f, 0,
                                    0, 0.0f, 0);
                newSound.SetEnvironment(3);
                AESoundManager.RequestNewSound(&newSound);

                m_snLastRainDropSoundID = RainDropSoundID;
            }
        }
        else
        {
            if (!AEAudioHardware.IsSoundBankLoaded(105, 6))
            {
                AEAudioHardware.LoadSoundBank(105, 6);
                return;
            }

            m_sRainSoundL.Initialise(6, 1, 0, this, 65, 350, 0, 0);
            m_sRainSoundL.PlayTwinLoopSound(vLeft65, m_sfRainVolume, 1.0f, 1.0f, 1.0f, 35);
        }

        if (m_sRainSoundR.GetCurrentlyInUse())
        {
            m_sRainSoundR.UpdateTwinLoopSound(vRight65, m_sfRainVolume, 1.0f);

            if (m_sRainSoundR.DoSoundsSwitchThisFrame())
            {
                RainDropSoundID = m_snLastRainDropSoundID + 1;
                if (RainDropSoundID > 11)
                    RainDropSoundID = 2;

                fRainDropVolume = m_sfRainVolume + -15.0f + CAEAudioUtility::GetRandomNumberInRange(-6.0f, 6.0f);

                if (CAEAudioUtility::ResolveProbability(0.5f))
                    vRainDropPosition = vRight65;
                else
                    vRainDropPosition = vRight115;

                newSound.Initialise(6, RainDropSoundID, this, vRainDropPosition, fRainDropVolume, 1.0f, 1.0f, 1.0f, 0,
                                    0, 0.0f, 0);
                newSound.SetEnvironment(3);
                AESoundManager.RequestNewSound(&newSound);

                m_snLastRainDropSoundID = RainDropSoundID;
            }
        }
        else
        {
            if (!AEAudioHardware.IsSoundBankLoaded(105, 6))
            {
                AEAudioHardware.LoadSoundBank(105, 6);
                return;
            }

            m_sRainSoundR.Initialise(6, 0, 1, this, 65, 350, 50, 50);
            m_sRainSoundR.PlayTwinLoopSound(vRight65, m_sfRainVolume, 1.0f, 1.0f, 1.0f, 35);
        }
    }
}

void CAEWeatherAudioEntity::UpdateParameters(CAESound *pSound, Int16 PlayTime)
{
    UInt32 FadeInMs;
    float fEventVolume, fLinearVolume, fCityNoiseVolumeBoost, fMaxWindVolume, fOldEmittedVolume, fMaxCityNoiseVolume;
    float fRelativeVelocity, fCityNoiseFrequencyScaling;
    static float fCityNoiseVolumeBoostResidueLeft = 0.0f;
    static float fCityNoiseVolumeBoostResidueRight = 0.0f;
    CVector vLeft65(-0.906f, 0.423f, 0.0f);
    CVector vRight65(0.906f, 0.423f, 0.0f);
    CVector vPlayerMoveSpeed;
    CVector vEntityMoveSpeed;
    CVector vRelativeMoveSpeed;
    static CEntity *pLastEntityLeft = NULL;
    static CEntity *pLastEntityRight = NULL;
    float fHeightRatio, fWindRatioLower, fWindRatioUpper, fWind, fWindRatio, fWindFreq;

    if (PlayTime > 0)
    {
        switch (pSound->GetAudioEvent())
        {
        case 1:
            fEventVolume =
                m_pAudioEventVolumes[141] + CMaths::Log10(CWeather::LightningDuration * 0.75f / 20.0f + 0.25f) * 20.0f;
            FadeInMs = (1 - CWeather::LightningDuration / 20) * 500 + 100;

            if (PlayTime <= FadeInMs)
                pSound->SetEmittedVolume(fEventVolume + CMaths::Log10((float)PlayTime / FadeInMs) * 20.0f);
            else if (fEventVolume > 0.0f && PlayTime <= FadeInMs + 200)
            {
                fLinearVolume = CMaths::Pow(10.0f, fEventVolume / 20.0f);
                pSound->SetEmittedVolume(
                    CMaths::Log10(fLinearVolume + (1.0f - fLinearVolume) * (PlayTime - FadeInMs) / 200.0f) * 20.0f);
            }
            else
                pSound->SetEmittedVolume(fEventVolume < 0.0f ? fEventVolume : 0.0f);
            break;

        case 4:
        case 5:
            fHeightRatio =
                (((TheCamera.GetPosition().z / 500.0f) > 1.0f ? 1.0f : (TheCamera.GetPosition().z / 500.0f)) < 0.0f
                     ? 0.0f
                     : ((TheCamera.GetPosition().z / 500.0f) > 1.0f ? 1.0f : (TheCamera.GetPosition().z / 500.0f)));
            fWindRatioLower = CAEAudioUtility::GetPiecewiseLinear(fHeightRatio, 3, fWindRatioLowerRange);
            fWindRatioUpper = CAEAudioUtility::GetPiecewiseLinear(fHeightRatio, 3, fWindRatioUpperRange);
            fWind = CWeather::WindClipped < 1.0f ? CWeather::WindClipped : 1.0f;
            fWind = fWind > 0.0f ? fWind : 0.0f;
            fWindRatio = fWindRatioLower + (fWindRatioUpper - fWindRatioLower) * fWind;

            if (CAEAudioUtility::ResolveProbability(0.07f))
                sbWindOffset = !sbWindOffset;

            sfWindOffset = fWindRatio * 21.0f * (sbWindOffset ? 1.0f : 0.0f);
            sfWindFreq = fWindRatio * 1.2f * (sbWindOffset ? 1.0f : 0.0f);

            if (CGame::currArea == 0)
            {
                fMaxWindVolume = sfWindOffset + -33.0f;

                if (pSound->GetEmittedVolume() < fMaxWindVolume)
                    pSound->SetEmittedVolume(pSound->GetEmittedVolume() + 0.6f < fMaxWindVolume
                                                 ? pSound->GetEmittedVolume() + 0.6f
                                                 : fMaxWindVolume);
                else if (pSound->GetEmittedVolume() > fMaxWindVolume)
                    pSound->SetEmittedVolume(pSound->GetEmittedVolume() - 0.6f > fMaxWindVolume
                                                 ? pSound->GetEmittedVolume() - 0.6f
                                                 : fMaxWindVolume);

                if (sfOldFreqLeft < sfWindFreq)
                {
                    fWindFreq = sfOldFreqLeft + 0.1f < sfWindFreq ? sfOldFreqLeft + 0.1f : sfWindFreq;
                    sfOldFreqLeft = fWindFreq;
                }
                else if (sfOldFreqLeft > sfWindFreq)
                {
                    fWindFreq = sfOldFreqLeft - 0.1f > 1.0f ? sfOldFreqLeft - 0.1f : 1.0f;
                    sfOldFreqLeft = fWindFreq;
                }
                else
                    fWindFreq = sfOldFreqLeft;

                pSound->SetRelativeFrequency(fWindFreq);
            }
            else
            {
                if (pSound->GetEmittedVolume() > -50.0f)
                    pSound->SetEmittedVolume(
                        pSound->GetEmittedVolume() - 0.6f > -50.0f ? pSound->GetEmittedVolume() - 0.6f : -50.0f);
                else
                    pSound->StopSoundAndForget();
            }
            break;

        case 3:
            if (CGame::currArea == 0)
            {
                fEventVolume = m_pAudioEventVolumes[144];

                CVector vCentre = TheCamera.GetPosition();
                CPlayerPed *pPlayerPed = FindPlayerPed(-1);
                if (pPlayerPed)
                    vCentre.z = pPlayerPed->GetPosition().z;

                CVector vLeftStartOffset = TheCamera.GetRight();
                vLeftStartOffset.Normalise();
                CVector vLeftEndOffset = vLeftStartOffset * 4.0f;

                CEntity *pEntity = NULL;
                CColPoint CamColPoint;

                fCityNoiseFrequencyScaling = 1.0f;
                fCityNoiseVolumeBoost = 0.0f;

                if (*pSound->GetpPosition() == vLeft65)
                {
                    CWorld::ProcessLineOfSight(vCentre + vLeftStartOffset, vCentre + vLeftEndOffset, CamColPoint,
                                               pEntity, true, true, false, true, true, false, false, false);

                    if (pEntity && pEntity != pLastEntityLeft &&
                        CMaths::Abs(TheCamera.GetPosition().z - vCentre.z) < 6.0f)
                    {
                        vPlayerMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                        if (pPlayerPed && pPlayerPed->m_nPedFlags.bInVehicle && pPlayerPed->m_pMyVehicle)
                            vPlayerMoveSpeed = pPlayerPed->m_pMyVehicle->GetMoveSpeed();

                        vEntityMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                        if (pEntity->GetIsPhysical())
                            vEntityMoveSpeed = ((CPhysical *)pEntity)->GetMoveSpeed();

                        CVector vFront = TheCamera.GetForward();
                        vFront.Normalise();
                        vRelativeMoveSpeed = DotProduct(vPlayerMoveSpeed, vFront) * vFront -
                                             DotProduct(vEntityMoveSpeed, vFront) * vFront;
                        fRelativeVelocity = vRelativeMoveSpeed.Magnitude();

                        if (fRelativeVelocity > 0.35f)
                        {
                            float fVelocityScalingFactor = (fRelativeVelocity - 0.35f) / (1.3f - 0.35f);
                            CVector vRelativeDistance = vCentre + vLeftStartOffset - CamColPoint.GetPosition();
                            float fDistanceScalingFactor = vRelativeDistance.Magnitude() / -6.0f + 1.0f;
                            fCityNoiseVolumeBoost =
                                CMaths::Log10(fVelocityScalingFactor * fDistanceScalingFactor) * 20.0f + 30.0f;
                            fCityNoiseFrequencyScaling = fVelocityScalingFactor * 1.75f + 1.75f;
                        }
                    }

                    fMaxCityNoiseVolume = fEventVolume + fCityNoiseVolumeBoost;
                    if (pSound->GetEmittedVolume() < fMaxCityNoiseVolume)
                    {
                        fOldEmittedVolume = pSound->GetEmittedVolume() + 0.3f;
                        pSound->SetEmittedVolume(fCityNoiseVolumeBoost + fOldEmittedVolume < fMaxCityNoiseVolume
                                                     ? fCityNoiseVolumeBoost + fOldEmittedVolume
                                                     : fMaxCityNoiseVolume);
                        fCityNoiseVolumeBoostResidueLeft = fCityNoiseVolumeBoost;
                    }
                    else if (pSound->GetEmittedVolume() > fMaxCityNoiseVolume)
                    {
                        fOldEmittedVolume = pSound->GetEmittedVolume() - 0.3f;
                        if (fCityNoiseVolumeBoostResidueLeft > 0.0f)
                        {
                            fCityNoiseVolumeBoost =
                                fCityNoiseVolumeBoostResidueLeft < 1.3f ? fCityNoiseVolumeBoostResidueLeft : 1.3f;
                            pSound->SetEmittedVolume(
                                (fOldEmittedVolume - fCityNoiseVolumeBoost > fEventVolume - fCityNoiseVolumeBoost
                                     ? fOldEmittedVolume
                                     : fEventVolume) -
                                fCityNoiseVolumeBoost);
                            fCityNoiseVolumeBoostResidueLeft -= fCityNoiseVolumeBoost;
                        }
                        else
                            pSound->SetEmittedVolume(fOldEmittedVolume > fEventVolume ? fOldEmittedVolume
                                                                                      : fEventVolume);
                    }
                    pLastEntityLeft = pEntity;
                    pSound->SetRelativeFrequency(fCityNoiseFrequencyScaling);
                }
                else
                {
                    CVector vRightStartOffset = -vLeftStartOffset;
                    CVector vRightEndOffset = -vLeftEndOffset;

                    CWorld::ProcessLineOfSight(vCentre + vRightStartOffset, vCentre + vRightEndOffset, CamColPoint,
                                               pEntity, true, true, false, true, true, false, false, false);

                    if (pEntity && pEntity != pLastEntityRight &&
                        CMaths::Abs(TheCamera.GetPosition().z - vCentre.z) < 6.0f)
                    {
                        vPlayerMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                        if (pPlayerPed && pPlayerPed->m_nPedFlags.bInVehicle && pPlayerPed->m_pMyVehicle)
                            vPlayerMoveSpeed = pPlayerPed->m_pMyVehicle->GetMoveSpeed();

                        vEntityMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                        if (pEntity->GetIsPhysical())
                            vEntityMoveSpeed = ((CPhysical *)pEntity)->GetMoveSpeed();

                        CVector vFront = TheCamera.GetForward();
                        vFront.Normalise();
                        vRelativeMoveSpeed = DotProduct(vPlayerMoveSpeed, vFront) * vFront -
                                             DotProduct(vEntityMoveSpeed, vFront) * vFront;
                        fRelativeVelocity = vRelativeMoveSpeed.Magnitude();

                        if (fRelativeVelocity > 0.35f)
                        {
                            float fVelocityScalingFactor = (fRelativeVelocity - 0.35f) / (1.3f - 0.35f);
                            CVector vRelativeDistance = vCentre + vLeftStartOffset - CamColPoint.GetPosition();
                            float fDistanceScalingFactor = vRelativeDistance.Magnitude() / -6.0f + 1.0f;
                            fCityNoiseVolumeBoost =
                                CMaths::Log10(fVelocityScalingFactor * fDistanceScalingFactor) * 20.0f + 30.0f;
                            fCityNoiseFrequencyScaling = fVelocityScalingFactor * 1.75f + 1.75f;
                        }
                    }

                    fMaxCityNoiseVolume = fEventVolume + fCityNoiseVolumeBoost;
                    if (pSound->GetEmittedVolume() < fMaxCityNoiseVolume)
                    {
                        fOldEmittedVolume = pSound->GetEmittedVolume() + 0.3f;
                        pSound->SetEmittedVolume(fCityNoiseVolumeBoost + fOldEmittedVolume < fMaxCityNoiseVolume
                                                     ? fCityNoiseVolumeBoost + fOldEmittedVolume
                                                     : fMaxCityNoiseVolume);
                        fCityNoiseVolumeBoostResidueRight = fCityNoiseVolumeBoost;
                    }
                    else if (pSound->GetEmittedVolume() > fMaxCityNoiseVolume)
                    {
                        fOldEmittedVolume = pSound->GetEmittedVolume() - 0.3f;
                        if (fCityNoiseVolumeBoostResidueRight > 0.0f)
                        {
                            fCityNoiseVolumeBoost =
                                fCityNoiseVolumeBoostResidueRight < 1.3f ? fCityNoiseVolumeBoostResidueRight : 1.3f;
                            pSound->SetEmittedVolume(
                                (fOldEmittedVolume - fCityNoiseVolumeBoost > fEventVolume - fCityNoiseVolumeBoost
                                     ? fOldEmittedVolume
                                     : fEventVolume) -
                                fCityNoiseVolumeBoost);
                            fCityNoiseVolumeBoostResidueRight -= fCityNoiseVolumeBoost;
                        }
                        else
                            pSound->SetEmittedVolume(fOldEmittedVolume > fEventVolume ? fOldEmittedVolume
                                                                                      : fEventVolume);
                    }
                    pLastEntityRight = pEntity;
                    pSound->SetRelativeFrequency(fCityNoiseFrequencyScaling);
                }
            }
            else
            {
                if (pSound->GetEmittedVolume() > -50.0f)
                    pSound->SetEmittedVolume(
                        pSound->GetEmittedVolume() - 0.6f > -50.0f ? pSound->GetEmittedVolume() - 0.6f : -50.0f);
                else
                    pSound->StopSoundAndForget();
            }
            break;
        }
    }
}

void CAEWeatherAudioEntity::AddAudioEvent(tAudioEvent AudioEvent)
{
    Int8 ThunderFrequencyIndex;
    float fEventVolume;
    CVector vLeft65(-0.906f, 0.423f, 0.0f);
    CVector vRight65(0.906f, 0.423f, 0.0f);
    CAESound LocalSound;

    if (AudioEvent == 141)
    {
        if (CGame::currArea == 0 && !CCullZones::PlayerNoRain() && !CCullZones::CamNoRain())
        {
            if (AEAudioHardware.IsSoundBankLoaded(52, 4))
            {
                fEventVolume = m_pAudioEventVolumes[141] +
                               CMaths::Log10(CWeather::LightningDuration * 0.75f / 20.0f + 0.25f) * 20.0f;

                ThunderFrequencyIndex = (m_nLastThunderFrequencyIndex + 1) % 3;
                m_nLastThunderFrequencyIndex = ThunderFrequencyIndex;

                LocalSound.Initialise(4, 4, this, vLeft65, -100.0f, 1.0f,
                                      gfThunderFrequencyVariations[ThunderFrequencyIndex] * 0.4f * 0.8909f, 1.0f, 0, 7,
                                      0.0f, 0);
                LocalSound.SetAudioEvent(1);
                AESoundManager.RequestNewSound(&LocalSound);
                LocalSound.Initialise(4, 4, this, vRight65, -100.0f, 1.0f,
                                      gfThunderFrequencyVariations[ThunderFrequencyIndex] * 0.4f * 0.8909f, 1.0f, 0, 7,
                                      0.0f, 0);
                LocalSound.SetAudioEvent(1);
                AESoundManager.RequestNewSound(&LocalSound);

                LocalSound.Initialise(4, 1, this, vLeft65, fEventVolume < 0.0f ? fEventVolume : 0.0f, 1.0f,
                                      gfThunderFrequencyVariations[ThunderFrequencyIndex] * 0.4f * 0.8909f, 1.0f, 0,
                                      0x407, 0.0f, 0);
                LocalSound.SetAudioEvent(2);
                AESoundManager.RequestNewSound(&LocalSound);
                LocalSound.Initialise(4, 1, this, vRight65, fEventVolume < 0.0f ? fEventVolume : 0.0f, 1.0f,
                                      gfThunderFrequencyVariations[ThunderFrequencyIndex] * 0.4f * 0.8909f, 1.0f, 0,
                                      0x407, 0.0f, 0);
                LocalSound.SetAudioEvent(2);
                AESoundManager.RequestNewSound(&LocalSound);
            }
            else
                AEAudioHardware.LoadSoundBank(52, 4);
        }
    }
}
