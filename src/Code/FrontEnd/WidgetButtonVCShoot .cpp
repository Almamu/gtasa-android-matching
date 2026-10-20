#include "WidgetButtonVCShoot.h"
#include "../Core/player.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"

CWidgetButtonVCShoot::CWidgetButtonVCShoot(const char *pszSprite, const WidgetPosition &Position)
    : CWidgetButton(pszSprite, Position, 1, 0x100, HID_MAPPING_ATTACK)
{
}

void CWidgetButtonVCShoot::Update()
{
    CWidgetButton::Update();

    if (FindPlayerPed(-1) && FindPlayerPed(-1)->GetWeapon()->m_eWeaponType == WEAPONTYPE_CAMERA)
        SetTexture(m_Sprite, (char *)"hud_camera", false);
    else
        SetTexture(m_Sprite, (char *)"shoot", false);

    m_HIDMapping = CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD && FindPlayerPed(-1) &&
                           FindPlayerPed(-1)->GetPedIntelligence()->GetTaskJetPack()
                       ? HID_MAPPING_FLIGHT_PRIMARY_ATTACK
                       : HID_MAPPING_ATTACK;
}
