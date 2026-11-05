#include "WidgetRegionResponse.h"
#include "TouchInterface.h"
#include "WidgetReplay.h"
#include "../Core/Timer.h"
#include "../Core/player.h"
#include "../Maths/Vector.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/Sprite.h"

static CRect rect;

CWidgetRegionResponse::CWidgetRegionResponse(const char *pszSprite, const WidgetPosition &Position)
    : CWidgetRegion(pszSprite, Position, WIDGET_FLAG_INPUT_FALLS_THROUGH, HID_MAPPING_UNKNOWN)
{
    m_bTapped = m_bDoubleTapped = false;
}

void CWidgetRegionResponse::Update()
{
    CWidgetRegion::Update();

    CWidgetReplay *pWidget = (CWidgetReplay *)CTouchInterface::GetWidget(CTouchInterface::WIDGET_REPLAY);
    pWidget->ResponseWidgetActive = m_bEnabled;

    if (m_bEnabled && FindPlayerPed(-1))
    {
        static bool bWait = false;
        static bool bTapped = false;

        m_bTapped = m_bDoubleTapped = false;

        if (CTouchInterface::IsDoubleTapped(CTouchInterface::WIDGET_RESPONSE, false, 1))
        {
            bTapped = false;
            m_bDoubleTapped = true;
        }
        else if (bWait == false && bTapped == true)
        {
            bTapped = false;
            m_bTapped = true;
        }

        static float fTimer = 0.0f;

        if (bWait == true)
        {
            fTimer += CTimer::GetTimeStepInSeconds();
            if (fTimer > 0.33f)
            {
                fTimer = 0.0f;
                bWait = false;
            }
        }

        if (CTouchInterface::IsReleased(CTouchInterface::WIDGET_RESPONSE, NULL, 1) == true)
        {
            bWait = true;
            bTapped = true;
        }

        CVector vecPedHead(0.0f, 0.0f, 0.0f);
        CVector vecPedFeet(0.0f, 0.0f, 0.0f);

        CVector vecScreenCoorsHead(0.0f, 0.0f, 0.0f);
        CVector vecScreenCoorsFeet(0.0f, 0.0f, 0.0f);

        FindPlayerPed(-1)->GetHeadAndFootPositions(vecPedHead, vecPedFeet, true);

        if (CSprite::CalcScreenCoors(vecPedHead, &vecScreenCoorsHead, NULL, NULL, true, true) == true &&
            CSprite::CalcScreenCoors(vecPedFeet, &vecScreenCoorsFeet, NULL, NULL, true, true) == true)
        {
            rect.left = vecScreenCoorsHead.x;
            rect.bottom = vecScreenCoorsHead.y;
            rect.right = vecScreenCoorsFeet.x;
            rect.top = vecScreenCoorsFeet.y;

            SetScreenRect(rect);
        }
    }
}

void CWidgetRegionResponse::Draw()
{
}
