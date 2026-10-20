#include "WidgetButtonZoom.h"

CWidgetButtonZoom::CWidgetButtonZoom(const char *pszSprite, const WidgetPosition &Position, HIDMapping Mapping)
    : CWidgetButton(pszSprite, Position, 1, 0xc00, Mapping)
{
}

void CWidgetButtonZoom::Update()
{
    CWidgetButton::Update();

    m_nFlags |= 0xc00;

    if (CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD)
        m_nFlags &= ~0xc00;
}
