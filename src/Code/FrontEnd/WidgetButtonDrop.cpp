#include "WidgetButtonDrop.h"

CWidgetButtonDrop::CWidgetButtonDrop(const char *pszSprite, const WidgetPosition &Position, HIDMapping Mapping)
    : CWidgetButton(pszSprite, Position, 1, 0xc00, Mapping)
{
}
