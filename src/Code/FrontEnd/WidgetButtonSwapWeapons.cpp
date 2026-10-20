#include "WidgetButtonSwapWeapons.h"
#include "TouchInterface.h"
#include "../Control/gamelogic.h"

CWidgetButtonSwapWeapons::CWidgetButtonSwapWeapons(const char *pszSprite, const WidgetPosition &Position)
    : CWidgetButton(pszSprite, Position, 1, 0xc00, HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE)
{
}

void CWidgetButtonSwapWeapons::Update()
{
    float fOriginX = 0.0f, fOriginY = 0.0f, fScaleX = 0.0f, fScaleY = 0.0f;

    if (CGameLogic::IsCoopGameGoingOn() == true)
        CTouchInterface::GetWidgetPosition(CTouchInterface::WIDGET_POSITION_TARGETING_AND_ATTACK, fOriginX, fOriginY,
                                           fScaleX, fScaleY);
    else
        CTouchInterface::GetWidgetPosition(CTouchInterface::WIDGET_POSITION_SWAP_WEAPONS, fOriginX, fOriginY, fScaleX,
                                           fScaleY);

    SetOriginAndScale(fOriginX, fOriginY, fScaleX, fScaleY);

    CWidgetButton::Update();
}
