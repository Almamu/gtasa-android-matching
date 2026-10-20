// Work in progress: 20 of 22 functions match. Left: GetTextureName and Update (which inlines it). The original
// compiles the weapon switch to a jump table (tbb); ours becomes a lookup table of string pointers
// (switch.table), whatever the switch's shape (returns, or a variable assigned per case).
#include "WidgetButtonAttack.h"
#include "../Core/player.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"

CWidgetButtonAttack::CWidgetButtonAttack(const char *pszSprite, const WidgetPosition &Position)
    : CWidgetButton(pszSprite, Position, 1, 0x100, HID_MAPPING_ATTACK)
{
}

void CWidgetButtonAttack::Update()
{
    CWidgetButton::Update();

    SetTexture(m_Sprite, (char *)GetTextureName(), true);

    m_HIDMapping = CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD && FindPlayerPed(-1) &&
                           FindPlayerPed(-1)->GetPedIntelligence()->GetTaskJetPack()
                       ? HID_MAPPING_FLIGHT_PRIMARY_ATTACK
                       : HID_MAPPING_ATTACK;
}

const char *CWidgetButtonAttack::GetTextureName()
{
    CPlayerPed *pPlayer = FindPlayerPed(-1);

    if (pPlayer)
    {
        switch (pPlayer->GetWeapon()->GetWeaponType())
        {
        case WEAPONTYPE_UNARMED:
            return "punch";
        case WEAPONTYPE_BRASSKNUCKLE:
            return "brassknuckle";
        case WEAPONTYPE_GOLFCLUB:
            return "hud_golfclub";
        case WEAPONTYPE_NIGHTSTICK:
            return "hud_nightstick";
        case WEAPONTYPE_KNIFE:
            return "hud_knife";
        case WEAPONTYPE_BASEBALLBAT:
            return "hud_bat";
        case WEAPONTYPE_SHOVEL:
            return "shovel";
        case WEAPONTYPE_POOL_CUE:
            return "hud_poolcue";
        case WEAPONTYPE_KATANA:
            return "hud_katana";
        case WEAPONTYPE_CHAINSAW:
            return "hud_chainsaw";
        case WEAPONTYPE_DILDO1:
        case WEAPONTYPE_DILDO2:
            return "hud_dildo1";
        case WEAPONTYPE_VIBE1:
        case WEAPONTYPE_VIBE2:
            return "hud_dildo2";
        case WEAPONTYPE_FLOWERS:
            return "hud_flowers";
        case WEAPONTYPE_CANE:
            return "hud_cane";
        case WEAPONTYPE_GRENADE:
        case WEAPONTYPE_MOLOTOV:
        case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
            return "hud_throw";
        case WEAPONTYPE_TEARGAS:
            return "hud_teargas";
        case WEAPONTYPE_FLAMETHROWER:
            return "flamethrower";
        case WEAPONTYPE_DETONATOR:
            return "hud_detonator";
        case WEAPONTYPE_SPRAYCAN:
            return "hud_spraycan";
        case WEAPONTYPE_EXTINGUISHER:
            return "hud_extinguisher";
        case WEAPONTYPE_NIGHTVISION:
        case WEAPONTYPE_INFRARED:
            return "goggles";
        case WEAPONTYPE_PARACHUTE:
            return "punch";
        default:
            break;
        }
    }

    return "shoot";
}
