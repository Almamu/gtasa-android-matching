#include "WidgetButtonRocket.h"

CWidgetButtonRocket::CWidgetButtonRocket(const char *pszSprite, const WidgetPosition &Position)
    : CWidgetButton(pszSprite, Position, 1, 0, HID_MAPPING_FLIGHT_SECONDARY_ATTACK)
{
}

void CWidgetButtonRocket::Update()
{
    CWidgetButton::Update();
}
