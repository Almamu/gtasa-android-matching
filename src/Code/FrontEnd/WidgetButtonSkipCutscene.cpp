#include "WidgetButtonSkipCutscene.h"

CWidgetButtonSkipCutscene::CWidgetButtonSkipCutscene(const char *pszSprite, const WidgetPosition &Position)
    : CWidgetButton(pszSprite, Position, 1, 0x2004, HID_MAPPING_SKIP_CUTSCENE)
{
}

void CWidgetButtonSkipCutscene::Update()
{
    if (CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD)
    {
        m_nFlags &= ~0x800;
    }
    else
    {
        m_nFlags |= 0x800;
    }

    CWidgetButton::Update();
}
