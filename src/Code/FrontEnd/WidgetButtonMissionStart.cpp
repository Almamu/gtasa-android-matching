#include "WidgetButtonMissionStart.h"
#include "TouchInterface.h"

CWidgetButtonMissionStart::CWidgetButtonMissionStart(const char *pszSprite, const WidgetPosition &Position,
                                                     HIDMapping Mapping)
    : CWidgetButton(pszSprite, Position, 1, 0xc80, Mapping)
{
}

void CWidgetButtonMissionStart::Update()
{
    if (CTouchInterface::GetWidget(CTouchInterface::WIDGET_VEHICLE_BOMB) &&
        CTouchInterface::GetWidget(CTouchInterface::WIDGET_VEHICLE_BOMB)->GetEnabled() == true)
        SetEnabled(false);

    if (CTouchInterface::GetWidget(CTouchInterface::WIDGET_GRAB) &&
        CTouchInterface::GetWidget(CTouchInterface::WIDGET_GRAB)->GetEnabled() == true)
        SetEnabled(false);

    CWidgetButton::Update();
}
