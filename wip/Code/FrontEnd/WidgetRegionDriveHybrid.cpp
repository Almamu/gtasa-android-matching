// Work in progress: 24 of 25 functions match. Left: Update (ours 612 bytes, the original 604). The original's DWARF
// line table (with columns) gives most of its source text: line 22 is `float m_fVehicleSpeed =
// DotProduct(FindPlayerVehicle(-1, false)->GetSpeed(0, 0, 0), ...) / ...`, line 28 is `if(m_fVehicleSpeed <= 15.0f &&
// IsDoubleTapped() && ...GetVehicleType() != <7 chars> && ...)` and line 51 `if (!m_fVehicleSpeed && <27 chars> &&
// CTouchInterface::IsTouched(...))`. In the original a flying vehicle or the "lowgame" script jumps straight to the
// bUsingOverride test (line 54); ours keeps the script check's result as a value and folds it into the speed test.
#include "WidgetRegionDriveHybrid.h"
#include "TouchInterface.h"
#include "../Control/script.h"
#include "../Core/Pad.h"
#include "../Core/player.h"
#include "../Peds/PlayerPed.h"
#include "../Vehicles/Vehicle.h"
#include "../skeleton/skeleton.h"
#include <string.h>

CWidgetRegionDriveHybrid::CWidgetRegionDriveHybrid(const char *pszSprite, const WidgetPosition &Position)
    : CWidgetRegion(pszSprite, Position, 0, HID_MAPPING_ACCELERATE)
{
    m_nCornerAlpha = 0;
    SetTexture(mSpriteCorner, (char *)"CornerGradient", true);
    SetTexture(mSpriteCornerIcon, (char *)"accelerate_solo", true);
}

void CWidgetRegionDriveHybrid::Update()
{
    CWidgetRegion::Update();

    bool bIsTouched = false;

    if (FindPlayerVehicle(-1, false))
    {
        float m_fVehicleSpeed = DotProduct(FindPlayerVehicle(-1, false)->GetSpeed(0.0f, 0.0f, 0.0f),
                                           FindPlayerVehicle(-1, false)->GetMatrix().GetForward()) /
                                0.00555556f;
        if (CMaths::Abs(m_fVehicleSpeed) < 0.42)
            m_fVehicleSpeed = 0.0f;

        if (IsTouched(NULL) == true)
        {
            if (m_fVehicleSpeed <= 15.0f && IsDoubleTapped() == true &&
                FindPlayerVehicle(-1, false)->GetVehicleType() != 10 &&
                FindPlayerVehicle(-1, false)->GetVehicleType() != 4)
            {
                FindPlayerPed(-1)->GetPadFromPlayer()->bApplyGas = true;
                FindPlayerPed(-1)->GetPadFromPlayer()->bApplyBrake = true;
            }

            bIsTouched = true;
        }
        else
        {
            bool bUsingOverride = (FindPlayerPed(-1)->GetPadFromPlayer()->bApplyGas ||
                                   FindPlayerPed(-1)->GetPadFromPlayer()->bApplyBrake);

            bool bFlyingVehicle = false;
            if (FindPlayerVehicle(-1, false)->GetVehicleType() == 4 ||
                FindPlayerVehicle(-1, false)->GetVehicleType() == 3 || CPad::GetPad(0)->IsFlyingRCVehicle())
                bFlyingVehicle = true;

            bool bFuckingBullshit = false;
            if (bFlyingVehicle == false && CTheScripts::pActiveScripts &&
                !strcmp(CTheScripts::pActiveScripts->ScriptName, "lowgame"))
                bFlyingVehicle = true;

            if (!m_fVehicleSpeed && bFlyingVehicle == false &&
                CTouchInterface::IsTouched(CTouchInterface::WIDGET_HANDBRAKE, NULL, 1))
                bUsingOverride = false;

            if (bUsingOverride)
            {
                FindPlayerPed(-1)->GetPadFromPlayer()->bApplyGas = false;
                FindPlayerPed(-1)->GetPadFromPlayer()->bApplyBrake = false;
            }
        }
    }

    if (bIsTouched == true)
        m_nCornerAlpha = CMaths::Min(m_nCornerAlpha + m_fElapsedTime * m_fFadeRate * 0.39f, 100.0f);
    else
        m_nCornerAlpha = CMaths::Max(m_nCornerAlpha - m_fElapsedTime * m_fFadeRate * 0.69f, 0.0f);
}

bool CWidgetRegionDriveHybrid::IsTouched(CVector2D *pVecOut)
{
    if (!FindPlayerVehicle(-1, false) && !CPad::GetPad(0)->bHasJetPack && !CPad::GetPad(0)->bTrainPassenger)
    {
        SetEnabled(false);
        return false;
    }

    if (CWidget::IsTouched(pVecOut) == true)
    {
        CWidget *pWidget = CTouchInterface::GetWidget(CTouchInterface::WIDGET_BRAKE);
        if (pWidget)
        {
            if (pWidget->GetEnabled() == true)
            {
                if (pWidget->IsTouched(NULL))
                    return false;
            }
        }

        pWidget = CTouchInterface::GetWidget(CTouchInterface::WIDGET_HANDBRAKE);
        if (pWidget)
        {
            if (pWidget->GetEnabled() == true)
            {
                if (pWidget->IsTouched(NULL))
                    return false;
            }
        }

        return true;
    }

    return false;
}

void CWidgetRegionDriveHybrid::Draw()
{
    if (m_bEnabled && m_nCornerAlpha > 1 && FindPlayerVehicle(-1, false) &&
        FindPlayerVehicle(-1, false)->IsDriver(FindPlayerPed(-1)) == true)
    {
        CRect icon;
        icon.top = RsGlobal.screenHeight - RsGlobal.screenHeight * 0.02f;
        icon.bottom = icon.top - RsGlobal.screenHeight * 0.0835f;
        icon.right = RsGlobal.screenWidth - RsGlobal.screenWidth * 0.015f;
        icon.left = icon.right - RsGlobal.screenWidth * 0.0625f;

        mSpriteCornerIcon.Draw(icon, CRGBA(255, 255, 255, m_nCornerAlpha * 2.55f));

        CRect rect;
        rect.right = RsGlobal.screenWidth;
        rect.top = RsGlobal.screenHeight;
        rect.left = RsGlobal.screenWidth - RsGlobal.screenWidth * 0.125f;
        rect.bottom = RsGlobal.screenHeight - RsGlobal.screenHeight * 0.167f;

        mSpriteCorner.Draw(rect, CRGBA(255, 255, 255, m_nCornerAlpha));
    }
}
